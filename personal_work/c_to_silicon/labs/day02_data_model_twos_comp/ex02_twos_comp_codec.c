/*
 * ex02_twos_comp_codec.c — Day 02 Drills: Endian Swap, Safe Magnitude & K&R itob
 */

#include "c99_flightcheck.h"
#include <limits.h>

/* Function prototypes */
int ex02_bswap32(uint32_t val, uint32_t *out_swapped);
int ex02_safe_abs_i32(int32_t x, uint32_t *out_mag);
int ex02_add_i32_checked(int32_t a, int32_t b, int32_t *out_sum);
int ex02_itob(int n, char s[], size_t cap, int base);

/*
 * TODO(Day 02, Drill 2.1): Reverse byte order of 32-bit unsigned integer `val`.
 *   1. Reject `out_swapped == NULL` with -1.
 *   2. Compute byte-reversed value using shifts & masks (`0x12345678 -> 0x78563412`),
 *      store in `*out_swapped`, and return 0.
 */
int ex02_bswap32(uint32_t val, uint32_t *out_swapped)
{
    C99_UNUSED(val);
    C99_UNUSED(out_swapped);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 02, Drill 2.2): Compute exact unsigned magnitude |x| of any int32_t.
 *   1. Reject `out_mag == NULL` with -1.
 *   2. Must handle `x == INT32_MIN` (`-2147483648` -> `2147483648U`) with ZERO
 *      signed overflow! (Hint: `(uint32_t)(-(x + 1)) + 1U` when `x < 0`).
 */
int ex02_safe_abs_i32(int32_t x, uint32_t *out_mag)
{
    C99_UNUSED(x);
    C99_UNUSED(out_mag);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 02, Drill 2.3): Precondition-checked 32-bit signed addition.
 *   1. If `out_sum == NULL`, return -1.
 *   2. Check mathematically BEFORE adding whether `a + b > INT32_MAX` or
 *      `a + b < INT32_MIN`; if it would overflow, return -1 without modifying `*out_sum`.
 *   3. Otherwise write `a + b` to `*out_sum` and return 0.
 */
int ex02_add_i32_checked(int32_t a, int32_t b, int32_t *out_sum)
{
    C99_UNUSED(a);
    C99_UNUSED(b);
    C99_UNUSED(out_sum);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 02, Drill 2.4): Bounds-checked K&R Ex 3-5 `itob(n, s, cap, base)`.
 *   Convert signed `int n` into base `base` (`2 <= base <= 36`, lowercase `'a'..'z'`
 *   for digits `10..35`) inside `s[0..cap-1]` (always NUL-terminated on success).
 *   1. If `s == NULL`, `cap < 2U`, or `base < 2` or `base > 36`, return -1.
 *   2. If buffer `cap` is too small for all digits + optional `'-'` + `'\0'`, return -1.
 *   3. Must handle `n == 0` (`"0"`) and `n == INT_MIN` without signed overflow!
 *   4. Return 0 on success.
 */
int ex02_itob(int n, char s[], size_t cap, int base)
{
    C99_UNUSED(n);
    C99_UNUSED(s);
    C99_UNUSED(cap);
    C99_UNUSED(base);
    return C99_DRILL_UNIMPLEMENTED;
}

#if defined(__STDC_HOSTED__) && (__STDC_HOSTED__ == 1)
#include <string.h>

int main(int argc, char *argv[])
{
    int strict = (argc > 1 && argv[1][0] == '1');
    c99_drill_suite_t suite;
    uint32_t u_out = 0U;
    int32_t i_out = 0;
    char buf[64];

    c99_suite_init(&suite, strict);

    /* Drill 2.1 */
    {
        int rc = ex02_bswap32(UINT32_C(0x12345678), &u_out);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t u2 = 0U;
        int ok = (rc == 0 && u_out == UINT32_C(0x78563412)) &&
                 (ex02_bswap32(UINT32_C(0xCAFEBABE), &u2) == 0 && u2 == UINT32_C(0xBEBAFECA)) &&
                 (ex02_bswap32(0U, NULL) == -1);
        c99_drill_record(&suite, "Day02.1_bswap32", impl, ok,
                         "Reverse 32-bit byte order & reject NULL");
    }

    /* Drill 2.2 */
    {
        int rc = ex02_safe_abs_i32(INT32_MIN, &u_out);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t m0 = 1U;
        uint32_t m42 = 0U;
        int ok = (rc == 0 && u_out == UINT32_C(0x80000000)) &&
                 (ex02_safe_abs_i32(0, &m0) == 0 && m0 == 0U) &&
                 (ex02_safe_abs_i32(-42, &m42) == 0 && m42 == 42U) &&
                 (ex02_safe_abs_i32(1, NULL) == -1);
        c99_drill_record(&suite, "Day02.2_safe_abs_i32", impl, ok,
                         "Exact |INT32_MIN| = 0x80000000U without UB");
    }

    /* Drill 2.3 */
    {
        int rc = ex02_add_i32_checked(100, -25, &i_out);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int ok = (rc == 0 && i_out == 75) &&
                 (ex02_add_i32_checked(INT32_MAX, 1, &i_out) == -1) &&
                 (ex02_add_i32_checked(INT32_MIN, -1, &i_out) == -1) &&
                 (ex02_add_i32_checked(INT32_MIN, 0, &i_out) == 0 && i_out == INT32_MIN) &&
                 (ex02_add_i32_checked(1, 1, NULL) == -1);
        c99_drill_record(&suite, "Day02.3_add_i32_checked", impl, ok,
                         "Precondition signed overflow detection");
    }

    /* Drill 2.4 */
    {
        int rc = ex02_itob(-255, buf, sizeof(buf), 16);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        char tiny[3];
        int ok = (rc == 0 && strcmp(buf, "-ff") == 0) &&
                 (ex02_itob(0, buf, sizeof(buf), 2) == 0 && strcmp(buf, "0") == 0) &&
                 (ex02_itob(INT_MIN, buf, sizeof(buf), 10) == 0 && strcmp(buf, "-2147483648") == 0) &&
                 (ex02_itob(255, tiny, sizeof(tiny), 10) == -1) &&
                 (ex02_itob(10, buf, sizeof(buf), 37) == -1);
        c99_drill_record(&suite, "Day02.4_itob_safe", impl, ok,
                         "K&R base 2..36 converter safe on INT_MIN & short buffers");
    }

    return c99_suite_finish(&suite, "Day 02 (Data Models, Endianness & Two's Comp)");
}
#endif /* __STDC_HOSTED__ */
