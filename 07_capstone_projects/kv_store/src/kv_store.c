#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "kv_store.h"
#include "crc32.h"

#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

/* Assert struct layout guarantees without non-standard pragmas */
typedef char assert_file_hdr_sz[(sizeof(kv_file_header_t) == 32) ? 1 : -1];
typedef char assert_recd_hdr_sz[(sizeof(kv_record_header_t) == 24) ? 1 : -1];

typedef struct hash_entry {
    char*              key;
    off_t              offset;
    uint32_t           val_len;
    struct hash_entry* next;
} hash_entry_t;

#define HASH_BUCKET_COUNT 1024

typedef struct {
    hash_entry_t* buckets[HASH_BUCKET_COUNT];
    size_t        active_count;
} hash_table_t;

struct kv_store {
    int              fd;
    char*            filepath;
    kv_file_header_t header;
    hash_table_t     index;
};

static char* my_strdup(const char* s) {
    size_t len = strlen(s);
    char* copy = (char*)malloc(len + 1);
    if (copy != NULL) {
        memcpy(copy, s, len + 1);
    }
    return copy;
}

static unsigned long hash_key(const char* str) {
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*str++) != 0) {
        hash = ((hash << 5) + hash) + (unsigned long)c;
    }
    return hash;
}

static hash_entry_t* hash_find(hash_table_t* ht, const char* key) {
    unsigned long h = hash_key(key) % HASH_BUCKET_COUNT;
    hash_entry_t* entry = ht->buckets[h];
    while (entry != NULL) {
        if (strcmp(entry->key, key) == 0) {
            return entry;
        }
        entry = entry->next;
    }
    return NULL;
}

static int hash_insert(hash_table_t* ht, const char* key, off_t offset, uint32_t val_len) {
    unsigned long h = hash_key(key) % HASH_BUCKET_COUNT;
    hash_entry_t* entry = ht->buckets[h];
    while (entry != NULL) {
        if (strcmp(entry->key, key) == 0) {
            entry->offset = offset;
            entry->val_len = val_len;
            return 0;
        }
        entry = entry->next;
    }

    hash_entry_t* new_entry = (hash_entry_t*)malloc(sizeof(hash_entry_t));
    if (new_entry == NULL) {
        return -1;
    }
    new_entry->key = my_strdup(key);
    if (new_entry->key == NULL) {
        free(new_entry);
        return -1;
    }
    new_entry->offset = offset;
    new_entry->val_len = val_len;
    new_entry->next = ht->buckets[h];
    ht->buckets[h] = new_entry;
    ht->active_count++;
    return 0;
}

static int hash_delete(hash_table_t* ht, const char* key) {
    unsigned long h = hash_key(key) % HASH_BUCKET_COUNT;
    hash_entry_t* curr = ht->buckets[h];
    hash_entry_t* prev = NULL;

    while (curr != NULL) {
        if (strcmp(curr->key, key) == 0) {
            if (prev == NULL) {
                ht->buckets[h] = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr->key);
            free(curr);
            ht->active_count--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

static void hash_free(hash_table_t* ht) {
    for (size_t i = 0; i < HASH_BUCKET_COUNT; i++) {
        hash_entry_t* entry = ht->buckets[i];
        while (entry != NULL) {
            hash_entry_t* next = entry->next;
            free(entry->key);
            free(entry);
            entry = next;
        }
        ht->buckets[i] = NULL;
    }
    ht->active_count = 0;
}

static ssize_t read_all(int fd, void* buf, size_t count) {
    size_t total = 0;
    char* p = (char*)buf;
    while (total < count) {
        ssize_t n = read(fd, p + total, count - total);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) break;
        total += (size_t)n;
    }
    return (ssize_t)total;
}

static ssize_t write_all(int fd, const void* buf, size_t count) {
    size_t total = 0;
    const char* p = (const char*)buf;
    while (total < count) {
        ssize_t n = write(fd, p + total, count - total);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        total += (size_t)n;
    }
    return (ssize_t)total;
}

kv_store_t* kv_open(const char* path) {
    if (path == NULL) {
        return NULL;
    }

    int fd = open(path, O_RDWR | O_CREAT, 0644);
    if (fd < 0) {
        return NULL;
    }

    kv_store_t* kv = (kv_store_t*)calloc(1, sizeof(kv_store_t));
    if (kv == NULL) {
        close(fd);
        return NULL;
    }
    kv->fd = fd;
    kv->filepath = my_strdup(path);
    if (kv->filepath == NULL) {
        close(fd);
        free(kv);
        return NULL;
    }

    off_t file_size = lseek(fd, 0, SEEK_END);
    if (file_size < 0) {
        kv_close(kv);
        return NULL;
    }

    if (file_size == 0) {
        kv->header.magic = KV_FILE_MAGIC;
        kv->header.version = KV_FORMAT_VER;
        kv->header.created_at = (uint64_t)time(NULL);
        kv->header.record_count = 0;
        kv->header.active_count = 0;
        memset(kv->header.reserved, 0, sizeof(kv->header.reserved));

        if (write_all(fd, &kv->header, sizeof(kv->header)) != (ssize_t)sizeof(kv->header)) {
            kv_close(kv);
            return NULL;
        }
        fsync(fd);
        return kv;
    }

    /* Existing file: read and validate file header */
    lseek(fd, 0, SEEK_SET);
    if (read_all(fd, &kv->header, sizeof(kv->header)) != (ssize_t)sizeof(kv->header)) {
        kv_close(kv);
        return NULL;
    }

    if (kv->header.magic != KV_FILE_MAGIC || kv->header.version != KV_FORMAT_VER) {
        kv_close(kv);
        return NULL;
    }

    /* Replay records to build in-memory index and verify integrity */
    off_t curr_offset = (off_t)sizeof(kv_file_header_t);

    while (1) {
        if (lseek(fd, curr_offset, SEEK_SET) < 0) {
            kv_close(kv);
            return NULL;
        }

        kv_record_header_t rh;
        ssize_t n = read_all(fd, &rh, sizeof(rh));
        if (n < 0) {
            /* Fatal I/O error reading header: abort cleanly without truncating file */
            kv_close(kv);
            return NULL;
        }
        if (n == 0) {
            /* Clean EOF reached at record boundary */
            break;
        }
        if (n < (ssize_t)sizeof(rh)) {
            /* Truncated record header at EOF (crash recovery): roll back partial write */
            if (ftruncate(fd, curr_offset) == 0) {
                fsync(fd);
            }
            break;
        }

        if (rh.magic != KV_RECORD_MAGIC) {
            /* Incomplete or corrupted record magic at EOF: roll back partial write */
            if (ftruncate(fd, curr_offset) == 0) {
                fsync(fd);
            }
            break;
        }

        uint32_t hcrc = crc32_calculate(&rh, 20);
        if (hcrc != rh.header_crc) {
            /* Header checksum mismatch at EOF: roll back partial write */
            if (ftruncate(fd, curr_offset) == 0) {
                fsync(fd);
            }
            break;
        }

        if (rh.key_len == 0 || (rh.flags != KV_FLAG_ACTIVE && rh.flags != KV_FLAG_DELETED)) {
            /* Corrupted record metadata at EOF: roll back partial write */
            if (ftruncate(fd, curr_offset) == 0) {
                fsync(fd);
            }
            break;
        }

        size_t payload_len = (size_t)rh.key_len + (size_t)rh.val_len;
        char* payload = (char*)malloc(payload_len + 1);
        if (payload == NULL) {
            kv_close(kv);
            return NULL;
        }

        ssize_t pn = read_all(fd, payload, payload_len);
        if (pn < 0) {
            /* Fatal I/O error reading payload: abort cleanly without truncating file */
            free(payload);
            kv_close(kv);
            return NULL;
        }
        if (pn < (ssize_t)payload_len) {
            /* Partial payload write at EOF: roll back partial write */
            free(payload);
            if (ftruncate(fd, curr_offset) == 0) {
                fsync(fd);
            }
            break;
        }

        /* Record header and payload fully present on disk */
        char* key_str = (char*)malloc(rh.key_len + 1);
        if (key_str == NULL) {
            free(payload);
            kv_close(kv);
            return NULL;
        }
        memcpy(key_str, payload, rh.key_len);
        key_str[rh.key_len] = '\0';

        if (rh.flags == KV_FLAG_ACTIVE) {
            if (hash_insert(&kv->index, key_str, curr_offset, rh.val_len) < 0) {
                free(key_str);
                free(payload);
                kv_close(kv);
                return NULL;
            }
        } else if (rh.flags == KV_FLAG_DELETED) {
            hash_delete(&kv->index, key_str);
        }
        free(key_str);
        free(payload);

        curr_offset += (off_t)(sizeof(rh) + payload_len);
    }

    kv->header.active_count = (uint32_t)kv->index.active_count;
    return kv;
}

int kv_put(kv_store_t* kv, const char* key, const void* val, size_t val_len) {
    if (kv == NULL || key == NULL) {
        return KV_ERR_INVALID_ARG;
    }
    size_t key_len = strlen(key);
    if (key_len == 0 || (uint64_t)key_len > (uint64_t)UINT32_MAX) {
        return KV_ERR_INVALID_ARG;
    }
    if ((uint64_t)val_len > (uint64_t)UINT32_MAX) {
        return KV_ERR_INVALID_ARG;
    }
    if ((uint64_t)key_len + (uint64_t)val_len > (uint64_t)UINT32_MAX) {
        return KV_ERR_INVALID_ARG;
    }
    if (val_len > 0 && val == NULL) {
        return KV_ERR_INVALID_ARG;
    }

    off_t offset = lseek(kv->fd, 0, SEEK_END);
    if (offset < 0) {
        return KV_ERR_IO;
    }

    kv_record_header_t rh;
    rh.magic = KV_RECORD_MAGIC;
    rh.key_len = (uint32_t)key_len;
    rh.val_len = (uint32_t)val_len;
    rh.flags = KV_FLAG_ACTIVE;

    uint32_t c = crc32_init();
    c = crc32_update(c, key, rh.key_len);
    if (val_len > 0) {
        c = crc32_update(c, val, val_len);
    }
    rh.crc32 = crc32_final(c);
    rh.header_crc = crc32_calculate(&rh, 20);

    if (write_all(kv->fd, &rh, sizeof(rh)) != (ssize_t)sizeof(rh)) {
        return KV_ERR_IO;
    }
    if (write_all(kv->fd, key, rh.key_len) != (ssize_t)rh.key_len) {
        return KV_ERR_IO;
    }
    if (val_len > 0) {
        if (write_all(kv->fd, val, val_len) != (ssize_t)val_len) {
            return KV_ERR_IO;
        }
    }

    /* Durability guarantee */
    if (fsync(kv->fd) < 0) {
        return KV_ERR_IO;
    }

    if (hash_insert(&kv->index, key, offset, rh.val_len) < 0) {
        return KV_ERR_IO;
    }

    kv->header.record_count++;
    kv->header.active_count = (uint32_t)kv->index.active_count;
    lseek(kv->fd, 0, SEEK_SET);
    write_all(kv->fd, &kv->header, sizeof(kv->header));
    fsync(kv->fd);

    return KV_SUCCESS;
}

int kv_get(kv_store_t* kv, const char* key, void* buf, size_t* val_len) {
    if (kv == NULL || key == NULL || val_len == NULL) {
        return KV_ERR_INVALID_ARG;
    }
    size_t key_len = strlen(key);
    if (key_len == 0 || (uint64_t)key_len > (uint64_t)UINT32_MAX) {
        return KV_ERR_INVALID_ARG;
    }

    hash_entry_t* entry = hash_find(&kv->index, key);
    if (entry == NULL) {
        return KV_ERR_NOT_FOUND;
    }

    if (buf == NULL) {
        *val_len = entry->val_len;
        return KV_SUCCESS;
    }

    if (*val_len < entry->val_len) {
        *val_len = entry->val_len;
        return KV_ERR_BUFFER_SMALL;
    }

    if (lseek(kv->fd, entry->offset, SEEK_SET) < 0) {
        return KV_ERR_IO;
    }

    kv_record_header_t rh;
    if (read_all(kv->fd, &rh, sizeof(rh)) != (ssize_t)sizeof(rh)) {
        return KV_ERR_IO;
    }

    if (rh.magic != KV_RECORD_MAGIC || crc32_calculate(&rh, 20) != rh.header_crc) {
        return KV_ERR_CORRUPT;
    }

    size_t payload_len = (size_t)rh.key_len + (size_t)rh.val_len;
    char* payload = (char*)malloc(payload_len);
    if (payload == NULL) {
        return KV_ERR_IO;
    }

    if (read_all(kv->fd, payload, payload_len) != (ssize_t)payload_len) {
        free(payload);
        return KV_ERR_IO;
    }

    if (crc32_calculate(payload, payload_len) != rh.crc32) {
        free(payload);
        return KV_ERR_CORRUPT;
    }

    if (rh.val_len > 0) {
        memcpy(buf, payload + rh.key_len, rh.val_len);
    }
    *val_len = rh.val_len;
    free(payload);
    return KV_SUCCESS;
}

int kv_delete(kv_store_t* kv, const char* key) {
    if (kv == NULL || key == NULL) {
        return KV_ERR_INVALID_ARG;
    }
    size_t key_len = strlen(key);
    if (key_len == 0 || (uint64_t)key_len > (uint64_t)UINT32_MAX) {
        return KV_ERR_INVALID_ARG;
    }

    hash_entry_t* entry = hash_find(&kv->index, key);
    if (entry == NULL) {
        return KV_ERR_NOT_FOUND;
    }

    off_t offset = lseek(kv->fd, 0, SEEK_END);
    if (offset < 0) {
        return KV_ERR_IO;
    }

    kv_record_header_t rh;
    rh.magic = KV_RECORD_MAGIC;
    rh.key_len = (uint32_t)key_len;
    rh.val_len = 0;
    rh.flags = KV_FLAG_DELETED;
    rh.crc32 = crc32_calculate(key, rh.key_len);
    rh.header_crc = crc32_calculate(&rh, 20);

    if (write_all(kv->fd, &rh, sizeof(rh)) != (ssize_t)sizeof(rh)) {
        return KV_ERR_IO;
    }
    if (write_all(kv->fd, key, rh.key_len) != (ssize_t)rh.key_len) {
        return KV_ERR_IO;
    }

    if (fsync(kv->fd) < 0) {
        return KV_ERR_IO;
    }

    hash_delete(&kv->index, key);
    kv->header.record_count++;
    kv->header.active_count = (uint32_t)kv->index.active_count;

    lseek(kv->fd, 0, SEEK_SET);
    write_all(kv->fd, &kv->header, sizeof(kv->header));
    fsync(kv->fd);

    return KV_SUCCESS;
}

int kv_compact(kv_store_t* kv) {
    if (kv == NULL) {
        return KV_ERR_INVALID_ARG;
    }

    char compact_path[1024];
    snprintf(compact_path, sizeof(compact_path), "%s.compact", kv->filepath);

    int compact_fd = open(compact_path, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (compact_fd < 0) {
        return KV_ERR_IO;
    }

    kv_file_header_t chdr;
    memset(&chdr, 0, sizeof(chdr));
    chdr.magic = KV_FILE_MAGIC;
    chdr.version = KV_FORMAT_VER;
    chdr.created_at = (uint64_t)time(NULL);
    chdr.record_count = (uint32_t)kv->index.active_count;
    chdr.active_count = (uint32_t)kv->index.active_count;

    if (write_all(compact_fd, &chdr, sizeof(chdr)) != (ssize_t)sizeof(chdr)) {
        close(compact_fd);
        unlink(compact_path);
        return KV_ERR_IO;
    }

    /* Staging buffer to hold new offsets; guarantees kv->index is unchanged on any error */
    off_t* new_offsets = NULL;
    if (kv->index.active_count > 0) {
        new_offsets = (off_t*)malloc(kv->index.active_count * sizeof(off_t));
        if (new_offsets == NULL) {
            close(compact_fd);
            unlink(compact_path);
            return KV_ERR_IO;
        }
    }

    size_t offset_idx = 0;

    /* Iterate through active keys in index, verify CRC integrity, and copy records */
    for (size_t b = 0; b < HASH_BUCKET_COUNT; b++) {
        hash_entry_t* entry = kv->index.buckets[b];
        while (entry != NULL) {
            /* Read existing record header */
            if (lseek(kv->fd, entry->offset, SEEK_SET) < 0) {
                free(new_offsets);
                close(compact_fd);
                unlink(compact_path);
                return KV_ERR_IO;
            }

            kv_record_header_t old_rh;
            if (read_all(kv->fd, &old_rh, sizeof(old_rh)) != (ssize_t)sizeof(old_rh)) {
                free(new_offsets);
                close(compact_fd);
                unlink(compact_path);
                return KV_ERR_IO;
            }

            /* Validate record header magic and CRC */
            if (old_rh.magic != KV_RECORD_MAGIC || crc32_calculate(&old_rh, 20) != old_rh.header_crc) {
                free(new_offsets);
                close(compact_fd);
                unlink(compact_path);
                return KV_ERR_CORRUPT;
            }

            size_t payload_len = (size_t)old_rh.key_len + (size_t)old_rh.val_len;
            char* payload = (char*)malloc(payload_len > 0 ? payload_len : 1);
            if (payload == NULL) {
                free(new_offsets);
                close(compact_fd);
                unlink(compact_path);
                return KV_ERR_IO;
            }

            if (read_all(kv->fd, payload, payload_len) != (ssize_t)payload_len) {
                free(payload);
                free(new_offsets);
                close(compact_fd);
                unlink(compact_path);
                return KV_ERR_IO;
            }

            /* Validate payload CRC32 before writing to compacted store */
            if (crc32_calculate(payload, payload_len) != old_rh.crc32) {
                free(payload);
                free(new_offsets);
                close(compact_fd);
                unlink(compact_path);
                return KV_ERR_CORRUPT;
            }

            off_t new_offset = lseek(compact_fd, 0, SEEK_END);
            if (new_offset < 0) {
                free(payload);
                free(new_offsets);
                close(compact_fd);
                unlink(compact_path);
                return KV_ERR_IO;
            }

            if (write_all(compact_fd, &old_rh, sizeof(old_rh)) != (ssize_t)sizeof(old_rh) ||
                write_all(compact_fd, payload, payload_len) != (ssize_t)payload_len) {
                free(payload);
                free(new_offsets);
                close(compact_fd);
                unlink(compact_path);
                return KV_ERR_IO;
            }

            free(payload);
            if (new_offsets != NULL && offset_idx < kv->index.active_count) {
                new_offsets[offset_idx++] = new_offset;
            }
            entry = entry->next;
        }
    }

    if (fsync(compact_fd) < 0) {
        free(new_offsets);
        close(compact_fd);
        unlink(compact_path);
        return KV_ERR_IO;
    }

    close(compact_fd);
    close(kv->fd);

    /* Atomic rename to replace old store file */
    if (rename(compact_path, kv->filepath) != 0) {
        free(new_offsets);
        kv->fd = open(kv->filepath, O_RDWR, 0644);
        return KV_ERR_IO;
    }

    /* Reopen the compacted store */
    kv->fd = open(kv->filepath, O_RDWR, 0644);
    if (kv->fd < 0) {
        free(new_offsets);
        return KV_ERR_IO;
    }
    kv->header = chdr;

    /* Atomically commit new offsets to in-memory index */
    if (new_offsets != NULL) {
        offset_idx = 0;
        for (size_t b = 0; b < HASH_BUCKET_COUNT; b++) {
            hash_entry_t* entry = kv->index.buckets[b];
            while (entry != NULL) {
                if (offset_idx < kv->index.active_count) {
                    entry->offset = new_offsets[offset_idx++];
                }
                entry = entry->next;
            }
        }
        free(new_offsets);
    }

    return KV_SUCCESS;
}

void kv_close(kv_store_t* kv) {
    if (kv == NULL) {
        return;
    }

    if (kv->fd >= 0) {
        lseek(kv->fd, 0, SEEK_SET);
        write_all(kv->fd, &kv->header, sizeof(kv->header));
        fsync(kv->fd);
        close(kv->fd);
        kv->fd = -1;
    }

    hash_free(&kv->index);
    if (kv->filepath != NULL) {
        free(kv->filepath);
        kv->filepath = NULL;
    }
    free(kv);
}
