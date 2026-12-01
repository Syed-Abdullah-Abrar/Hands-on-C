/*
 * telemetry.c — Day 06 Capstone Implementation (Freestanding-Compatible C99)
 */

#include "telemetry.h"

/*
 * TODO(Day 06, Drill 6.1): Implement `telemetry_pack`.
 *   1. If `hdr == NULL` or `out_raw == NULL`, return -1.
 *   2. Validate `version <= TELEMETRY_VERSION_MAX`, `flags <= TELEMETRY_FLAGS_MAX`,
 *      `length <= TELEMETRY_LENGTH_MAX`, `sequence <= TELEMETRY_SEQUENCE_MAX`.
 *      If any field exceeds its bound, return -1 WITHOUT modifying `*out_raw`.
 *   3. Pack all four fields into `*out_raw` using unsigned shifts and bitwise OR,
 *      and return 0.
 */
int telemetry_pack(const telemetry_header_t *hdr, uint32_t *out_raw)
{
    C99_UNUSED(hdr);
    C99_UNUSED(out_raw);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 06, Drill 6.2): Implement field extractors and `telemetry_unpack`.
 *   Reject `out_hdr == NULL` in `telemetry_unpack` with -1; populate all 4 fields
 *   using the extractors and return 0.
 */
uint32_t telemetry_get_version(uint32_t raw)
{
    C99_UNUSED(raw);
    return 0U;
}

uint32_t telemetry_get_flags(uint32_t raw)
{
    C99_UNUSED(raw);
    return 0U;
}

uint32_t telemetry_get_length(uint32_t raw)
{
    C99_UNUSED(raw);
    return 0U;
}

uint32_t telemetry_get_sequence(uint32_t raw)
{
    C99_UNUSED(raw);
    return 0U;
}

int telemetry_unpack(uint32_t raw, telemetry_header_t *out_hdr)
{
    C99_UNUSED(raw);
    C99_UNUSED(out_hdr);
    return C99_DRILL_UNIMPLEMENTED;
}
