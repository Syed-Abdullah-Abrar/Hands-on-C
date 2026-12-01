/*
 * rift_checked_math.h — Overflow-Free Size & Bounds Primitives (ISO C99)
 */

#ifndef RIFT_CHECKED_MATH_H
#define RIFT_CHECKED_MATH_H

#include "c99_flightcheck.h"

int rift_checked_add_size(size_t a, size_t b, size_t *out);
int rift_checked_mul_size(size_t a, size_t b, size_t *out);
int rift_checked_add_u32(uint32_t a, uint32_t b, uint32_t *out);
int rift_checked_slice_bounds(size_t offset, size_t length, size_t total_size);

#endif /* RIFT_CHECKED_MATH_H */
