/*
 * ref_ieee754_probe.c — Strict-Aliasing-Safe IEEE 754 Dissector & ULP Probe
 */

#include "c99_flightcheck.h"
#include <float.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int fp32_is_ordered_self(float x);

static uint32_t fp32_bits(float f)
{
    uint32_t u = 0U;
    /* 100% legal ISO C99 §6.5p7; compiles to a single `movd %xmm0, %eax` at -O2 */
    memcpy(&u, &f, sizeof(u));
    return u;
}

static void print_fp32_anatomy(const char *label, float f)
{
    uint32_t b = fp32_bits(f);
    uint32_t sign = (b >> 31U) & 1U;
    uint32_t exp_raw = (b >> 23U) & 0xFFU;
    uint32_t frac = b & 0x7FFFFFU;

    printf("  %-18s : bits=0x%08" PRIX32 " | s=%" PRIu32 " | E=%3" PRIu32 " | m=0x%06" PRIX32 "\n",
           label, b, sign, exp_raw, frac);
}

/* Kept external so `objdump -d --disassemble=fp32_is_ordered_self` shows ucomiss + setnp */
int fp32_is_ordered_self(float x)
{
    return x == x;
}

int main(void)
{
    float pos_zero = +0.0f;
    float neg_zero = -0.0f;
    float sub_min = 0.0f;
    uint32_t one_bit = UINT32_C(0x00000001);
    volatile float big = 16777216.0f; /* 2^24: ULP spacing becomes 2.0f */
    float nan_val = (float)(0.0 / 0.0);

    memcpy(&sub_min, &one_bit, sizeof(sub_min));

    printf("[IEEE 754] FLT_RADIX=%d FLT_MANT_DIG=%d DBL_MANT_DIG=%d\n",
           FLT_RADIX, FLT_MANT_DIG, DBL_MANT_DIG);
    print_fp32_anatomy("+0.0f", pos_zero);
    print_fp32_anatomy("-0.0f", neg_zero);
    print_fp32_anatomy("min subnormal", sub_min);
    print_fp32_anatomy("1.5f (0x3FC00000)", 1.5f);
    print_fp32_anatomy("2^24 (16777216)", big);

    printf("[ULP @ 2^24] 2^24 + 1.0f = %.1f | 2^24 + 2.0f = %.1f\n",
           (double)(big + 1.0f), (double)(big + 2.0f));
    printf("[ZERO & NAN] (-0.0f == +0.0f)=%d | ordered(NaN)=%d\n",
           (neg_zero == pos_zero), fp32_is_ordered_self(nan_val));

    return ((big + 1.0f) == 16777216.0f &&
            (big + 2.0f) == 16777218.0f &&
            fp32_is_ordered_self(nan_val) == 0)
               ? 0
               : 1;
}
