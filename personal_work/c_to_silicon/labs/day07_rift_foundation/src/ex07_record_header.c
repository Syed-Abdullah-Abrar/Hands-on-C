/*
 * ex07_record_header.c — Day 07 Capstone Drills: RIFT 32B Record Codec & Parser
 *
 * Refer to `FORMAT.md` for exact byte offsets `0..31` and validation rules!
 */

#include "rift_checked_math.h"
#include "rift_crc32.h"
#include "rift_endian.h"
#include "rift_record.h"

/*
 * TODO(Day 07, Drill 7.1): Serialize a 32-byte RIFT v1 Record Header into `out_hdr`.
 *
 * Validation & Serialization Contract (FORMAT.md §2):
 *   1. Reject `rec == NULL` or `out_hdr == NULL` with -1.
 *   2. `rec->type` must be `RIFT_REC_TYPE_PUT` (1) or `RIFT_REC_TYPE_DELETE` (2).
 *   3. `rec->key_len` must satisfy `1 <= key_len <= RIFT_MAX_KEY_LEN`, and `rec->key != NULL`.
 *   4. For `DELETE`, `rec->value_len` MUST equal `0`.
 *      For `PUT`, `rec->value_len <= RIFT_MAX_VAL_LEN`, and if `value_len > 0` then `rec->value != NULL`.
 *   5. Compute `total_size = 32U + key_len + value_len` using `rift_checked_add_u32`.
 *   6. Stream `payload_crc32` over `key || value` using `rift_crc32_init/update/finalize` (ZERO malloc!).
 *   7. Write offsets `0..27` into `out_hdr` in Little-Endian (`reserved[5..7] = 0`).
 *   8. Stream `record_crc32` over `out_hdr[0..27] || key || value`, write at offset `28..31`, and return 0.
 */
int rift_record_header_encode(const rift_record_view_t *rec,
                              unsigned char out_hdr[RIFT_RECORD_HEADER_BYTES])
{
    C99_UNUSED(rec);
    C99_UNUSED(out_hdr);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 07, Drill 7.2): Adversarially validate a complete RIFT record inside `buf[0..buf_len-1]`.
 *
 * Validation Contract:
 *   1. Reject `buf == NULL`, `out_parsed == NULL`, or `buf_len < RIFT_RECORD_HEADER_BYTES` (32) with -1.
 *   2. Decode offsets `0..31` using `rift_load_u{32,64}_le`.
 *   3. Reject nonzero `reserved` bytes (`buf[5]`, `buf[6]`, `buf[7]`).
 *   4. Validate `type` (`PUT` or `DELETE`), `1 <= key_len <= RIFT_MAX_KEY_LEN`,
 *      `value_len <= RIFT_MAX_VAL_LEN`, and `DELETE => value_len == 0`.
 *   5. Compute expected `32U + key_len + value_len` via `rift_checked_add_u32` and verify
 *      it equals `total_size`.
 *   6. Verify the entire record fits inside `buf_len` (`rift_checked_slice_bounds(0, total_size, buf_len)`).
 *   7. Recompute `payload_crc32` (over `buf[32 .. total_size-1]`) AND `record_crc32`
 *      (over `buf[0..27]` followed by `buf[32 .. total_size-1]`); reject any mismatch with -1!
 *   8. Populate `*out_parsed` and return 0.
 */
int rift_record_header_validate(const unsigned char *buf,
                                size_t buf_len,
                                rift_parsed_header_t *out_parsed)
{
    C99_UNUSED(buf);
    C99_UNUSED(buf_len);
    C99_UNUSED(out_parsed);
    return C99_DRILL_UNIMPLEMENTED;
}
