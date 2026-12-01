/*
 * test_telemetry.c — Boundary, Rejection & 10,000-Vector Round-Trip Torture Suite
 */

#include "telemetry.h"

static uint32_t xorshift32(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    *state = x;
    return x;
}

static int verify_pack_contracts(int *out_implemented)
{
    uint32_t raw = UINT32_C(0xDEADBEEF);
    const telemetry_header_t z_hdr = {0U, 0U, 0U, 0U};
    const telemetry_header_t max_hdr = {7U, 31U, 4095U, 4095U};
    const telemetry_header_t vec_hdr = {5U, 0x1AU, 1025U, 4095U};
    const telemetry_header_t bad_v = {8U, 0U, 0U, 0U};
    const telemetry_header_t bad_f = {0U, 32U, 0U, 0U};
    const telemetry_header_t bad_l = {0U, 0U, 4096U, 0U};
    const telemetry_header_t bad_s = {0U, 0U, 0U, 4096U};

    int rc = telemetry_pack(&z_hdr, &raw);
    if (rc == C99_DRILL_UNIMPLEMENTED) {
        *out_implemented = 0;
        return 0;
    }
    *out_implemented = 1;
    if (rc != 0 || raw != 0U) {
        return 0;
    }
    if (telemetry_pack(&max_hdr, &raw) != 0 || raw != UINT32_MAX) {
        return 0;
    }
    if (telemetry_pack(&vec_hdr, &raw) != 0 || raw != UINT32_C(0xBA401FFF)) {
        return 0;
    }

    /* Verify invalid inputs return -1 AND preserve destination `sentinel` */
    raw = UINT32_C(0xCAFEBABE);
    if (telemetry_pack(NULL, &raw) != -1 || telemetry_pack(&z_hdr, NULL) != -1) {
        return 0;
    }
    if (telemetry_pack(&bad_v, &raw) != -1 ||
        telemetry_pack(&bad_f, &raw) != -1 ||
        telemetry_pack(&bad_l, &raw) != -1 ||
        telemetry_pack(&bad_s, &raw) != -1 ||
        raw != UINT32_C(0xCAFEBABE)) {
        return 0;
    }
    return 1;
}

static int verify_10k_roundtrips(int *out_implemented)
{
    telemetry_header_t decoded;
    uint32_t rng = UINT32_C(0x13579BDF);
    unsigned int i;

    int rc = telemetry_unpack(UINT32_C(0xBA401FFF), &decoded);
    if (rc == C99_DRILL_UNIMPLEMENTED) {
        *out_implemented = 0;
        return 0;
    }
    *out_implemented = 1;
    if (rc != 0 || telemetry_unpack(0U, NULL) != -1) {
        return 0;
    }
    if (decoded.version != 5U || decoded.flags != 0x1AU ||
        decoded.length != 1025U || decoded.sequence != 4095U) {
        return 0;
    }

    /* 10,000 deterministic encode -> decode round-trip vectors */
    for (i = 0U; i < 10000U; ++i) {
        uint32_t r = xorshift32(&rng);
        telemetry_header_t in_h;
        telemetry_header_t out_h;
        uint32_t packed = 0U;

        in_h.version  = (r >> 29U) & TELEMETRY_VERSION_MAX;
        in_h.flags    = (r >> 24U) & TELEMETRY_FLAGS_MAX;
        in_h.length   = (r >> 12U) & TELEMETRY_LENGTH_MAX;
        in_h.sequence = r & TELEMETRY_SEQUENCE_MAX;

        if (telemetry_pack(&in_h, &packed) != 0) {
            return 0;
        }
        if (telemetry_unpack(packed, &out_h) != 0) {
            return 0;
        }
        if (out_h.version != in_h.version ||
            out_h.flags != in_h.flags ||
            out_h.length != in_h.length ||
            out_h.sequence != in_h.sequence) {
            return 0;
        }
    }
    return 1;
}

int main(int argc, char *argv[])
{
    int strict = (argc > 1 && argv[1][0] == '1');
    c99_drill_suite_t suite;
    int impl_pack = 0;
    int impl_unpack = 0;
    int ok_pack, ok_unpack;

    c99_suite_init(&suite, strict);

    ok_pack = verify_pack_contracts(&impl_pack);
    c99_drill_record(&suite, "Day06.1_telemetry_pack", impl_pack, ok_pack,
                     "Pack 4 bitfields + reject NULL & out-of-range fields");

    ok_unpack = verify_10k_roundtrips(&impl_unpack);
    c99_drill_record(&suite, "Day06.2_telemetry_unpack_10k", impl_unpack, ok_unpack,
                     "Unpack + pass 10,000 round-trip vectors");

    return c99_suite_finish(&suite, "Day 06 Capstone (Telemetry Header Engine)");
}
