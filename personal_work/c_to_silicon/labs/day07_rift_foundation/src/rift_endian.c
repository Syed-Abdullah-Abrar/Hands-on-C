/*
 * rift_endian.c — Pure Byte-Slice Little-Endian Serialization (ISO C99)
 *
 * Zero unaligned pointer casts (`(uint32_t *)ptr` is UB on unaligned buffers and
 * wrong on Big-Endian CPUs!). Modern GCC & Clang recognize these exact idioms
 * and emit optimal unaligned loads/stores (+ `rev` on Big-Endian targets!).
 */

#include "rift_endian.h"

void rift_store_u16_le(unsigned char out[2], uint16_t v)
{
    out[0] = (unsigned char)(v & 0xFFU);
    out[1] = (unsigned char)((v >> 8U) & 0xFFU);
}

void rift_store_u32_le(unsigned char out[4], uint32_t v)
{
    out[0] = (unsigned char)(v & 0xFFU);
    out[1] = (unsigned char)((v >> 8U) & 0xFFU);
    out[2] = (unsigned char)((v >> 16U) & 0xFFU);
    out[3] = (unsigned char)((v >> 24U) & 0xFFU);
}

void rift_store_u64_le(unsigned char out[8], uint64_t v)
{
    out[0] = (unsigned char)(v & 0xFFU);
    out[1] = (unsigned char)((v >> 8U) & 0xFFU);
    out[2] = (unsigned char)((v >> 16U) & 0xFFU);
    out[3] = (unsigned char)((v >> 24U) & 0xFFU);
    out[4] = (unsigned char)((v >> 32U) & 0xFFU);
    out[5] = (unsigned char)((v >> 40U) & 0xFFU);
    out[6] = (unsigned char)((v >> 48U) & 0xFFU);
    out[7] = (unsigned char)((v >> 56U) & 0xFFU);
}

uint16_t rift_load_u16_le(const unsigned char in[2])
{
    return (uint16_t)(((uint16_t)in[0]) | ((uint16_t)in[1] << 8U));
}

uint32_t rift_load_u32_le(const unsigned char in[4])
{
    return ((uint32_t)in[0]) |
           ((uint32_t)in[1] << 8U) |
           ((uint32_t)in[2] << 16U) |
           ((uint32_t)in[3] << 24U);
}

uint64_t rift_load_u64_le(const unsigned char in[8])
{
    return ((uint64_t)in[0]) |
           ((uint64_t)in[1] << 8U) |
           ((uint64_t)in[2] << 16U) |
           ((uint64_t)in[3] << 24U) |
           ((uint64_t)in[4] << 32U) |
           ((uint64_t)in[5] << 40U) |
           ((uint64_t)in[6] << 48U) |
           ((uint64_t)in[7] << 56U);
}
