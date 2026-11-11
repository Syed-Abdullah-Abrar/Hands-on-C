/*
 * math_utils.c — Mathematical Utility Module
 *
 * Demonstrates:
 *   - Global symbol definition and linkage with extern header declaration
 *   - Static helper functions ensuring internal translation unit scoping
 *   - Array processing with bounds checking
 *
 * Standard: ISO C99 (-std=c99 -Wall -Wextra -Werror -pedantic)
 */

#include "math_utils.h"

/* Definition of global variable declared in math_utils.h */
size_t g_math_operations_count = 0;

/* Internal static helper with internal linkage */
static int is_valid_range(int low, int high);

static int is_valid_range(int low, int high)
{
    return low <= high;
}

int math_clamp(int val, int low, int high)
{
    g_math_operations_count++;

    if (!is_valid_range(low, high)) {
        return val; /* Safe fallback on invalid interval */
    }

    if (val < low) {
        return low;
    }
    if (val > high) {
        return high;
    }
    return val;
}

int math_dot_product(const int *a, const int *b, size_t len, int *out_result)
{
    if (a == NULL || b == NULL || out_result == NULL) {
        return MATH_ERR_NULL;
    }

    int accumulator = 0;
    for (size_t i = 0; i < len; ++i) {
        accumulator += (a[i] * b[i]);
        g_math_operations_count++;
    }

    *out_result = accumulator;
    return MATH_SUCCESS;
}

int math_sum_array(const int *arr, size_t len, int *out_sum)
{
    if (arr == NULL || out_sum == NULL) {
        return MATH_ERR_NULL;
    }

    int total = 0;
    for (size_t i = 0; i < len; ++i) {
        total += arr[i];
        g_math_operations_count++;
    }

    *out_sum = total;
    return MATH_SUCCESS;
}

void math_reset_operation_count(void)
{
    g_math_operations_count = 0;
}
