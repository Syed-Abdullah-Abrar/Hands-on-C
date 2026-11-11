#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "my_malloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST_ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s (line %d): %s\n", __func__, __LINE__, msg); \
        return 0; \
    } \
} while(0)

#define RUN_TEST(fn) do { \
    g_tests_run++; \
    my_malloc_reset(); \
    printf("Running %-42s ... ", #fn); \
    fflush(stdout); \
    if (fn()) { \
        g_tests_passed++; \
        printf("PASS\n"); \
    } else { \
        printf("FAILED\n"); \
    } \
} while(0)

/* Probe 1: Zero-byte allocations and NULL handling */
static int test_probe_zero_alloc(void) {
    void* p = my_malloc(0);
    TEST_ASSERT(p == NULL, "my_malloc(0) must return NULL");

    my_free(NULL);
    TEST_ASSERT(my_malloc_get_free_chunk_count() == 0, "Free chunk count altered by my_free(NULL)");

    void* p2 = my_realloc(NULL, 0);
    TEST_ASSERT(p2 == NULL, "my_realloc(NULL, 0) must return NULL");

    void* p3 = my_malloc(64);
    TEST_ASSERT(p3 != NULL, "Normal malloc failed after zero-alloc tests");
    void* p4 = my_realloc(p3, 0);
    TEST_ASSERT(p4 == NULL, "my_realloc(ptr, 0) must return NULL");

    return 1;
}

/* Probe 2: Massive size allocations and boundary overflow probing */
static int test_probe_massive_alloc_overflow(void) {
    size_t boundary_sizes[] = {
        SIZE_MAX,
        SIZE_MAX - 1,
        SIZE_MAX - 15,
        SIZE_MAX - 16,
        SIZE_MAX - 31,
        SIZE_MAX - 32,
        SIZE_MAX - 47,
        SIZE_MAX - 48,
        SIZE_MAX - 65535,
        SIZE_MAX - 65536,
        (size_t)1 << 62,
        (size_t)1 << 48,
        (size_t)1 << 36
    };
    size_t count = sizeof(boundary_sizes) / sizeof(boundary_sizes[0]);

    for (size_t i = 0; i < count; i++) {
        errno = 0;
        void* ptr = my_malloc(boundary_sizes[i]);
        TEST_ASSERT(ptr == NULL, "Massive allocation unexpectedly succeeded");
        TEST_ASSERT(errno == ENOMEM, "errno not ENOMEM on massive allocation failure");
    }

    /* Verify heap state is untainted and can perform normal allocations */
    void* normal = my_malloc(128);
    TEST_ASSERT(normal != NULL, "Normal allocation failed after massive size attempts");
    memset(normal, 0x55, 128);
    my_free(normal);

    return 1;
}

/* Probe 3: Repeated realloc cycles with alternating shrink/expand */
static int test_probe_realloc_alternating_cycles(void) {
    const int CYCLES = 2000;
    size_t sizes[] = {64, 512, 128, 2048, 32, 1024, 16, 4096, 48};
    size_t num_sizes = sizeof(sizes) / sizeof(sizes[0]);

    void* p = my_malloc(sizes[0]);
    TEST_ASSERT(p != NULL, "Initial malloc failed");
    memset(p, 0x11, sizes[0]);

    size_t prev_size = sizes[0];

    for (int iter = 0; iter < CYCLES; iter++) {
        size_t next_size = sizes[iter % num_sizes];
        void* new_p = my_realloc(p, next_size);
        TEST_ASSERT(new_p != NULL, "my_realloc failed during alternating cycle");
        TEST_ASSERT(((uintptr_t)new_p % 16) == 0, "realloc pointer not 16-byte aligned");

        /* Verify existing prefix data is intact */
        size_t check_len = (prev_size < next_size) ? prev_size : next_size;
        unsigned char expected_byte = (unsigned char)((iter - 1 >= 0 ? ((iter - 1) & 0x7F) : 0x11));
        if (iter == 0) {
            expected_byte = 0x11;
        }
        unsigned char* buf = (unsigned char*)new_p;
        for (size_t i = 0; i < check_len; i++) {
            TEST_ASSERT(buf[i] == expected_byte, "Data corruption detected during realloc cycle");
        }

        /* Fill new pattern across current size */
        unsigned char new_byte = (unsigned char)(iter & 0x7F);
        memset(new_p, new_byte, next_size);

        p = new_p;
        prev_size = next_size;
    }

    my_free(p);
    return 1;
}

/* Probe 4: High-churn interleaved alloc/free and coalescing integrity */
static int test_probe_high_churn_coalescing(void) {
    #define CHURN_COUNT 600
    void* blocks[CHURN_COUNT];
    size_t sizes[CHURN_COUNT];

    /* Phase 1: Allocate blocks of diverse sizes with canary tokens */
    for (int i = 0; i < CHURN_COUNT; i++) {
        sizes[i] = 16 + (size_t)((i * 53) % 480);
        blocks[i] = my_malloc(sizes[i]);
        TEST_ASSERT(blocks[i] != NULL, "Allocation failed during churn setup");
        TEST_ASSERT(((uintptr_t)blocks[i] % 16) == 0, "Unaligned churn pointer");

        /* Write head and tail canaries */
        unsigned char* b = (unsigned char*)blocks[i];
        b[0] = (unsigned char)(i & 0xFF);
        b[sizes[i] - 1] = (unsigned char)((i ^ 0xAA) & 0xFF);
        if (sizes[i] > 2) {
            memset(b + 1, 0xCC, sizes[i] - 2);
        }
    }

    /* Phase 2: Free every 3rd block */
    for (int i = 0; i < CHURN_COUNT; i += 3) {
        my_free(blocks[i]);
        blocks[i] = NULL;
    }

    /* Phase 3: Allocate into the resulting holes with different sizes */
    for (int i = 0; i < CHURN_COUNT; i += 3) {
        sizes[i] = 16 + (size_t)((i * 31) % 240);
        blocks[i] = my_malloc(sizes[i]);
        TEST_ASSERT(blocks[i] != NULL, "Hole allocation failed");
        unsigned char* b = (unsigned char*)blocks[i];
        b[0] = (unsigned char)(i & 0xFF);
        b[sizes[i] - 1] = (unsigned char)((i ^ 0xAA) & 0xFF);
    }

    /* Phase 4: Free every 2nd block */
    for (int i = 0; i < CHURN_COUNT; i += 2) {
        my_free(blocks[i]);
        blocks[i] = NULL;
    }

    /* Phase 5: Verify remaining odd blocks are completely uncorrupted */
    for (int i = 1; i < CHURN_COUNT; i += 2) {
        if (blocks[i] != NULL) {
            unsigned char* b = (unsigned char*)blocks[i];
            TEST_ASSERT(b[0] == (unsigned char)(i & 0xFF), "Head canary corrupted");
            TEST_ASSERT(b[sizes[i] - 1] == (unsigned char)((i ^ 0xAA) & 0xFF), "Tail canary corrupted");
            my_free(blocks[i]);
            blocks[i] = NULL;
        }
    }

    /* Phase 6: Free the rest */
    for (int i = 0; i < CHURN_COUNT; i++) {
        if (blocks[i] != NULL) {
            my_free(blocks[i]);
            blocks[i] = NULL;
        }
    }

    /* Verify full coalescing: allocating a large block should reuse existing arena */
    size_t heap_after_churn = my_malloc_get_total_heap_bytes();
    void* large = my_malloc(32 * 1024);
    TEST_ASSERT(large != NULL, "Large allocation from coalesced heap failed");
    TEST_ASSERT(my_malloc_get_total_heap_bytes() == heap_after_churn, "Heap grew despite coalesced arena capacity");
    my_free(large);

    return 1;
}

/* Probe 5: Multi-Arena Cross-Chunk Linkage Stress */
static int test_probe_multi_arena_linkage(void) {
    #define ARENA_TEST_BLOCKS 20
    /* Allocate 60 KiB per block, forcing a new 64 KiB arena per allocation */
    void* big_blocks[ARENA_TEST_BLOCKS];

    for (int i = 0; i < ARENA_TEST_BLOCKS; i++) {
        big_blocks[i] = my_malloc(60 * 1024);
        TEST_ASSERT(big_blocks[i] != NULL, "Multi-arena big allocation failed");
        memset(big_blocks[i], 0x7E, 60 * 1024);
    }

    /* Free in reverse order to stress circular list backwards traversal */
    for (int i = ARENA_TEST_BLOCKS - 1; i >= 0; i--) {
        my_free(big_blocks[i]);
        big_blocks[i] = NULL;
    }

    /* Circular list must remain fully intact and free chunks must exist */
    TEST_ASSERT(my_malloc_get_free_chunk_count() >= 1, "Free chunk count should be at least 1");
    size_t total_heap = my_malloc_get_total_heap_bytes();
    TEST_ASSERT(total_heap >= ARENA_TEST_BLOCKS * 64 * 1024, "Heap bytes less than expected arenas");

    /* Allocate one again to verify traversal doesn't fault or loop infinitely */
    void* test_p = my_malloc(60 * 1024);
    TEST_ASSERT(test_p != NULL, "Allocation after multi-arena free failed");
    TEST_ASSERT(my_malloc_get_total_heap_bytes() == total_heap, "Heap grew unexpectedly on reuse");
    my_free(test_p);

    return 1;
}

int main(void) {
    printf("=====================================================\n");
    printf("  Capstone 1: my_malloc Adversarial Stress Probes    \n");
    printf("=====================================================\n");

    RUN_TEST(test_probe_zero_alloc);
    RUN_TEST(test_probe_massive_alloc_overflow);
    RUN_TEST(test_probe_realloc_alternating_cycles);
    RUN_TEST(test_probe_high_churn_coalescing);
    RUN_TEST(test_probe_multi_arena_linkage);

    printf("=====================================================\n");
    printf("Result: %d / %d adversarial probes passed.\n", g_tests_passed, g_tests_run);
    printf("=====================================================\n");

    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
