/*
 * ref_ub_vrp_trap.c — Demonstrating SSA Value-Range Propagation on Signed UB
 *
 * NOTE: `overflow_check_bad_ub` is intentionally invoked ONLY when `RUN_BAD`
 * is NOT sanitized, to contrast `-O0` (hardware wrap) vs `-O2` (branch deleted)
 * in `objdump`! By default `main()` calls only the strictly valid precondition
 * check and unsigned ring wraparound, while keeping `overflow_check_bad_ub`
 * as a non-inlined external symbol for `objdump -d` inspection.
 */

#include "c99_flightcheck.h"
#include <limits.h>
#include <stdio.h>

int overflow_check_bad_ub(int x);
int overflow_check_good_c99(int x);

/*
 * BAD: Relies on `x + 1` wrapping on signed overflow (Undefined Behavior, C99 §6.5p5).
 * Inspect `objdump -d -M intel --disassemble=overflow_check_bad_ub` on O0 vs O2!
 */
int overflow_check_bad_ub(int x)
{
    return (x + 1) < x;
}

/*
 * GOOD: Tests mathematical precondition BEFORE addition; 100% defined ISO C99.
 */
int overflow_check_good_c99(int x)
{
    return x == INT_MAX;
}

int main(void)
{
    volatile int v = INT_MAX;
    unsigned int u = UINT_MAX;

    printf("[RING Z/2^32Z] UINT_MAX + 1U = %u (defined mod 2^32)\n", u + 1U);
    printf("[PRECONDITION] overflow_check_good_c99(INT_MAX) = %d\n",
           overflow_check_good_c99(v));

    return (overflow_check_good_c99(v) == 1 && (u + 1U) == 0U) ? 0 : 1;
}
