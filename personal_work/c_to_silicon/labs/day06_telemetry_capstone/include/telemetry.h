/*
 * telemetry.h — 32-Bit Binary Telemetry Header Engine Contract (ISO C99)
 *
 * Bit Layout:
 *   [31:29] version  (3 bits,  0..7)
 *   [28:24] flags    (5 bits,  0..31)
 *   [23:12] length   (12 bits, 0..4095)
 *   [11:0]  sequence (12 bits, 0..4095)
 */

#ifndef C_TO_SILICON_TELEMETRY_H
#define C_TO_SILICON_TELEMETRY_H

#include "c99_flightcheck.h"

#define TELEMETRY_VERSION_SHIFT  29U
#define TELEMETRY_FLAGS_SHIFT    24U
#define TELEMETRY_LENGTH_SHIFT   12U
#define TELEMETRY_SEQUENCE_SHIFT 0U

#define TELEMETRY_VERSION_MAX    UINT32_C(0x7)
#define TELEMETRY_FLAGS_MAX      UINT32_C(0x1F)
#define TELEMETRY_LENGTH_MAX     UINT32_C(0xFFF)
#define TELEMETRY_SEQUENCE_MAX   UINT32_C(0xFFF)

typedef struct {
    uint32_t version;
    uint32_t flags;
    uint32_t length;
    uint32_t sequence;
} telemetry_header_t;

/* Pack validated header fields into `*out_raw`. Returns 0 on success, -1 on error. */
int telemetry_pack(const telemetry_header_t *hdr, uint32_t *out_raw);

/* Unpack 32-bit `raw` word into `*out_hdr`. Returns 0 on success, -1 if NULL. */
int telemetry_unpack(uint32_t raw, telemetry_header_t *out_hdr);

/* Pure field extractors */
uint32_t telemetry_get_version(uint32_t raw);
uint32_t telemetry_get_flags(uint32_t raw);
uint32_t telemetry_get_length(uint32_t raw);
uint32_t telemetry_get_sequence(uint32_t raw);

#endif /* C_TO_SILICON_TELEMETRY_H */
