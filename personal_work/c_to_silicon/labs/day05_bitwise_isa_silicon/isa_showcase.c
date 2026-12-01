/*
 * isa_showcase.c — Pure Freestanding C99 Bitwise Kernels for 5-Target Audit
 *
 * Inspect with:
 *   ../../scripts/isa_compare.sh isa_showcase.c
 */

#include "c99_flightcheck.h"

uint32_t bitfield_pack(uint32_t ver, uint32_t flags);
uint32_t clear_lowest_one(uint32_t x);
uint32_t isolate_lowest_one(uint32_t x);
uint32_t and_not_mask(uint32_t mask_to_clear, uint32_t val);
uint32_t rotate_right32(uint32_t x, unsigned int r);
uint32_t load_be32_bytes(const unsigned char b[4]);
uint32_t kernighan_popcount32(uint32_t x);

/* AArch64: `lsl` + `bfi`; x86-64: shifts + `leal`; RV64: `slliw` + `slli` + `srli` + `or` */
uint32_t bitfield_pack(uint32_t ver, uint32_t flags)
{
    return ((ver & 7U) << 29U) | ((flags & 31U) << 24U);
}

/* Alder Lake BMI1: `blsrl %edi, %eax` */
uint32_t clear_lowest_one(uint32_t x)
{
    return x & (x - 1U);
}

/* Alder Lake BMI1: `blsil %edi, %eax` */
uint32_t isolate_lowest_one(uint32_t x)
{
    return x & (~x + 1U);
}

/* Alder Lake BMI1: `andnl %esi, %edi, %eax`; AArch64: `bic w0, w1, w0` */
uint32_t and_not_mask(uint32_t mask_to_clear, uint32_t val)
{
    return (~mask_to_clear) & val;
}

/* UB-free idiom recognized by GCC & Clang as single hardware `rorl` / `ror`! */
uint32_t rotate_right32(uint32_t x, unsigned int r)
{
    unsigned int k = r & 31U;
    return (x >> k) | (x << ((0U - k) & 31U));
}

/* Alder Lake: `movbel (%rdi), %eax`; AArch64 LE: `ldr` + `rev`; AArch64 BE: pure `ldr`! */
uint32_t load_be32_bytes(const unsigned char b[4])
{
    return ((uint32_t)b[0] << 24U) |
           ((uint32_t)b[1] << 16U) |
           ((uint32_t)b[2] << 8U)  |
           ((uint32_t)b[3]);
}

/* Alder Lake: loop vanishes into single `popcntl %edi, %eax`! */
uint32_t kernighan_popcount32(uint32_t x)
{
    uint32_t count = 0U;
    while (x != 0U) {
        x &= (x - 1U);
        count++;
    }
    return count;
}
