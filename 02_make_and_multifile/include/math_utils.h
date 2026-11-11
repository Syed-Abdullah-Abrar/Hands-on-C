#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#include <stddef.h>

/*
 * External global variable tracking total mathematical operations performed.
 * Demonstrates extern variable linkage across translation units.
 */
extern size_t g_math_operations_count;

/* Status codes */
#define MATH_SUCCESS          0
#define MATH_ERR_NULL        -1
#define MATH_ERR_INVALID_ARG -2

/* Public Function Prototypes */
int math_clamp(int val, int low, int high);
int math_dot_product(const int *a, const int *b, size_t len, int *out_result);
int math_sum_array(const int *arr, size_t len, int *out_sum);
void math_reset_operation_count(void);

#endif /* MATH_UTILS_H */
