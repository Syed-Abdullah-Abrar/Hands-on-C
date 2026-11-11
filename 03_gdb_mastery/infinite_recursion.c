/*
 * infinite_recursion.c - Demonstration of runaway recursion and stack exhaustion.
 *
 * Concepts tested:
 * - Stack frame accumulation leading to stack pointer (%rsp) exceeding stack guard page.
 * - Inspecting backtrace depth, frame variables, and call chain in GDB.
 *
 * Strict C99 compliance: -std=c99 -Wall -Wextra -Werror -pedantic
 */

#include <stdio.h>

/* Function prototype */
static long long recursive_accumulator(long long n, long long accumulator);

static long long recursive_accumulator(long long n, long long accumulator)
{
    /*
     * Bug: Flawed termination condition.
     * The condition checks `if (n == 0)`, but when invoked with a negative
     * number or when decrementing past zero due to an off-by-one, the recursion
     * never terminates until stack space is exhausted (SIGSEGV).
     */
    if (n == 0) {
        return accumulator;
    }

    /* Bug: called with negative value or misses base case, decrementing endlessly */
    return recursive_accumulator(n - 1, accumulator + n);
}

int main(void)
{
    printf("[Main] Initiating recursive accumulator with negative target (-5)...\n");

    /* Invoked with -5: n will become -6, -7, ..., exhausting the stack */
    long long result = recursive_accumulator(-5, 0);

    printf("[Main] Computation result: %lld\n", result);
    return 0;
}
