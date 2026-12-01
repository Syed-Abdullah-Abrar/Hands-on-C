/*
 * test_rift_m2.c — Reference Core Verification + Adversarial Record Parser Suite
 */

#include "rift_checked_math.h"
#include "rift_crc32.h"
#include "rift_endian.h"
#include "rift_record.h"
#include <stdio.h>
#include <string.h>

static int verify_reference_foundation(void)
{
    size_t out_sz = 0U;
    uint32_t out_u32 = 0U;
    unsigned char unaligned[16];
    const unsigned char vec_123[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    const unsigned char vec_a[] = {'A'};

    /* 1. Checked math overflow & bounds guards */
    if (rift_checked_add_size((size_t)-1, 1U, &out_sz) != -1 ||
        rift_checked_mul_size((size_t)-1, 2U, &out_sz) != -1 ||
        rift_checked_add_u32(UINT32_C(0xFFFFFFF0), 32U, &out_u32) != -1 ||
        rift_checked_slice_bounds(20U, 15U, 32U) != -1 ||
        rift_checked_slice_bounds(32U, 0U, 32U) != 0) {
        fprintf(stderr, "[FAIL] rift_checked_math failed boundary check!\n");
        return 0;
    }

    /* 2. Unaligned little-endian serialization round-trip */
    memset(unaligned, 0, sizeof(unaligned));
    rift_store_u16_le(&unaligned[1], UINT16_C(0xBEEF));
    rift_store_u32_le(&unaligned[3], UINT32_C(0x12345678));
    rift_store_u64_le(&unaligned[7], UINT64_C(0x0123456789ABCDEF));
    if (unaligned[3] != 0x78U || unaligned[6] != 0x12U ||
        rift_load_u16_le(&unaligned[1]) != UINT16_C(0xBEEF) ||
        rift_load_u32_le(&unaligned[3]) != UINT32_C(0x12345678) ||
        rift_load_u64_le(&unaligned[7]) != UINT64_C(0x0123456789ABCDEF)) {
        fprintf(stderr, "[FAIL] rift_endian failed unaligned round-trip!\n");
        return 0;
    }

    /* 3. ISO-HDLC CRC32 standard vectors + bitwise == table equivalence */
    if (rift_crc32_compute(NULL, 0U) != UINT32_C(0x00000000) ||
        rift_crc32_compute(vec_a, 1U) != UINT32_C(0xD3D99E8B) ||
        rift_crc32_bitwise_ref(vec_a, 1U) != UINT32_C(0xD3D99E8B) ||
        rift_crc32_compute(vec_123, 9U) != UINT32_C(0xCBF43926) ||
        rift_crc32_bitwise_ref(vec_123, 9U) != UINT32_C(0xCBF43926)) {
        fprintf(stderr, "[FAIL] rift_crc32 failed ISO-HDLC test vector!\n");
        return 0;
    }

    return 1;
}

static int test_drill_encode(int *out_impl, unsigned char valid_rec_out[39])
{
    static const unsigned char k[] = {'c', 'a', 't'};
    static const unsigned char v[] = {'b', 'l', 'u', 'e'};
    unsigned char hdr[RIFT_RECORD_HEADER_BYTES];
    rift_record_view_t put_rec;
    rift_record_view_t bad_del;
    int rc;

    put_rec.type = RIFT_REC_TYPE_PUT;
    put_rec.sequence = 1ULL;
    put_rec.key = k;
    put_rec.key_len = 3U;
    put_rec.value = v;
    put_rec.value_len = 4U;

    rc = rift_record_header_encode(&put_rec, hdr);
    if (rc == C99_DRILL_UNIMPLEMENTED) {
        *out_impl = 0;
        return 0;
    }
    *out_impl = 1;
    if (rc != 0) {
        return 0;
    }

    /* Assemble full 39-byte record (`header[32] || "cat" || "blue"`) */
    memcpy(valid_rec_out, hdr, 32U);
    memcpy(&valid_rec_out[32], k, 3U);
    memcpy(&valid_rec_out[35], v, 4U);

    /* Verify DELETE with nonzero value_len is rejected */
    bad_del = put_rec;
    bad_del.type = RIFT_REC_TYPE_DELETE;
    if (rift_record_header_encode(&bad_del, hdr) != -1 ||
        rift_record_header_encode(NULL, hdr) != -1) {
        return 0;
    }
    return (rift_load_u32_le(&hdr[0]) == 39U && hdr[4] == RIFT_REC_TYPE_PUT);
}

static int test_drill_validate(int *out_impl, const unsigned char valid_rec[39])
{
    unsigned char mutant[39];
    rift_parsed_header_t parsed;
    int rc = rift_record_header_validate(valid_rec, 39U, &parsed);

    if (rc == C99_DRILL_UNIMPLEMENTED) {
        *out_impl = 0;
        return 0;
    }
    *out_impl = 1;
    if (rc != 0 || parsed.total_size != 39U || parsed.sequence != 1ULL ||
        parsed.key_len != 3U || parsed.value_len != 4U) {
        return 0;
    }

    /* Adversarial 1: Truncated tail (38 bytes instead of 39) */
    if (rift_record_header_validate(valid_rec, 38U, &parsed) != -1) {
        return 0;
    }

    /* Adversarial 2: Nonzero reserved byte at offset 6 */
    memcpy(mutant, valid_rec, sizeof(mutant));
    mutant[6] = 1U;
    if (rift_record_header_validate(mutant, 39U, &parsed) != -1) {
        return 0;
    }

    /* Adversarial 3: Single-bit payload flip caught by CRC32 */
    memcpy(mutant, valid_rec, sizeof(mutant));
    mutant[36] ^= 0x01U;
    if (rift_record_header_validate(mutant, 39U, &parsed) != -1) {
        return 0;
    }

    /* Adversarial 4: Integer-overflowing key_len (0xFFFFFFF0) */
    memcpy(mutant, valid_rec, sizeof(mutant));
    rift_store_u32_le(&mutant[16], UINT32_C(0xFFFFFFF0));
    if (rift_record_header_validate(mutant, 39U, &parsed) != -1) {
        return 0;
    }

    return 1;
}

int main(int argc, char *argv[])
{
    int strict = (argc > 1 && argv[1][0] == '1');
    c99_drill_suite_t suite;
    unsigned char rec_buf[39];
    int impl_enc = 0;
    int impl_val = 0;
    int ok_enc, ok_val;

    memset(rec_buf, 0, sizeof(rec_buf));
    if (!verify_reference_foundation()) {
        return 1;
    }
    printf("[PASS] RIFT M2 Reference Core (Checked Math + Unaligned LE + CRC32 0xCBF43926)\n");

    c99_suite_init(&suite, strict);

    ok_enc = test_drill_encode(&impl_enc, rec_buf);
    c99_drill_record(&suite, "Day07.1_rift_header_encode", impl_enc, ok_enc,
                     "Encode 32B RIFT record header + streaming CRCs");

    /* Only run positive validation check if encode produced a real record */
    if (!impl_enc) {
        int probe = rift_record_header_validate(rec_buf, sizeof(rec_buf), &(rift_parsed_header_t){0});
        impl_val = (probe != C99_DRILL_UNIMPLEMENTED);
        ok_val = 0;
    } else {
        ok_val = test_drill_validate(&impl_val, rec_buf);
    }
    c99_drill_record(&suite, "Day07.2_rift_header_validate", impl_val, ok_val,
                     "Reject truncated, overflowed, reserved, & CRC-corrupted records");

    return c99_suite_finish(&suite, "Day 07 Capstone (RIFT Binary Storage Foundation)");
}
