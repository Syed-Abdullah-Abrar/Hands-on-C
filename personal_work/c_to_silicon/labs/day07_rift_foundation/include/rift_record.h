/*
 * rift_record.h — 32-Byte RIFT v1 Log Record Header API (Drills 7.1 & 7.2)
 */

#ifndef RIFT_RECORD_H
#define RIFT_RECORD_H

#include "c99_flightcheck.h"

#define RIFT_RECORD_HEADER_BYTES 32U
#define RIFT_MAX_KEY_LEN         UINT32_C(65536)       /* 64 KiB max key */
#define RIFT_MAX_VAL_LEN         UINT32_C(16777216)    /* 16 MiB max value */

#define RIFT_REC_TYPE_PUT        1U
#define RIFT_REC_TYPE_DELETE     2U

typedef struct {
    uint8_t type;
    uint64_t sequence;
    const unsigned char *key;
    uint32_t key_len;
    const unsigned char *value;
    uint32_t value_len;
} rift_record_view_t;

typedef struct {
    uint32_t total_size;
    uint8_t type;
    uint64_t sequence;
    uint32_t key_len;
    uint32_t value_len;
    uint32_t payload_crc32;
    uint32_t record_crc32;
} rift_parsed_header_t;

int rift_record_header_encode(const rift_record_view_t *rec,
                              unsigned char out_hdr[RIFT_RECORD_HEADER_BYTES]);

int rift_record_header_validate(const unsigned char *buf,
                                size_t buf_len,
                                rift_parsed_header_t *out_parsed);

#endif /* RIFT_RECORD_H */
