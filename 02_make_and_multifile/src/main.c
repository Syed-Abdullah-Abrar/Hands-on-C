/*
 * main.c — Entry Point for Modular Multi-File Systems Application
 *
 * Demonstrates:
 *   - Composition of separate translation units (vector and math_utils)
 *   - Strict ISO C99 dynamic memory lifecycle
 *   - External linkage variable consumption (g_math_operations_count)
 *
 * Standard: ISO C99 (-std=c99 -Wall -Wextra -Werror -pedantic)
 */

#include "vector.h"
#include "math_utils.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("[APP] Initializing modular multi-file demonstration...\n");

    Vector v1;
    Vector v2;

    if (vector_init(&v1, 4) != VECTOR_SUCCESS || vector_init(&v2, 4) != VECTOR_SUCCESS) {
        fprintf(stderr, "[ERROR] Vector initialization failed\n");
        return 1;
    }

    /* Populate vector v1 = [1, 2, 3, 4, 5] */
    for (int i = 1; i <= 5; ++i) {
        if (vector_push(&v1, i) != VECTOR_SUCCESS) {
            fprintf(stderr, "[ERROR] Vector push to v1 failed\n");
            vector_free(&v1);
            vector_free(&v2);
            return 1;
        }
    }

    /* Populate vector v2 = [10, 20, 30, 40, 50] */
    for (int i = 1; i <= 5; ++i) {
        if (vector_push(&v2, i * 10) != VECTOR_SUCCESS) {
            fprintf(stderr, "[ERROR] Vector push to v2 failed\n");
            vector_free(&v1);
            vector_free(&v2);
            return 1;
        }
    }

    /* Compute dot product: 1*10 + 2*20 + 3*30 + 4*40 + 5*50 = 10 + 40 + 90 + 160 + 250 = 550 */
    int dot_result = 0;
    if (math_dot_product(v1.data, v2.data, vector_size(&v1), &dot_result) != MATH_SUCCESS) {
        fprintf(stderr, "[ERROR] Dot product calculation failed\n");
        vector_free(&v1);
        vector_free(&v2);
        return 1;
    }

    int clamped_low = math_clamp(-50, 0, 100);
    int clamped_high = math_clamp(150, 0, 100);
    int clamped_mid = math_clamp(42, 0, 100);

    printf("Vector 1 Size: %zu, Capacity: %zu\n", vector_size(&v1), vector_capacity(&v1));
    printf("Vector 2 Size: %zu, Capacity: %zu\n", vector_size(&v2), vector_capacity(&v2));
    printf("Dot Product Result: %d\n", dot_result);
    printf("Clamped values: [%d, %d, %d]\n", clamped_low, clamped_high, clamped_mid);
    printf("Global Math Operations Count: %zu\n", g_math_operations_count);

    /* Verify correctness */
    if (dot_result != 550 || clamped_low != 0 || clamped_high != 100 || clamped_mid != 42) {
        fprintf(stderr, "[ERROR] Value assertion failed\n");
        vector_free(&v1);
        vector_free(&v2);
        return 1;
    }

    /* Clean memory deallocation */
    vector_free(&v1);
    vector_free(&v2);

    printf("[APP] All modular operations completed cleanly with zero memory leaks.\n");
    return 0;
}
