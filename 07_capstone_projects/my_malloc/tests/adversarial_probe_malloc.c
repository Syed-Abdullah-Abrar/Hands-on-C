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
#include <errno.h>
#include <stdint.h>
#include <assert.h>

#define ASSERT_MSG(cond, msg) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL: %s (line %d): %s\n", __func__, __LINE__, msg); \
            return 0; \
        } \
    } while (0)

static int probe_realloc_overflow_payload_integrity(size_t alloc_size, size_t realloc_size, const char* label) {
    errno = 0;
    uint8_t* p = (uint8_t*)my_malloc(alloc_size);
    ASSERT_MSG(p != NULL, "Initial my_malloc allocation failed");

    uint8_t* ref = (uint8_t*)malloc(alloc_size);
    ASSERT_MSG(ref != NULL, "Standard malloc for reference buffer failed");

    for (size_t i = 0; i < alloc_size; i++) {
        p[i] = (uint8_t)((i * 37 + 0x5A) & 0xFF);
        ref[i] = p[i];
    }

    errno = 0;
    void* res = my_realloc(p, realloc_size);

    int err = errno;
    ASSERT_MSG(res == NULL, "my_realloc must return NULL on overflow request");
    if (err != ENOMEM) {
        fprintf(stderr, "Expected errno ENOMEM (%d), got %d (%s) for %s\n",
                ENOMEM, err, strerror(err), label);
        free(ref);
        my_free(p);
        return 0;
    }

    if (memcmp(p, ref, alloc_size) != 0) {
        fprintf(stderr, "Payload corrupted for %s\n", label);
        free(ref);
        my_free(p);
        return 0;
    }

    my_free(p);
    free(ref);
    return 1;
}

int main(void) {
    printf("====================================================\n");
    printf(" Adversarial Probe: my_malloc Upper-Bound Overflows \n");
    printf("====================================================\n");

    /* Required Probes: SIZE_MAX, SIZE_MAX - 16, SIZE_MAX - 32 */
    printf("Probing my_realloc(p, SIZE_MAX) ... ");
    if (!probe_realloc_overflow_payload_integrity(64, SIZE_MAX, "SIZE_MAX")) {
        return 1;
    }
    printf("PASS (NULL returned, errno==ENOMEM, data intact)\n");

    printf("Probing my_realloc(p, SIZE_MAX - 16) ... ");
    if (!probe_realloc_overflow_payload_integrity(64, SIZE_MAX - 16, "SIZE_MAX - 16")) {
        return 1;
    }
    printf("PASS (NULL returned, errno==ENOMEM, data intact)\n");

    printf("Probing my_realloc(p, SIZE_MAX - 32) ... ");
    if (!probe_realloc_overflow_payload_integrity(64, SIZE_MAX - 32, "SIZE_MAX - 32")) {
        return 1;
    }
    printf("PASS (NULL returned, errno==ENOMEM, data intact)\n");

    /* Boundary Probes: SIZE_MAX - 47, SIZE_MAX - 48, SIZE_MAX - 64 */
    printf("Probing my_realloc(p, SIZE_MAX - 47) ... ");
    if (!probe_realloc_overflow_payload_integrity(128, SIZE_MAX - 47, "SIZE_MAX - 47")) {
        return 1;
    }
    printf("PASS (NULL returned, errno==ENOMEM, data intact)\n");

    printf("Probing my_realloc(p, SIZE_MAX - 48) ... ");
    if (!probe_realloc_overflow_payload_integrity(128, SIZE_MAX - 48, "SIZE_MAX - 48")) {
        return 1;
    }
    printf("PASS (NULL returned, errno==ENOMEM, data intact)\n");

    printf("Probing my_realloc(p, SIZE_MAX - 64) ... ");
    if (!probe_realloc_overflow_payload_integrity(256, SIZE_MAX - 64, "SIZE_MAX - 64")) {
        return 1;
    }
    printf("PASS (NULL returned, errno==ENOMEM, data intact)\n");

    printf("====================================================\n");
    printf("ALL ADVERSARIAL REALLOC OVERFLOW PROBES PASSED [OK]\n");
    printf("====================================================\n");

    my_malloc_reset();
    return 0;
}
