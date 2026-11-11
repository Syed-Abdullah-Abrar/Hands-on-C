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
#include <assert.h>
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
    printf("Running %-35s ... ", #fn); \
    fflush(stdout); \
    if (fn()) { \
        g_tests_passed++; \
        printf("PASS\n"); \
    } else { \
        printf("FAILED\n"); \
    } \
} while(0)

/* Test M1: Basic Allocation */
static int test_basic_allocation(void) {
    void* p = my_malloc(64);
    TEST_ASSERT(p != NULL, "my_malloc(64) returned NULL");
    TEST_ASSERT(((uintptr_t)p % 16) == 0, "Address not 16-byte aligned");

    memset(p, 0xA5, 64);
    unsigned char* b = (unsigned char*)p;
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT(b[i] == 0xA5, "Memory content mismatch");
    }

    my_free(p);
    return 1;
}

/* Test M2: Strict Alignment across variable sizes */
static int test_strict_alignment(void) {
    size_t sizes[] = {1, 3, 7, 15, 16, 29, 32, 63, 64, 127, 255, 512, 1024};
    size_t n = sizeof(sizes) / sizeof(sizes[0]);
    void* ptrs[32];

    for (size_t i = 0; i < n; i++) {
        ptrs[i] = my_malloc(sizes[i]);
        TEST_ASSERT(ptrs[i] != NULL, "Allocation failed for size");
        TEST_ASSERT(((uintptr_t)ptrs[i] % 16) == 0, "Alignment not 16-byte multiple");
        memset(ptrs[i], (int)(i & 0xFF), sizes[i]);
    }

    for (size_t i = 0; i < n; i++) {
        unsigned char* b = (unsigned char*)ptrs[i];
        for (size_t j = 0; j < sizes[i]; j++) {
            TEST_ASSERT(b[j] == (unsigned char)(i & 0xFF), "Payload corrupted");
        }
        my_free(ptrs[i]);
    }

    return 1;
}

/* Test M3: Block Reuse without expanding heap */
static int test_block_reuse(void) {
    void* p1 = my_malloc(128);
    TEST_ASSERT(p1 != NULL, "p1 is NULL");
    size_t initial_heap = my_malloc_get_total_heap_bytes();

    my_free(p1);
    TEST_ASSERT(my_malloc_get_free_chunk_count() >= 1, "Free chunk count expected >= 1");

    void* p2 = my_malloc(128);
    TEST_ASSERT(p2 != NULL, "p2 is NULL");
    TEST_ASSERT(p1 == p2, "Re-allocation did not reuse exact block address");
    TEST_ASSERT(my_malloc_get_total_heap_bytes() == initial_heap, "Heap grew unexpectedly on reuse");

    my_free(p2);
    return 1;
}

/* Test M4: Adjacent Coalescing */
static int test_adjacent_coalescing(void) {
    void* a = my_malloc(64);
    void* b = my_malloc(64);
    void* c = my_malloc(64);

    TEST_ASSERT(a != NULL && b != NULL && c != NULL, "Allocations a, b, c failed");
    size_t heap_before = my_malloc_get_total_heap_bytes();

    /* Free a, then free b: they should coalesce */
    my_free(a);
    my_free(b);

    /* Allocate 128 bytes: should fit into coalesced (a + b) block */
    void* d = my_malloc(128);
    TEST_ASSERT(d != NULL, "d is NULL");
    TEST_ASSERT(d == a, "Coalesced block was not used at address of a");
    TEST_ASSERT(my_malloc_get_total_heap_bytes() == heap_before, "Heap expanded when coalesced block was available");

    my_free(d);
    my_free(c);
    return 1;
}

/* Test M5: Realloc In-Place Expansion */
static int test_realloc_inplace_expansion(void) {
    void* a = my_malloc(64);
    void* b = my_malloc(64);
    void* c = my_malloc(64);

    TEST_ASSERT(a != NULL && b != NULL && c != NULL, "Initial allocations failed");
    memset(a, 0x33, 64);

    /* Free b, leaving an adjacent free hole immediately after a */
    my_free(b);

    /* Realloc a to 128 bytes: should expand in-place into b's free space */
    void* new_a = my_realloc(a, 128);
    TEST_ASSERT(new_a == a, "Realloc failed to expand in-place into adjacent free chunk");

    /* Verify original data intact */
    unsigned char* p = (unsigned char*)new_a;
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT(p[i] == 0x33, "Data corrupted during in-place expansion");
    }

    my_free(new_a);
    my_free(c);
    return 1;
}

/* Test M6: Realloc Relocation */
static int test_realloc_relocation(void) {
    void* a = my_malloc(64);
    void* b = my_malloc(64);

    TEST_ASSERT(a != NULL && b != NULL, "Allocations failed");
    memset(a, 0x77, 64);

    /* Since b is allocated right after a, realloc of a cannot expand in-place */
    void* new_a = my_realloc(a, 256);
    TEST_ASSERT(new_a != NULL, "Realloc relocation returned NULL");
    TEST_ASSERT(new_a != a, "Realloc should have relocated block");

    /* Check data was copied */
    unsigned char* p = (unsigned char*)new_a;
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT(p[i] == 0x77, "Data not copied correctly on relocation");
    }

    my_free(new_a);
    my_free(b);
    return 1;
}

/* Test M7: Realloc Shrink */
static int test_realloc_shrink(void) {
    void* a = my_malloc(256);
    TEST_ASSERT(a != NULL, "Allocation failed");
    memset(a, 0x5A, 256);

    void* new_a = my_realloc(a, 64);
    TEST_ASSERT(new_a == a, "Shrink returned different pointer");

    unsigned char* p = (unsigned char*)new_a;
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT(p[i] == 0x5A, "Data corrupted during shrink");
    }

    /* Check that carved excess block can be reused */
    void* b = my_malloc(64);
    TEST_ASSERT(b != NULL, "Failed to allocate from carved remainder");

    my_free(new_a);
    my_free(b);
    return 1;
}

/* Test M8: Zero Size & NULL Handling */
static int test_zero_and_null_handling(void) {
    void* p = my_malloc(0);
    TEST_ASSERT(p == NULL, "my_malloc(0) must return NULL");

    /* my_free(NULL) should be a safe no-op */
    my_free(NULL);

    /* my_realloc(NULL, size) is equivalent to my_malloc(size) */
    void* p2 = my_realloc(NULL, 64);
    TEST_ASSERT(p2 != NULL, "my_realloc(NULL, 64) failed");

    /* my_realloc(ptr, 0) is equivalent to my_free(ptr) and returns NULL */
    void* p3 = my_realloc(p2, 0);
    TEST_ASSERT(p3 == NULL, "my_realloc(ptr, 0) must return NULL");

    return 1;
}

/* Test M9: Stress & High Fragmentation */
static int test_stress_fragmentation(void) {
    #define NUM_SLOTS 400
    void* slots[NUM_SLOTS];

    for (int i = 0; i < NUM_SLOTS; i++) {
        size_t sz = 16 + (size_t)((i * 37) % 512);
        slots[i] = my_malloc(sz);
        TEST_ASSERT(slots[i] != NULL, "Stress malloc failed");
        memset(slots[i], (i & 0xFF), sz);
    }

    /* Free alternate slots to cause high fragmentation */
    for (int i = 0; i < NUM_SLOTS; i += 2) {
        my_free(slots[i]);
        slots[i] = NULL;
    }

    /* Allocate in holes */
    for (int i = 0; i < NUM_SLOTS; i += 2) {
        size_t sz = 16 + (size_t)((i * 19) % 256);
        slots[i] = my_malloc(sz);
        TEST_ASSERT(slots[i] != NULL, "Allocation in fragment hole failed");
        memset(slots[i], 0xEE, sz);
    }

    /* Verify remaining odd slots are intact */
    for (int i = 1; i < NUM_SLOTS; i += 2) {
        size_t sz = 16 + (size_t)((i * 37) % 512);
        unsigned char* b = (unsigned char*)slots[i];
        for (size_t j = 0; j < sz; j++) {
            TEST_ASSERT(b[j] == (unsigned char)(i & 0xFF), "Memory corruption in surviving block");
        }
    }

    /* Clean up all */
    for (int i = 0; i < NUM_SLOTS; i++) {
        if (slots[i] != NULL) {
            my_free(slots[i]);
        }
    }

    return 1;
}

/* Test M10: Overflow Protection */
static int test_overflow_protection(void) {
    errno = 0;
    void* p1 = my_malloc(SIZE_MAX);
    TEST_ASSERT(p1 == NULL, "my_malloc(SIZE_MAX) should fail");
    TEST_ASSERT(errno == ENOMEM, "errno should be ENOMEM on overflow");

    errno = 0;
    void* p2 = my_malloc(SIZE_MAX - 16);
    TEST_ASSERT(p2 == NULL, "my_malloc(SIZE_MAX - 16) should fail");
    TEST_ASSERT(errno == ENOMEM, "errno should be ENOMEM on overflow");

    /* my_realloc overflow protection */
    void* p3 = my_malloc(64);
    TEST_ASSERT(p3 != NULL, "initial allocation for realloc test failed");
    memset(p3, 0x5A, 64);

    errno = 0;
    void* p3_ov = my_realloc(p3, SIZE_MAX);
    TEST_ASSERT(p3_ov == NULL, "my_realloc(p, SIZE_MAX) should return NULL");
    TEST_ASSERT(errno == ENOMEM, "errno should be ENOMEM on realloc SIZE_MAX overflow");

    /* Verify original block payload remains intact and unmodified per C99 7.20.3.1 */
    unsigned char* b = (unsigned char*)p3;
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT(b[i] == 0x5A, "Original payload corrupted after failed realloc");
    }

    errno = 0;
    void* p4_ov = my_realloc(p3, SIZE_MAX - 16);
    TEST_ASSERT(p4_ov == NULL, "my_realloc(p, SIZE_MAX - 16) should return NULL");
    TEST_ASSERT(errno == ENOMEM, "errno should be ENOMEM on realloc (SIZE_MAX - 16) overflow");

    /* Test realloc(NULL, SIZE_MAX) delegation to malloc */
    errno = 0;
    void* p5_ov = my_realloc(NULL, SIZE_MAX);
    TEST_ASSERT(p5_ov == NULL, "my_realloc(NULL, SIZE_MAX) should return NULL");
    TEST_ASSERT(errno == ENOMEM, "errno should be ENOMEM on realloc(NULL, SIZE_MAX)");

    my_free(p3);

    return 1;
}

int main(void) {
    printf("=========================================\n");
    printf("   Capstone 1: my_malloc Unit Test Suite \n");
    printf("=========================================\n");

    RUN_TEST(test_basic_allocation);
    RUN_TEST(test_strict_alignment);
    RUN_TEST(test_block_reuse);
    RUN_TEST(test_adjacent_coalescing);
    RUN_TEST(test_realloc_inplace_expansion);
    RUN_TEST(test_realloc_relocation);
    RUN_TEST(test_realloc_shrink);
    RUN_TEST(test_zero_and_null_handling);
    RUN_TEST(test_stress_fragmentation);
    RUN_TEST(test_overflow_protection);

    printf("=========================================\n");
    printf("Result: %d / %d tests passed.\n", g_tests_passed, g_tests_run);
    printf("=========================================\n");

    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
