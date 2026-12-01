/*
 * rift_checked_math.c — Reference Checked-Arithmetic Implementation (ISO C99)
 */

#include "rift_checked_math.h"
#include <limits.h>

int rift_checked_add_size(size_t a, size_t b, size_t *out)
{
    if (out == NULL || b > ((size_t)-1) - a) {
        return -1;
    }
    *out = a + b;
    return 0;
}

int rift_checked_mul_size(size_t a, size_t b, size_t *out)
{
    if (out == NULL) {
        return -1;
    }
    if (a != 0U && b > ((size_t)-1) / a) {
        return -1;
    }
    *out = a * b;
    return 0;
}

int rift_checked_add_u32(uint32_t a, uint32_t b, uint32_t *out)
{
    if (out == NULL || b > UINT32_MAX - a) {
        return -1;
    }
    *out = a + b;
    return 0;
}

/* Returns 0 iff [offset, offset + length) lies completely within [0, total_size] */
int rift_checked_slice_bounds(size_t offset, size_t length, size_t total_size)
{
    if (offset > total_size || length > total_size - offset) {
        return -1;
    }
    return 0;
}
