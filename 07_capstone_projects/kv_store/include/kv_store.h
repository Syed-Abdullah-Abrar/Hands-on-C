#ifndef KV_STORE_H
#define KV_STORE_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#define KV_FILE_MAGIC   0x5453564BU  /* "KVST" */
#define KV_RECORD_MAGIC 0x52454344U  /* "RECD" */
#define KV_FORMAT_VER   1

#define KV_FLAG_ACTIVE  0x01
#define KV_FLAG_DELETED 0x02

/* Status Return Codes */
#define KV_SUCCESS             0
#define KV_ERR_NOT_FOUND     (-1)
#define KV_ERR_BUFFER_SMALL  (-2)
#define KV_ERR_CORRUPT       (-3)
#define KV_ERR_IO            (-4)
#define KV_ERR_INVALID_ARG   (-5)

/* Fixed-size 32-byte Database File Header */
typedef struct {
    uint32_t magic;         /* KV_FILE_MAGIC */
    uint32_t version;       /* KV_FORMAT_VER */
    uint64_t created_at;    /* POSIX epoch seconds */
    uint32_t record_count;  /* Total physical records appended */
    uint32_t active_count;  /* Number of currently active keys */
    uint8_t  reserved[8];   /* Future flags / padding */
} kv_file_header_t;

/* Fixed-size 24-byte Record Header */
typedef struct {
    uint32_t magic;         /* KV_RECORD_MAGIC */
    uint32_t key_len;       /* Byte length of key string */
    uint32_t val_len;       /* Byte length of value payload */
    uint32_t flags;         /* KV_FLAG_ACTIVE or KV_FLAG_DELETED */
    uint32_t crc32;         /* IEEE 802.3 CRC32 of [key + value] */
    uint32_t header_crc;    /* CRC32 of first 20 bytes of record header */
} kv_record_header_t;

typedef struct kv_store kv_store_t;

/* Core Storage Engine API */
kv_store_t* kv_open(const char* path);
int         kv_put(kv_store_t* kv, const char* key, const void* val, size_t val_len);
int         kv_get(kv_store_t* kv, const char* key, void* buf, size_t* val_len);
int         kv_delete(kv_store_t* kv, const char* key);
void        kv_close(kv_store_t* kv);
int         kv_compact(kv_store_t* kv); /* Garbage collection of dead tombstones */

#endif /* KV_STORE_H */
