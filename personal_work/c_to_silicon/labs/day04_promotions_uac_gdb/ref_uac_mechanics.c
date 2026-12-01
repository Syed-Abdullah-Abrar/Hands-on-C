/*
 * ref_uac_mechanics.c — Promotions, UAC & Signed/Unsigned Division Codegen
 */

#include "c99_flightcheck.h"
#include <stdint.h>
#include <stdio.h>

int eval_extend_shift(int a, short b);
int sdiv8_c99(int x);
unsigned int udiv8_c99(unsigned int x);

/* Matches modules/module_01.md §3: movswl + sarl + movzbl + addl */
int eval_extend_shift(int a, short b)
{
    int masked_a = (int)((unsigned int)a & 0xFFU);
    return masked_a + (b >> 2);
}

/* Signed division by 8: requires +7 bias for negative x before `sar $3`! */
int sdiv8_c99(int x)
{
    return x / 8;
}

/* Unsigned division by 8: single logical right shift `shr $3`! */
unsigned int udiv8_c99(unsigned int x)
{
    return x / 8U;
}

int main(void)
{
    uint8_t u1 = 250U;
    uint8_t u2 = 10U;
    int promoted_sum = u1 + u2; /* Integer promotion -> int 260 */
    int ext_res = eval_extend_shift(0x12AB, (short)-8);
    int s_neg = sdiv8_c99(-7);
    unsigned int u_pos = udiv8_c99(64U);

    /* LP64 check: long (64b) covers all values of unsigned int (32b) */
    int lp64_cmp = ((long)-1 < (unsigned int)1U);

    printf("[PROMO] uint8(250) + uint8(10) = %d\n", promoted_sum);
    printf("[EXT]   eval_extend_shift(0x12AB, -8) = %d\n", ext_res);
    printf("[DIV]   sdiv8_c99(-7) = %d | udiv8_c99(64) = %u\n", s_neg, u_pos);
    printf("[LP64]  (long)-1 < (unsigned int)1U = %d\n", lp64_cmp);

    return (promoted_sum == 260 && ext_res == (0xAB - 2) && s_neg == 0 && lp64_cmp == 1)
               ? 0
               : 1;
}
