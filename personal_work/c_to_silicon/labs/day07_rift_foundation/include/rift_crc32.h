/*
 * rift_crc32.h — ISO-HDLC Reflected CRC-32 (Zero-Allocation Streaming & Bitwise)
 */

#ifndef RIFT_CRC32_H
#define RIFT_CRC32_H

#include "c99_flightcheck.h"

#define RIFT_CRC32_POLY UINT32_C(0xEDB88320)
#define RIFT_CRC32_INIT UINT32_C(0xFFFFFFFF)

/* Streaming API: allows hashing discontiguous header + key + value with 0 malloc! */
uint32_t rift_crc32_init(void);
uint32_t rift_crc32_update(uint32_t state, const unsigned char *data, size_t len);
uint32_t rift_crc32_finalize(uint32_t state);

/* One-shot helpers */
uint32_t rift_crc32_compute(const unsigned char *data, size_t len);
uint32_t rift_crc32_bitwise_ref(const unsigned char *data, size_t len);

#endif /* RIFT_CRC32_H */
