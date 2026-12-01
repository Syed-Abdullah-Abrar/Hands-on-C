/*
 * ex05_bit_engine.c — Day 05 Drills: Safe K&R Bitfields, Rotation & SWAR Popcount
 */

#include "c99_flightcheck.h"

typedef struct {
    unsigned int pos;   /* High bit index (0 = LSB .. 31 = MSB), K&R convention */
    unsigned int width; /* Number of bits (1 .. 32) */
} bit_slice_t;

/* Function prototypes */
int ex05_getbits(uint32_t x, bit_slice_t slice, uint32_t *out_val);
int ex05_setbits(uint32_t x, bit_slice_t slice, uint32_t y, uint32_t *out_val);
int ex05_rightrot32(uint32_t x, unsigned int rot, uint32_t *out_val);
int ex05_popcount_swar(uint32_t x, uint32_t *out_count);
int ex05_is_power_of_two(uint32_t x, int *out_is_pow2);

/*
 * TODO(Day 05, Drill 5.1): Safe K&R Ex 2-6 `getbits` (right-adjusted n bits from pos).
 *   Example: `pos = 4, width = 3` extracts bits `4, 3, 2` shifted down to `[2:0]`.
 *   Contract:
 *     1. Reject `out_val == NULL`, `slice.width == 0U`, `slice.width > 32U`,
 *        `slice.pos >= 32U`, or `slice.width > slice.pos + 1U` with -1.
 *     2. CRITICAL C99 UB GUARD: When `slice.width == 32U` (and `pos == 31U`),
 *        `1U << 32U` or `~0U << 32U` is UNDEFINED BEHAVIOR in ISO C99 (§6.5.7)!
 *        Build your width mask safely (e.g., `slice.width == 32U ? UINT32_MAX : ...`).
 *     3. Store extracted field in `*out_val` and return 0.
 */
int ex05_getbits(uint32_t x, bit_slice_t slice, uint32_t *out_val)
{
    C99_UNUSED(x);
    C99_UNUSED(slice);
    C99_UNUSED(out_val);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 05, Drill 5.2): Safe K&R Ex 2-6 `setbits`.
 *   Replace `slice.width` bits starting at `slice.pos` in `x` with the rightmost
 *   `slice.width` bits of `y`, leaving all other bits of `x` unchanged.
 *   Use the exact same bounds & `width == 32U` shift-UB guards as Drill 5.1!
 */
int ex05_setbits(uint32_t x, bit_slice_t slice, uint32_t y, uint32_t *out_val)
{
    C99_UNUSED(x);
    C99_UNUSED(slice);
    C99_UNUSED(y);
    C99_UNUSED(out_val);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 05, Drill 5.3): Branchless, UB-free 32-bit right rotation (K&R Ex 2-8).
 *   Must work for ANY `unsigned int rot` (`0`, `1..31`, `32`, `1000`) with ZERO
 *   Undefined Behavior under `-fsanitize=undefined`!
 *   Reject `out_val == NULL` with -1; write rotated value and return 0.
 */
int ex05_rightrot32(uint32_t x, unsigned int rot, uint32_t *out_val)
{
    C99_UNUSED(x);
    C99_UNUSED(rot);
    C99_UNUSED(out_val);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 05, Drill 5.4): Loop-free Parallel SWAR 32-bit Hamming Weight (Popcount).
 *   Compute number of 1-bits in `x` in O(1) constant operations WITHOUT loops or
 *   compiler `__builtin_popcount`:
 *     Step 1: x = x - ((x >> 1U) & 0x55555555U);
 *     Step 2: x = (x & 0x33333333U) + ((x >> 2U) & 0x33333333U);
 *     Step 3: x = (x + (x >> 4U)) & 0x0F0F0F0FU;
 *     Step 4: *out_count = (x * 0x01010101U) >> 24U;
 *   Reject `out_count == NULL` with -1; return 0 on success.
 */
int ex05_popcount_swar(uint32_t x, uint32_t *out_count)
{
    C99_UNUSED(x);
    C99_UNUSED(out_count);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 05, Drill 5.5): Exact power-of-two test (`x == 2^k`).
 *   Reject `out_is_pow2 == NULL` with -1; set `*out_is_pow2 = 1` iff `x` has
 *   EXACTLY ONE bit set (`x == 0` MUST set `0`!), and return 0.
 */
int ex05_is_power_of_two(uint32_t x, int *out_is_pow2)
{
    C99_UNUSED(x);
    C99_UNUSED(out_is_pow2);
    return C99_DRILL_UNIMPLEMENTED;
}

#if defined(__STDC_HOSTED__) && (__STDC_HOSTED__ == 1)
int main(int argc, char *argv[])
{
    int strict = (argc > 1 && argv[1][0] == '1');
    c99_drill_suite_t suite;
    uint32_t out = 0U;
    int flag = -1;

    c99_suite_init(&suite, strict);

    /* Drill 5.1 */
    {
        bit_slice_t s1 = {4U, 3U};
        bit_slice_t s_full = {31U, 32U};
        bit_slice_t s_bad = {2U, 4U};
        int rc = ex05_getbits(UINT32_C(0xAF), s1, &out);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t full = 0U;
        int ok = (rc == 0 && out == 3U) &&
                 (ex05_getbits(UINT32_C(0xDEADBEEF), s_full, &full) == 0 &&
                  full == UINT32_C(0xDEADBEEF)) &&
                 (ex05_getbits(0xAFU, s_bad, &full) == -1);
        c99_drill_record(&suite, "Day05.1_getbits_safe", impl, ok,
                         "K&R getbits + width==32 shift-UB guard");
    }

    /* Drill 5.2 */
    {
        bit_slice_t s1 = {4U, 3U};
        bit_slice_t s_full = {31U, 32U};
        int rc = ex05_setbits(UINT32_C(0xAF), s1, 0U, &out);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t full = 0U;
        int ok = (rc == 0 && out == UINT32_C(0xA3)) &&
                 (ex05_setbits(UINT32_C(0x11111111), s_full, UINT32_C(0xCAFEBABE), &full) == 0 &&
                  full == UINT32_C(0xCAFEBABE));
        c99_drill_record(&suite, "Day05.2_setbits_safe", impl, ok,
                         "K&R setbits + width==32 shift-UB guard");
    }

    /* Drill 5.3 */
    {
        int rc = ex05_rightrot32(UINT32_C(0x80000001), 1U, &out);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t r0 = 0U, r32 = 0U;
        int ok = (rc == 0 && out == UINT32_C(0xC0000000)) &&
                 (ex05_rightrot32(UINT32_C(0x12345678), 0U, &r0) == 0 && r0 == UINT32_C(0x12345678)) &&
                 (ex05_rightrot32(UINT32_C(0x12345678), 32U, &r32) == 0 && r32 == UINT32_C(0x12345678));
        c99_drill_record(&suite, "Day05.3_rightrot32", impl, ok,
                         "UB-free 32-bit right rotate on rot=0 and rot=32");
    }

    /* Drill 5.4 */
    {
        int rc = ex05_popcount_swar(UINT32_C(0xF0F0F0F0), &out);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t c0 = 99U, c_max = 0U;
        int ok = (rc == 0 && out == 16U) &&
                 (ex05_popcount_swar(0U, &c0) == 0 && c0 == 0U) &&
                 (ex05_popcount_swar(UINT32_MAX, &c_max) == 0 && c_max == 32U);
        c99_drill_record(&suite, "Day05.4_popcount_swar", impl, ok,
                         "Parallel SWAR Hamming weight");
    }

    /* Drill 5.5 */
    {
        int rc = ex05_is_power_of_two(UINT32_C(0x80000000), &flag);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int f0 = 1, f6 = 1;
        int ok = (rc == 0 && flag == 1) &&
                 (ex05_is_power_of_two(0U, &f0) == 0 && f0 == 0) &&
                 (ex05_is_power_of_two(6U, &f6) == 0 && f6 == 0);
        c99_drill_record(&suite, "Day05.5_is_power_of_two", impl, ok,
                         "Exact power-of-two test (0 rejected)");
    }

    return c99_suite_finish(&suite, "Day 05 (Bitwise Algebra, 4-ISA & Alder Lake)");
}
#endif /* __STDC_HOSTED__ */
