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

#define M6_ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "\n[M6-MALLOC FAIL] %s (line %d): %s\n", __func__, __LINE__, msg); \
        return 0; \
    } \
} while(0)

#define RUN_M6_TEST(fn) do { \
    g_tests_run++; \
    my_malloc_reset(); \
    printf("[M6-MALLOC %02d] %-52s ... ", g_tests_run, #fn); \
    fflush(stdout); \
    if (fn()) { \
        g_tests_passed++; \
        printf("PASS\n"); \
    } else { \
        printf("FAILED\n"); \
    } \
} while(0)

/* 1. Strict Alignment on Varied Allocations */
static int test_m6_alignment_and_sizes(void) {
    for (size_t sz = 1; sz <= 2048; sz += 7) {
        void* p = my_malloc(sz);
        M6_ASSERT(p != NULL, "my_malloc failed");
        M6_ASSERT(((uintptr_t)p % 16) == 0, "Pointer not 16-byte aligned");
        memset(p, (int)(sz & 0xFF), sz);
        my_free(p);
    }
    return 1;
}

/* 2. Zero-byte and NULL edge conditions */
static int test_m6_zero_and_null_edges(void) {
    M6_ASSERT(my_malloc(0) == NULL, "my_malloc(0) must return NULL");
    my_free(NULL); /* Must not crash */
    M6_ASSERT(my_malloc_get_free_chunk_count() == 0, "my_free(NULL) altered free list");

    void* p = my_malloc(128);
    M6_ASSERT(p != NULL, "Allocation failed");
    void* p_zero = my_realloc(p, 0);
    M6_ASSERT(p_zero == NULL, "my_realloc(p, 0) must return NULL");

    void* p_realloc_null = my_realloc(NULL, 64);
    M6_ASSERT(p_realloc_null != NULL, "my_realloc(NULL, 64) failed");
    M6_ASSERT(((uintptr_t)p_realloc_null % 16) == 0, "realloc(NULL, 64) not aligned");
    my_free(p_realloc_null);

    return 1;
}

/* 3. Bidirectional Coalescing Stress */
static int test_m6_bidirectional_coalescing(void) {
    void* a = my_malloc(256);
    void* b = my_malloc(256);
    void* c = my_malloc(256);
    void* d = my_malloc(256);
    void* e = my_malloc(256);
    M6_ASSERT(a && b && c && d && e, "Initial allocations failed");

    size_t initial_heap = my_malloc_get_total_heap_bytes();

    /* Free b (lower) and d (upper), keeping c in middle */
    my_free(b);
    my_free(d);

    /* Free c: must coalesce backward with b and forward with d */
    my_free(c);

    /* Now allocate a block of size ~768 bytes; it must fit in merged (b+c+d) */
    void* big = my_malloc(700);
    M6_ASSERT(big != NULL, "Allocation in merged block failed");
    M6_ASSERT(my_malloc_get_total_heap_bytes() == initial_heap, "Heap grew unexpectedly; coalescing failed");

    my_free(a);
    my_free(big);
    my_free(e);

    return 1;
}

/* 4. Integer Overflow Protection in malloc and realloc */
static int test_m6_overflow_protection(void) {
    size_t huge_sizes[] = {
        SIZE_MAX,
        SIZE_MAX - 1,
        SIZE_MAX - 16,
        SIZE_MAX - 47,
        SIZE_MAX - 48
    };
    for (size_t i = 0; i < sizeof(huge_sizes)/sizeof(huge_sizes[0]); i++) {
        errno = 0;
        void* p = my_malloc(huge_sizes[i]);
        M6_ASSERT(p == NULL, "Huge malloc did not return NULL");
        M6_ASSERT(errno == ENOMEM, "errno not ENOMEM on overflow");
    }

    void* p = my_malloc(64);
    M6_ASSERT(p != NULL, "Normal malloc failed");
    memset(p, 0xAB, 64);

    for (size_t i = 0; i < sizeof(huge_sizes)/sizeof(huge_sizes[0]); i++) {
        errno = 0;
        void* np = my_realloc(p, huge_sizes[i]);
        M6_ASSERT(np == NULL, "Huge realloc did not return NULL");
        M6_ASSERT(errno == ENOMEM, "errno not ENOMEM on realloc overflow");
    }

    /* Verify original block data is untouched */
    unsigned char* b = (unsigned char*)p;
    for (int i = 0; i < 64; i++) {
        M6_ASSERT(b[i] == 0xAB, "Original buffer corrupted by failed realloc");
    }
    my_free(p);

    return 1;
}

/* 5. High-churn Fragmentation & Reallocation */
static int test_m6_high_churn_fragmentation(void) {
    const int NUM_BLOCKS = 300;
    void* blocks[NUM_BLOCKS];
    size_t sz_table[] = {32, 64, 128, 48, 96, 256, 16};

    for (int i = 0; i < NUM_BLOCKS; i++) {
        size_t sz = sz_table[i % 7];
        blocks[i] = my_malloc(sz);
        M6_ASSERT(blocks[i] != NULL, "Alloc failed");
        memset(blocks[i], (int)(i & 0xFF), sz);
    }

    /* Free even blocks creating checkerboard holes */
    for (int i = 0; i < NUM_BLOCKS; i += 2) {
        my_free(blocks[i]);
        blocks[i] = NULL;
    }

    /* Reallocate into holes with different sizes */
    for (int i = 0; i < NUM_BLOCKS; i += 2) {
        size_t sz = 24 + (size_t)((i * 17) % 64);
        blocks[i] = my_malloc(sz);
        M6_ASSERT(blocks[i] != NULL, "Hole allocation failed");
        memset(blocks[i], (int)((i ^ 0x5A) & 0xFF), sz);
    }

    /* Verify odd blocks still have intact canaries */
    for (int i = 1; i < NUM_BLOCKS; i += 2) {
        size_t sz = sz_table[i % 7];
        unsigned char* ptr = (unsigned char*)blocks[i];
        for (size_t k = 0; k < sz; k++) {
            M6_ASSERT(ptr[k] == (unsigned char)(i & 0xFF), "Canary corruption in odd block");
        }
    }

    /* Clean up all */
    for (int i = 0; i < NUM_BLOCKS; i++) {
        my_free(blocks[i]);
        blocks[i] = NULL;
    }

    return 1;
}

/* 6. Double Free Protection */
static int test_m6_double_free_protection(void) {
    void* p = my_malloc(128);
    M6_ASSERT(p != NULL, "Alloc failed");
    my_free(p);
    /* Immediate second free must be silently ignored via is_free flag */
    my_free(p);

    /* Heap must still be intact and allow new allocations */
    void* p2 = my_malloc(128);
    M6_ASSERT(p2 != NULL, "Alloc after double free failed");
    my_free(p2);
    return 1;
}

int main(void) {
    printf("========================================================\n");
    printf("  Milestone 6 Adversarial Challenge: my_malloc Suite    \n");
    printf("========================================================\n");

    RUN_M6_TEST(test_m6_alignment_and_sizes);
    RUN_M6_TEST(test_m6_zero_and_null_edges);
    RUN_M6_TEST(test_m6_bidirectional_coalescing);
    RUN_M6_TEST(test_m6_overflow_protection);
    RUN_M6_TEST(test_m6_high_churn_fragmentation);
    RUN_M6_TEST(test_m6_double_free_protection);

    printf("========================================================\n");
    printf("Result: %d / %d tests passed.\n", g_tests_passed, g_tests_run);
    printf("========================================================\n");

    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
