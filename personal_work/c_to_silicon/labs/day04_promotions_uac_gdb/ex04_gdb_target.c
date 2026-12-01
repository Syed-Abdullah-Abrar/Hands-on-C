/*
 * ex04_gdb_target.c — Day 04 Drills: UAC-Safe Comparisons, Euclidean Mod & Loops
 */

#include "c99_flightcheck.h"
#include <limits.h>

/* Function prototypes */
int ex04_safe_less_i32_u32(int32_t s, uint32_t u, int *out_less);
int ex04_u8_promoted_sum(uint8_t a, uint8_t b, uint16_t *out_sum);
int ex04_euclid_mod_i32(int32_t a, int32_t b, int32_t *out_rem);
int ex04_reverse_weighted_sum(const int32_t *arr, size_t n, int64_t *out_total);

/*
 * TODO(Day 04, Drill 4.1): Mathematically exact `<` between signed `s` and unsigned `u`.
 *   In naive C, `s < u` converts negative `s` into a huge `uint32_t` (`-1 < 1U` is 0!).
 *   Contract:
 *     1. Reject `out_less == NULL` with -1.
 *     2. Set `*out_less = 1` iff mathematical integer `s < u`, else `0`, and return 0.
 *        (Hint: if `s < 0`, it is ALWAYS strictly less than every `uint32_t`!).
 */
int ex04_safe_less_i32_u32(int32_t s, uint32_t u, int *out_less)
{
    C99_UNUSED(s);
    C99_UNUSED(u);
    C99_UNUSED(out_less);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 04, Drill 4.2): Sum two `uint8_t` values into `*out_sum` (`uint16_t`)
 *   with ZERO `-Wconversion` / `-Wsign-conversion` warnings under `-Werror`!
 *   Reject `out_sum == NULL` with -1; return 0 on success.
 */
int ex04_u8_promoted_sum(uint8_t a, uint8_t b, uint16_t *out_sum)
{
    C99_UNUSED(a);
    C99_UNUSED(b);
    C99_UNUSED(out_sum);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 04, Drill 4.3): Euclidean remainder `r` satisfying `0 <= r < |b|`.
 *   ISO C99 `-7 % 3` yields `-1` (truncation toward zero); Euclidean mod yields `+2`!
 *   Contract:
 *     1. If `out_rem == NULL` or `b == 0` or `b == INT32_MIN` (if `|b|` wouldn't fit
 *        in signed `int32_t` unless handled carefully—note: even for `b == INT32_MIN`,
 *        remainder of `INT32_MIN % INT32_MIN` is `0`, and for `a = -1, b = INT32_MIN`,
 *        Euclidean remainder `r = -1 + 2^31 = 2147483647 = INT32_MAX` STILL fits in `int32_t`!).
 *     2. Guard `a == INT32_MIN && b == -1` explicitly (in C99 hardware `idiv`,
 *        `INT32_MIN % -1` traps with `SIGFPE` / UB because quotient overflows!).
 *        Its mathematical remainder is `0`!
 *     3. Compute non-negative remainder in `[0, |b| - 1]`, store in `*out_rem`, return 0.
 */
int ex04_euclid_mod_i32(int32_t a, int32_t b, int32_t *out_rem)
{
    C99_UNUSED(a);
    C99_UNUSED(b);
    C99_UNUSED(out_rem);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 04, Drill 4.4): Reverse-order weighted sum WITHOUT `size_t` underflow!
 *   Compute `sum_{k = 0}^{n - 1} (int64_t)(k + 1) * arr[k]` by iterating BACKWARD
 *   from index `n - 1` down to `0` (practice safe reverse `size_t` idioms such as
 *   `for (size_t i = n; i-- > 0U; )`).
 *   Contract:
 *     1. Reject `out_total == NULL` with -1.
 *     2. If `n == 0U`, set `*out_total = 0` and return 0 (even if `arr == NULL`).
 *     3. If `n > 0U && arr == NULL`, return -1.
 */
int ex04_reverse_weighted_sum(const int32_t *arr, size_t n, int64_t *out_total)
{
    C99_UNUSED(arr);
    C99_UNUSED(n);
    C99_UNUSED(out_total);
    return C99_DRILL_UNIMPLEMENTED;
}

#if defined(__STDC_HOSTED__) && (__STDC_HOSTED__ == 1)
int main(int argc, char *argv[])
{
    int strict = (argc > 1 && argv[1][0] == '1');
    c99_drill_suite_t suite;
    int less = -1;
    uint16_t sum16 = 0U;
    int32_t rem = -1;
    int64_t wsum = -1;
    const int32_t vals[3] = {10, 20, 30}; /* 1*10 + 2*20 + 3*30 = 140 */

    c99_suite_init(&suite, strict);

    /* Drill 4.1 */
    {
        int rc = ex04_safe_less_i32_u32(-1, 1U, &less);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int l2 = -1, l3 = -1;
        int ok = (rc == 0 && less == 1) &&
                 (ex04_safe_less_i32_u32(10, 5U, &l2) == 0 && l2 == 0) &&
                 (ex04_safe_less_i32_u32(10, UINT32_C(3000000000), &l3) == 0 && l3 == 1) &&
                 (ex04_safe_less_i32_u32(0, 0U, NULL) == -1);
        c99_drill_record(&suite, "Day04.1_safe_less_i32_u32", impl, ok,
                         "True mathematical s < u immune to UAC wrap");
    }

    /* Drill 4.2 */
    {
        int rc = ex04_u8_promoted_sum(250U, 250U, &sum16);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int ok = (rc == 0 && sum16 == 500U) &&
                 (ex04_u8_promoted_sum(1U, 2U, NULL) == -1);
        c99_drill_record(&suite, "Day04.2_u8_promoted_sum", impl, ok,
                         "Warning-free C99 integer promotion to uint16_t");
    }

    /* Drill 4.3 */
    {
        int rc = ex04_euclid_mod_i32(-7, 3, &rem);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int32_t r2 = -1, r3 = -1, r4 = -1;
        int ok = (rc == 0 && rem == 2) &&
                 (ex04_euclid_mod_i32(-7, -3, &r2) == 0 && r2 == 2) &&
                 (ex04_euclid_mod_i32(INT32_MIN, -1, &r3) == 0 && r3 == 0) &&
                 (ex04_euclid_mod_i32(-1, INT32_MIN, &r4) == 0 && r4 == INT32_MAX) &&
                 (ex04_euclid_mod_i32(5, 0, &r2) == -1);
        c99_drill_record(&suite, "Day04.3_euclid_mod_i32", impl, ok,
                         "Non-negative Euclidean mod + INT32_MIN % -1 guard");
    }

    /* Drill 4.4 */
    {
        int rc = ex04_reverse_weighted_sum(vals, 3U, &wsum);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int64_t empty_sum = 99;
        int ok = (rc == 0 && wsum == 140) &&
                 (ex04_reverse_weighted_sum(NULL, 0U, &empty_sum) == 0 && empty_sum == 0) &&
                 (ex04_reverse_weighted_sum(NULL, 2U, &empty_sum) == -1);
        c99_drill_record(&suite, "Day04.4_reverse_weighted_sum", impl, ok,
                         "Underflow-free reverse size_t loop");
    }

    return c99_suite_finish(&suite, "Day 04 (Promotions, UAC & GDB Triage)");
}
#endif /* __STDC_HOSTED__ */
