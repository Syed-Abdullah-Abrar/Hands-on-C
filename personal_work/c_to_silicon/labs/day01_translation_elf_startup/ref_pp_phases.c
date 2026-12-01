/*
 * ref_pp_phases.c — ISO C99 Translation Phases (1-8) & Preprocessor Mechanics
 *
 * Demonstrates:
 *   1. Two-level stringification (#) & token concatenation (##) prescan rules
 *   2. Self-referential suppression ("blue-painting", ISO C99 §6.10.3.4p2)
 *   3. Phase 4 macro expansion feeding Phase 6 string-literal concatenation
 *   4. Static inline function vs macro single-evaluation safety
 */

#include "c99_flightcheck.h"
#include <inttypes.h>
#include <stdio.h>

#define ABI_REVISION 42

/* Unsafe macro (evaluates winner twice) vs safe C99 static inline function */
#define UNSAFE_MAX(a, b) (((a) > (b)) ? (a) : (b))

/* Compile-time verification of host LP64 & cache-line assumptions (file scope) */
C99_STATIC_ASSERT(sizeof(void *) == 8, ptr_is_64b);
C99_STATIC_ASSERT(HOST_CACHE_LINE_BYTES == 64U, cacheline_64b);

static inline int safe_max_int(int a, int b)
{
    return (a > b) ? a : b;
}

int main(void)
{
    int BLUE_SELF = 32; /* Declared BEFORE #define BLUE_SELF so token isn't expanded here! */
#define BLUE_SELF (10 + BLUE_SELF)
    int C99_CAT(sensor_, ABI_REVISION) = 900;
    int x = 5;
    int y = 8;
    int inline_res = safe_max_int(x++, y++);
    int blue_val = BLUE_SELF;
#undef BLUE_SELF

    printf("[PP] Raw stringify     : %s\n", C99_STR_RAW(ABI_REVISION));
    printf("[PP] Prescan stringify : %s\n", C99_STR(ABI_REVISION));
    printf("[PP] Token paste       : sensor_42 = %d\n", sensor_42);

    /*
     * `BLUE_SELF` expanded once to `(10 + BLUE_SELF)`, and the inner token
     * `BLUE_SELF` was blue-painted (ISO C99 §6.10.3.4p2), resolving in Phase 7
     * to the local variable `32` -> 42!
     */
    printf("[PP] Blue-painted eval : %d\n", blue_val);

    /* Phase 4 expands PRId32 -> "d"; Phase 6 concatenates adjacent literals */
    printf("[PP] Phase 4->6 concat : inline_max=%" PRId32 " (x=%d, y=%d)\n",
           (int32_t)inline_res, x, y);

    return (blue_val == 42 && inline_res == 8 && x == 6 && y == 9) ? 0 : 1;
}
