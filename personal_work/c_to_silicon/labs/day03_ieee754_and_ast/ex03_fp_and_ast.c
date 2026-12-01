/*
 * ex03_fp_and_ast.c — Day 03 Drills: IEEE 754 Bit-Level Ops & Precedence
 */

#include "c99_flightcheck.h"
#include <float.h>

typedef enum {
    FP32_CLASS_ZERO      = 0,
    FP32_CLASS_SUBNORMAL = 1,
    FP32_CLASS_NORMAL    = 2,
    FP32_CLASS_INF       = 3,
    FP32_CLASS_NAN       = 4
} fp32_class_t;

/* Function prototypes */
int ex03_float_to_bits(float f, uint32_t *out_bits);
int ex03_fp32_classify_bits(uint32_t bits, fp32_class_t *out_class);
int ex03_fp32_ulp_distance(float a, float b, uint32_t *out_ulps);
int ex03_eval_mask_eq_zero(uint32_t x, uint32_t mask, int *out_is_zero);

/*
 * TODO(Day 03, Drill 3.1): Extract exact IEEE 754 binary32 bit pattern of `f`.
 *   1. Reject `out_bits == NULL` with -1.
 *   2. Must be strict-aliasing legal in ISO C99 AND freestanding-compatible
 *      (use `union { float f; uint32_t u; }` per C99 §6.5.2.3 footnote 82, or
 *      copy 4 `unsigned char` bytes!).
 *   3. Write bits to `*out_bits` and return 0.
 */
int ex03_float_to_bits(float f, uint32_t *out_bits)
{
    C99_UNUSED(f);
    C99_UNUSED(out_bits);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 03, Drill 3.2): Classify raw 32-bit IEEE 754 pattern WITHOUT <math.h>.
 *   Extract `exp = (bits >> 23U) & 0xFFU` and `frac = bits & 0x7FFFFFU`:
 *     - exp == 0   && frac == 0 -> FP32_CLASS_ZERO      (covers +0.0f and -0.0f)
 *     - exp == 0   && frac != 0 -> FP32_CLASS_SUBNORMAL
 *     - exp == 255 && frac == 0 -> FP32_CLASS_INF       (covers +Inf and -Inf)
 *     - exp == 255 && frac != 0 -> FP32_CLASS_NAN
 *     - 0 < exp < 255           -> FP32_CLASS_NORMAL
 *   Reject `out_class == NULL` with -1; return 0 on success.
 */
int ex03_fp32_classify_bits(uint32_t bits, fp32_class_t *out_class)
{
    C99_UNUSED(bits);
    C99_UNUSED(out_class);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 03, Drill 3.3): Compute exact ULP distance between two finite floats
 *   of the same sign (treating +0.0f and -0.0f as distance 0).
 *   Contract:
 *     1. If `out_ulps == NULL`, return -1.
 *     2. Convert `a` and `b` to `uint32_t` bits. Reject `Inf` or `NaN` (`exp == 255`) with -1.
 *     3. Canonicalize `-0.0f` (`0x80000000U`) to `0x00000000U`.
 *     4. If one non-zero operand is negative and the other non-zero operand is positive, return -1.
 *     5. Because IEEE 754 binary32 magnitudes are lexicographically ordered within
 *        each sign, `*out_ulps` for same-sign values is `|mag_a - mag_b|` where
 *        `mag = bits & 0x7FFFFFFFU`! Return 0.
 */
int ex03_fp32_ulp_distance(float a, float b, uint32_t *out_ulps)
{
    C99_UNUSED(a);
    C99_UNUSED(b);
    C99_UNUSED(out_ulps);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 03, Drill 3.4): Fix the classic GATE / C99 precedence trap `x & mask == 0`.
 *   Reject `out_is_zero == NULL` with -1; set `*out_is_zero = 1` iff ALL bits
 *   selected by `mask` in `x` are 0 (otherwise `0`), and return 0.
 */
int ex03_eval_mask_eq_zero(uint32_t x, uint32_t mask, int *out_is_zero)
{
    C99_UNUSED(x);
    C99_UNUSED(mask);
    C99_UNUSED(out_is_zero);
    return C99_DRILL_UNIMPLEMENTED;
}

#if defined(__STDC_HOSTED__) && (__STDC_HOSTED__ == 1)
int main(int argc, char *argv[])
{
    int strict = (argc > 1 && argv[1][0] == '1');
    c99_drill_suite_t suite;
    uint32_t bits = 0U;
    fp32_class_t cls = FP32_CLASS_NORMAL;
    uint32_t ulps = 99U;
    int is_z = -1;

    c99_suite_init(&suite, strict);

    /* Drill 3.1 */
    {
        int rc = ex03_float_to_bits(1.5f, &bits);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t nz = 0U;
        int ok = (rc == 0 && bits == UINT32_C(0x3FC00000)) &&
                 (ex03_float_to_bits(-0.0f, &nz) == 0 && nz == UINT32_C(0x80000000)) &&
                 (ex03_float_to_bits(1.0f, NULL) == -1);
        c99_drill_record(&suite, "Day03.1_float_to_bits", impl, ok,
                         "Strict-aliasing-safe binary32 bit extraction");
    }

    /* Drill 3.2 */
    {
        int rc = ex03_fp32_classify_bits(UINT32_C(0x80000000), &cls);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        fp32_class_t c_sub = FP32_CLASS_ZERO, c_inf = FP32_CLASS_ZERO, c_nan = FP32_CLASS_ZERO, c_nrm = FP32_CLASS_ZERO;
        int ok = (rc == 0 && cls == FP32_CLASS_ZERO) &&
                 (ex03_fp32_classify_bits(UINT32_C(0x00000001), &c_sub) == 0 && c_sub == FP32_CLASS_SUBNORMAL) &&
                 (ex03_fp32_classify_bits(UINT32_C(0xFF800000), &c_inf) == 0 && c_inf == FP32_CLASS_INF) &&
                 (ex03_fp32_classify_bits(UINT32_C(0x7FC00001), &c_nan) == 0 && c_nan == FP32_CLASS_NAN) &&
                 (ex03_fp32_classify_bits(UINT32_C(0x3F800000), &c_nrm) == 0 && c_nrm == FP32_CLASS_NORMAL);
        c99_drill_record(&suite, "Day03.2_fp32_classify_bits", impl, ok,
                         "Classify Zero, Subnormal, Normal, Inf, NaN from bits");
    }

    /* Drill 3.3 */
    {
        int rc = ex03_fp32_ulp_distance(16777216.0f, 16777218.0f, &ulps);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t z_ulps = 99U;
        float inf_f = (float)(1.0 / 0.0);
        int ok = (rc == 0 && ulps == 1U) &&
                 (ex03_fp32_ulp_distance(-0.0f, +0.0f, &z_ulps) == 0 && z_ulps == 0U) &&
                 (ex03_fp32_ulp_distance(-1.0f, 1.0f, &z_ulps) == -1) &&
                 (ex03_fp32_ulp_distance(inf_f, 1.0f, &z_ulps) == -1);
        c99_drill_record(&suite, "Day03.3_fp32_ulp_distance", impl, ok,
                         "Exact ULP distance + +/-0 handling + Inf/NaN rejection");
    }

    /* Drill 3.4 */
    {
        int rc = ex03_eval_mask_eq_zero(6U, 1U, &is_z);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int is_z2 = -1;
        int ok = (rc == 0 && is_z == 1) &&
                 (ex03_eval_mask_eq_zero(7U, 1U, &is_z2) == 0 && is_z2 == 0) &&
                 (ex03_eval_mask_eq_zero(6U, 1U, NULL) == -1);
        c99_drill_record(&suite, "Day03.4_eval_mask_eq_zero", impl, ok,
                         "Parenthesized (x & mask) == 0U check");
    }

    return c99_suite_finish(&suite, "Day 03 (IEEE 754 Lattice & AST Precedence)");
}
#endif /* __STDC_HOSTED__ */
