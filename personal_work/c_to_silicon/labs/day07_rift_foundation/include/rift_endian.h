/*
 * rift_endian.h — Alignment-Safe, Host-Independent Little-Endian Byte Codec
 */

#ifndef RIFT_ENDIAN_H
#define RIFT_ENDIAN_H

#include "c99_flightcheck.h"

void rift_store_u16_le(unsigned char out[2], uint16_t v);
void rift_store_u32_le(unsigned char out[4], uint32_t v);
void rift_store_u64_le(unsigned char out[8], uint64_t v);

uint16_t rift_load_u16_le(const unsigned char in[2]);
uint32_t rift_load_u32_le(const unsigned char in[4]);
uint64_t rift_load_u64_le(const unsigned char in[8]);

#endif /* RIFT_ENDIAN_H */
