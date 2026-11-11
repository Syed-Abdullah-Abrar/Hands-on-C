#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "kv_store.h"
#include "crc32.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

#define HARDEN_TEST_DB "/tmp/test_kv_hardening_adversarial.bin"

static int g_tests_run = 0;
static int g_tests_passed = 0;

/* Wrapper control state */
extern ssize_t __real_read(int fd, void *buf, size_t count);
extern ssize_t __real_write(int fd, const void *buf, size_t count);
extern int __real_ftruncate(int fd, off_t length);

static int g_inject_read_err = 0;
static int g_read_target_call = 0;
static int g_read_call_count = 0;

static int g_inject_write_err = 0;
static int g_write_target_call = 0;
static int g_write_call_count = 0;

static int g_ftruncate_call_count = 0;
static off_t g_last_ftruncate_len = -1;

ssize_t __wrap_read(int fd, void *buf, size_t count) {
    if (g_inject_read_err) {
        g_read_call_count++;
        if (g_read_target_call == 0 || g_read_call_count == g_read_target_call) {
            errno = EIO;
            return -1;
        }
    }
    return __real_read(fd, buf, count);
}

ssize_t __wrap_write(int fd, const void *buf, size_t count) {
    if (g_inject_write_err) {
        g_write_call_count++;
        if (g_write_target_call == 0 || g_write_call_count == g_write_target_call) {
            errno = ENOSPC;
            return -1;
        }
    }
    return __real_write(fd, buf, count);
}

int __wrap_ftruncate(int fd, off_t length) {
    g_ftruncate_call_count++;
    g_last_ftruncate_len = length;
    return __real_ftruncate(fd, length);
}

static void reset_interceptors(void) {
    g_inject_read_err = 0;
    g_read_target_call = 0;
    g_read_call_count = 0;

    g_inject_write_err = 0;
    g_write_target_call = 0;
    g_write_call_count = 0;

    g_ftruncate_call_count = 0;
    g_last_ftruncate_len = -1;
}

#define HARDEN_ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "\n[HARDEN FAIL] %s:%d: %s\n", __func__, __LINE__, msg); \
        reset_interceptors(); \
        return 0; \
    } \
} while(0)

#define RUN_HARDEN_TEST(fn) do { \
    g_tests_run++; \
    reset_interceptors(); \
    unlink(HARDEN_TEST_DB); \
    char compact_tmp[256]; \
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", HARDEN_TEST_DB); \
    unlink(compact_tmp); \
    printf("[CHALLENGE %02d] %-52s ... ", g_tests_run, #fn); \
    fflush(stdout); \
    if (fn()) { \
        g_tests_passed++; \
        printf("PASS\n"); \
    } else { \
        printf("FAILED\n"); \
    } \
    reset_interceptors(); \
    unlink(HARDEN_TEST_DB); \
    unlink(compact_tmp); \
} while(0)

/* Helper: populate database with N sample records */
static int setup_test_db(const char* path, int count) {
    kv_store_t* kv = kv_open(path);
    if (!kv) return 0;

    char k[32], v[64];
    for (int i = 0; i < count; i++) {
        snprintf(k, sizeof(k), "testkey_%03d", i);
        snprintf(v, sizeof(v), "testpayload_val_%03d_data", i);
        if (kv_put(kv, k, v, strlen(v)) != KV_SUCCESS) {
            kv_close(kv);
            return 0;
        }
    }
    kv_close(kv);
    return 1;
}

/* ========================================================================= */
/* 1. Safe Read Error Handling in kv_open: non-EOF read error does not truncate */
/* ========================================================================= */

/* Test 1.1: Read error on record header during replay in kv_open */
static int test_read_error_record_header_aborts_without_truncate(void) {
    HARDEN_ASSERT(setup_test_db(HARDEN_TEST_DB, 3), "setup db failed");

    struct stat st_before;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_before) == 0, "stat before failed");
    off_t orig_size = st_before.st_size;
    HARDEN_ASSERT(orig_size > 32, "size should be > 32");

    /*
     * During kv_open on existing DB:
     * Call 1: read_all file header (32 bytes) -> succeeds
     * Call 2: read_all record header (24 bytes) of record 1 -> inject read error (-1, EIO)
     */
    g_inject_read_err = 1;
    g_read_target_call = 2; /* 2nd read call fails */
    g_read_call_count = 0;
    g_ftruncate_call_count = 0;

    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv == NULL, "kv_open must return NULL on fatal read error");

    /* Verify ftruncate was NEVER called */
    HARDEN_ASSERT(g_ftruncate_call_count == 0, "ftruncate() was called on fatal read error! Data destruction bug!");

    /* Verify file size was NOT truncated or modified */
    struct stat st_after;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_after) == 0, "stat after failed");
    HARDEN_ASSERT(st_after.st_size == orig_size, "File was truncated despite read error!");

    /* Disarm error injection: verify database remains 100% valid and readable */
    reset_interceptors();
    kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "kv_open should succeed once read error cleared");

    char buf[64];
    size_t len = sizeof(buf);
    HARDEN_ASSERT(kv_get(kv, "testkey_000", buf, &len) == KV_SUCCESS, "get key 0");
    HARDEN_ASSERT(kv_get(kv, "testkey_001", buf, &len) == KV_SUCCESS, "get key 1");
    HARDEN_ASSERT(kv_get(kv, "testkey_002", buf, &len) == KV_SUCCESS, "get key 2");
    kv_close(kv);

    return 1;
}

/* Test 1.2: Read error on record payload during replay in kv_open */
static int test_read_error_record_payload_aborts_without_truncate(void) {
    HARDEN_ASSERT(setup_test_db(HARDEN_TEST_DB, 3), "setup db failed");

    struct stat st_before;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_before) == 0, "stat before failed");
    off_t orig_size = st_before.st_size;

    /*
     * During kv_open:
     * Call 1: file header
     * Call 2: record 1 header
     * Call 3: record 1 payload -> inject read error (-1, EIO)
     */
    g_inject_read_err = 1;
    g_read_target_call = 3; /* 3rd read call fails */
    g_read_call_count = 0;
    g_ftruncate_call_count = 0;

    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv == NULL, "kv_open must return NULL on fatal payload read error");
    HARDEN_ASSERT(g_ftruncate_call_count == 0, "ftruncate() was called on payload read error!");

    struct stat st_after;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_after) == 0, "stat after failed");
    HARDEN_ASSERT(st_after.st_size == orig_size, "File size altered after payload read error!");

    reset_interceptors();
    kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "kv_open should succeed after disarm");
    char buf[64];
    size_t len = sizeof(buf);
    HARDEN_ASSERT(kv_get(kv, "testkey_000", buf, &len) == KV_SUCCESS, "key 0 survived");
    HARDEN_ASSERT(kv_get(kv, "testkey_001", buf, &len) == KV_SUCCESS, "key 1 survived");
    HARDEN_ASSERT(kv_get(kv, "testkey_002", buf, &len) == KV_SUCCESS, "key 2 survived");
    kv_close(kv);

    return 1;
}

/* Test 1.3: Read error on 3rd record header during replay in kv_open */
static int test_read_error_later_record_aborts_without_truncate(void) {
    HARDEN_ASSERT(setup_test_db(HARDEN_TEST_DB, 4), "setup db failed");

    struct stat st_before;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_before) == 0, "stat before failed");
    off_t orig_size = st_before.st_size;

    /*
     * Call 1: file header
     * Call 2: rec 0 hdr
     * Call 3: rec 0 payload
     * Call 4: rec 1 hdr
     * Call 5: rec 1 payload
     * Call 6: rec 2 hdr -> inject read error (-1, EIO)
     */
    g_inject_read_err = 1;
    g_read_target_call = 6;
    g_read_call_count = 0;
    g_ftruncate_call_count = 0;

    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv == NULL, "kv_open must return NULL on later record read error");
    HARDEN_ASSERT(g_ftruncate_call_count == 0, "ftruncate() was called on later record read error!");

    struct stat st_after;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_after) == 0, "stat after failed");
    HARDEN_ASSERT(st_after.st_size == orig_size, "File truncated on partial replay read error!");

    reset_interceptors();
    kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "kv_open clean reopen");
    kv_close(kv);

    return 1;
}

/* Test 1.4: Read error on file header aborts without truncate */
static int test_read_error_file_header_aborts_without_truncate(void) {
    HARDEN_ASSERT(setup_test_db(HARDEN_TEST_DB, 2), "setup db failed");

    struct stat st_before;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_before) == 0, "stat before failed");
    off_t orig_size = st_before.st_size;

    /* Fail immediately on 1st read call (file header) */
    g_inject_read_err = 1;
    g_read_target_call = 1;
    g_read_call_count = 0;
    g_ftruncate_call_count = 0;

    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv == NULL, "kv_open must return NULL on file header read error");
    HARDEN_ASSERT(g_ftruncate_call_count == 0, "ftruncate() was called on file header read error!");

    struct stat st_after;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_after) == 0, "stat after failed");
    HARDEN_ASSERT(st_after.st_size == orig_size, "File truncated on file header read error!");

    reset_interceptors();
    return 1;
}

/* Test 1.5: Positive contrast: partial write crash at EOF DOES call ftruncate */
static int test_partial_write_eof_recovery_calls_ftruncate(void) {
    HARDEN_ASSERT(setup_test_db(HARDEN_TEST_DB, 2), "setup db failed");

    struct stat st_before;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_before) == 0, "stat before failed");
    off_t valid_size = st_before.st_size;

    /* Append 13 trailing bytes to simulate power failure mid-record */
    int fd = open(HARDEN_TEST_DB, O_WRONLY | O_APPEND);
    HARDEN_ASSERT(fd >= 0, "open append failed");
    uint8_t garbage[13] = {0x52, 0x45, 0x43, 0x44, 0x05, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x01};
    HARDEN_ASSERT(write(fd, garbage, sizeof(garbage)) == (ssize_t)sizeof(garbage), "append garbage failed");
    fsync(fd);
    close(fd);

    reset_interceptors();
    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "kv_open should recover from partial write at EOF");

    /* Verify ftruncate was called exactly once to rollback to valid_size */
    HARDEN_ASSERT(g_ftruncate_call_count == 1, "ftruncate() must be called to roll back partial write!");
    HARDEN_ASSERT(g_last_ftruncate_len == valid_size, "ftruncate() called with wrong offset!");

    struct stat st_after;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_after) == 0, "stat after failed");
    HARDEN_ASSERT(st_after.st_size == valid_size, "File size after recovery should match valid_size");

    /* Ensure original records remain accessible */
    char buf[64];
    size_t len = sizeof(buf);
    HARDEN_ASSERT(kv_get(kv, "testkey_000", buf, &len) == KV_SUCCESS, "key 0 survived partial EOF");
    HARDEN_ASSERT(kv_get(kv, "testkey_001", buf, &len) == KV_SUCCESS, "key 1 survived partial EOF");
    kv_close(kv);

    return 1;
}

/* ========================================================================= */
/* 2. Compaction Corruption Rejection: Bit-flips into active record payload   */
/* ========================================================================= */

/* Test 2.1: Bit-flip in active record payload causes kv_compact to return
 * KV_ERR_CORRUPT, preserves original file, and unlinks .compact file */
static int test_compaction_rejects_payload_corruption(void) {
    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "open failed");

    HARDEN_ASSERT(kv_put(kv, "alpha_key", "AlphaPayloadString12345", 23) == KV_SUCCESS, "put alpha");
    HARDEN_ASSERT(kv_put(kv, "bravo_key", "BravoPayloadString67890", 23) == KV_SUCCESS, "put bravo");
    HARDEN_ASSERT(kv_put(kv, "charlie_key", "CharliePayloadToCorrupt", 23) == KV_SUCCESS, "put charlie");
    HARDEN_ASSERT(kv_put(kv, "delta_key", "DeltaPayloadStringClean", 23) == KV_SUCCESS, "put delta");

    /* Tombstone delete of a key to test mixed active/deleted store */
    HARDEN_ASSERT(kv_delete(kv, "bravo_key") == KV_SUCCESS, "delete bravo");
    kv_close(kv);

    struct stat st_orig;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_orig) == 0, "stat orig failed");
    off_t orig_size = st_orig.st_size;

    /* Read the DB into memory to locate the charlie payload */
    int fd = open(HARDEN_TEST_DB, O_RDWR);
    HARDEN_ASSERT(fd >= 0, "open raw failed");
    uint8_t* raw = (uint8_t*)malloc(orig_size);
    HARDEN_ASSERT(raw != NULL, "malloc raw failed");
    HARDEN_ASSERT(read(fd, raw, orig_size) == orig_size, "read raw failed");

    const char* target = "CharliePayloadToCorrupt";
    size_t target_len = strlen(target);
    off_t match_offset = -1;
    for (off_t i = 0; i <= orig_size - (off_t)target_len; i++) {
        if (memcmp(raw + i, target, target_len) == 0) {
            match_offset = i;
            break;
        }
    }
    free(raw);
    HARDEN_ASSERT(match_offset > 0, "failed to find target payload in file");

    /* Flip bit 2 in the 5th byte of charlie's payload */
    off_t corrupt_byte_offset = match_offset + 5;
    lseek(fd, corrupt_byte_offset, SEEK_SET);
    uint8_t b = 0;
    HARDEN_ASSERT(read(fd, &b, 1) == 1, "read byte to corrupt");
    b ^= 0x04; /* Bit-flip */
    lseek(fd, corrupt_byte_offset, SEEK_SET);
    HARDEN_ASSERT(write(fd, &b, 1) == 1, "write corrupted byte");
    fsync(fd);
    close(fd);

    /* Open the store: header replay will succeed because record header is untouched */
    kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "kv_open should succeed on payload bit-flip");

    char compact_tmp[256];
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", HARDEN_TEST_DB);
    HARDEN_ASSERT(access(compact_tmp, F_OK) != 0, ".compact must not exist prior to compaction");

    /* Execute compaction: MUST detect corrupted payload CRC32 and reject with KV_ERR_CORRUPT */
    int rc = kv_compact(kv);
    HARDEN_ASSERT(rc == KV_ERR_CORRUPT, "kv_compact must return KV_ERR_CORRUPT on corrupt payload");

    /* Assert no stray .compact file remains */
    HARDEN_ASSERT(access(compact_tmp, F_OK) != 0, "stray .compact file was left on disk after corruption abort!");

    /* Assert original database file is preserved with identical size */
    struct stat st_after;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_after) == 0, "stat after compact failed");
    HARDEN_ASSERT(st_after.st_size == orig_size, "Original database file size was altered!");

    /* Assert uncorrupted active keys are readable directly */
    char valbuf[64];
    size_t vallen = sizeof(valbuf);
    HARDEN_ASSERT(kv_get(kv, "alpha_key", valbuf, &vallen) == KV_SUCCESS, "alpha_key must be readable");
    HARDEN_ASSERT(vallen == 23 && memcmp(valbuf, "AlphaPayloadString12345", 23) == 0, "alpha_key mismatch");

    vallen = sizeof(valbuf);
    HARDEN_ASSERT(kv_get(kv, "delta_key", valbuf, &vallen) == KV_SUCCESS, "delta_key must be readable");
    HARDEN_ASSERT(vallen == 23 && memcmp(valbuf, "DeltaPayloadStringClean", 23) == 0, "delta_key mismatch");

    /* Corrupted key returns KV_ERR_CORRUPT */
    vallen = sizeof(valbuf);
    HARDEN_ASSERT(kv_get(kv, "charlie_key", valbuf, &vallen) == KV_ERR_CORRUPT, "charlie_key should return CORRUPT");

    /* Deleted key remains NOT_FOUND */
    vallen = sizeof(valbuf);
    HARDEN_ASSERT(kv_get(kv, "bravo_key", valbuf, &vallen) == KV_ERR_NOT_FOUND, "bravo_key should be NOT_FOUND");

    kv_close(kv);
    return 1;
}

/* Test 2.2: Bit-flip in record header magic during compaction */
static int test_compaction_rejects_header_corruption(void) {
    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "open failed");
    HARDEN_ASSERT(kv_put(kv, "hdr_key1", "val1", 4) == KV_SUCCESS, "put 1");
    HARDEN_ASSERT(kv_put(kv, "hdr_key2", "val2", 4) == KV_SUCCESS, "put 2");
    kv_close(kv);

    struct stat st_orig;
    HARDEN_ASSERT(stat(HARDEN_TEST_DB, &st_orig) == 0, "stat orig failed");

    /* Corrupt header magic of second record on disk:
     * File header: 32 bytes
     * Rec 1: 24 (hdr) + 8 (key) + 4 (val) = 36 bytes.
     * Rec 2 starts at offset 32 + 36 = 68.
     */
    int fd = open(HARDEN_TEST_DB, O_RDWR);
    HARDEN_ASSERT(fd >= 0, "open raw failed");
    off_t rec2_offset = 32 + 24 + 8 + 4;
    lseek(fd, rec2_offset, SEEK_SET);
    uint32_t magic = 0;
    HARDEN_ASSERT(read(fd, &magic, sizeof(magic)) == sizeof(magic), "read magic");
    HARDEN_ASSERT(magic == KV_RECORD_MAGIC, "magic mismatch at rec 2");

    magic ^= 0xFFFFFFFF; /* Invalidate magic */
    lseek(fd, rec2_offset, SEEK_SET);
    HARDEN_ASSERT(write(fd, &magic, sizeof(magic)) == sizeof(magic), "write bad magic");
    fsync(fd);
    close(fd);

    /* Open store: note that rec 2 is at the end, so kv_open will treat invalid magic
     * as partial write at EOF and truncate it.
     * But to test compaction encountering bad magic in the middle of active records:
     * Add a valid 3rd record BEFORE corrupting rec 2!
     */
    unlink(HARDEN_TEST_DB);

    kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "open fresh");
    HARDEN_ASSERT(kv_put(kv, "m_key1", "val1", 4) == KV_SUCCESS, "put m1");
    HARDEN_ASSERT(kv_put(kv, "m_key2", "val2", 4) == KV_SUCCESS, "put m2");
    HARDEN_ASSERT(kv_put(kv, "m_key3", "val3", 4) == KV_SUCCESS, "put m3");
    kv_close(kv);

    /* Rec 1: 32 + 24 + 6 + 4 = 66
     * Rec 2 starts at offset 66.
     * Header CRC is at offset 66 + 20 = 86.
     * Let's corrupt header_crc of rec 2 at offset 86.
     * Rec 3 is after rec 2, so EOF recovery will see rec 2 bad CRC and truncate rec 2 and 3 if reopened.
     * BUT if we open raw fd and corrupt rec 2 header_crc while kv is already open?
     * No, compaction opens kv->fd and lseeks!
     */
    fd = open(HARDEN_TEST_DB, O_RDWR);
    HARDEN_ASSERT(fd >= 0, "open raw failed");
    off_t crc_offset = 32 + 24 + 6 + 4 + 20; /* 86 */
    lseek(fd, crc_offset, SEEK_SET);
    uint32_t hcrc = 0;
    HARDEN_ASSERT(read(fd, &hcrc, sizeof(hcrc)) == sizeof(hcrc), "read hcrc");
    hcrc ^= 0x12345678;
    lseek(fd, crc_offset, SEEK_SET);
    HARDEN_ASSERT(write(fd, &hcrc, sizeof(hcrc)) == sizeof(hcrc), "write bad hcrc");
    fsync(fd);
    close(fd);

    /* If we open store, kv_open will see bad hcrc and truncate at offset 66.
     * To test kv_compact specifically detecting bad header magic/CRC:
     * We can open the store before corrupting on disk, OR corrupt a record that is
     * already indexed!
     */
    unlink(HARDEN_TEST_DB);
    kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "open fresh");
    HARDEN_ASSERT(kv_put(kv, "c_key1", "val1", 4) == KV_SUCCESS, "put c1");
    HARDEN_ASSERT(kv_put(kv, "c_key2", "val2", 4) == KV_SUCCESS, "put c2");

    /* Now while kv is OPEN, corrupt c_key2 header magic on disk */
    fd = open(HARDEN_TEST_DB, O_RDWR);
    HARDEN_ASSERT(fd >= 0, "open raw");
    off_t c_rec2_offset = 32 + 24 + 6 + 4;
    lseek(fd, c_rec2_offset, SEEK_SET);
    uint32_t bad_mag = 0xDEADBEEF;
    HARDEN_ASSERT(write(fd, &bad_mag, sizeof(bad_mag)) == sizeof(bad_mag), "write bad mag");
    fsync(fd);
    close(fd);

    char compact_tmp[256];
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", HARDEN_TEST_DB);

    /* Run kv_compact: it reads c_key2 header from kv->fd and detects bad magic! */
    int rc = kv_compact(kv);
    HARDEN_ASSERT(rc == KV_ERR_CORRUPT, "kv_compact must return KV_ERR_CORRUPT on bad magic");
    HARDEN_ASSERT(access(compact_tmp, F_OK) != 0, ".compact must be unlinked");

    /* Verify two-phase index offset commit: c_key1 is STILL valid and readable */
    char buf[32];
    size_t len = sizeof(buf);
    HARDEN_ASSERT(kv_get(kv, "c_key1", buf, &len) == KV_SUCCESS, "c_key1 must remain accessible");
    HARDEN_ASSERT(memcmp(buf, "val1", 4) == 0, "c_key1 mismatch");

    kv_close(kv);
    return 1;
}

/* ========================================================================= */
/* 3. Two-Phase Index Offset Commit in kv_compact                             */
/* ========================================================================= */

/* Test 3.1: Staged index commit preserves in-memory index when compaction
 * fails on later records due to corruption */
static int test_two_phase_commit_index_preserved_on_corruption(void) {
    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "open failed");

    /* Insert 6 records */
    for (int i = 0; i < 6; i++) {
        char k[32], v[32];
        snprintf(k, sizeof(k), "stage_key_%d", i);
        snprintf(v, sizeof(v), "stage_val_%d", i);
        HARDEN_ASSERT(kv_put(kv, k, v, strlen(v)) == KV_SUCCESS, "put stage key");
    }

    /* Locate and corrupt stage_key_4 payload on disk */
    int fd = open(HARDEN_TEST_DB, O_RDWR);
    HARDEN_ASSERT(fd >= 0, "open raw");
    struct stat st;
    HARDEN_ASSERT(fstat(fd, &st) == 0, "fstat raw");
    uint8_t* raw = (uint8_t*)malloc(st.st_size);
    HARDEN_ASSERT(raw != NULL, "malloc");
    HARDEN_ASSERT(read(fd, raw, st.st_size) == st.st_size, "read raw");

    const char* target = "stage_val_4";
    size_t tlen = strlen(target);
    off_t match_off = -1;
    for (off_t i = 0; i <= st.st_size - (off_t)tlen; i++) {
        if (memcmp(raw + i, target, tlen) == 0) {
            match_off = i;
            break;
        }
    }
    free(raw);
    HARDEN_ASSERT(match_off > 0, "find target");

    /* Bit-flip byte */
    lseek(fd, match_off, SEEK_SET);
    uint8_t byte = 0;
    HARDEN_ASSERT(read(fd, &byte, 1) == 1, "read byte");
    byte ^= 0x40;
    lseek(fd, match_off, SEEK_SET);
    HARDEN_ASSERT(write(fd, &byte, 1) == 1, "write bitflip");
    fsync(fd);
    close(fd);

    /* Now run compaction on the existing kv store */
    int rc = kv_compact(kv);
    HARDEN_ASSERT(rc == KV_ERR_CORRUPT, "compact must fail with KV_ERR_CORRUPT");

    /* CRITICAL TWO-PHASE COMMIT ASSERTION:
     * If kv_compact modified the in-memory index in-place during the loop before failure,
     * keys processed BEFORE stage_key_4 (e.g. stage_key_0, 1, 2, 3) would have had their
     * offsets updated to point into the deleted compact file!
     * With two-phase commit, ALL uncorrupted keys MUST STILL BE READABLE from kv!
     */
    char buf[64];
    size_t len = sizeof(buf);
    for (int i = 0; i < 6; i++) {
        if (i == 4) continue; /* corrupted */
        char k[32], expected_v[32];
        snprintf(k, sizeof(k), "stage_key_%d", i);
        snprintf(expected_v, sizeof(expected_v), "stage_val_%d", i);
        len = sizeof(buf);
        HARDEN_ASSERT(kv_get(kv, k, buf, &len) == KV_SUCCESS, "key should remain accessible after failed compact");
        HARDEN_ASSERT(len == strlen(expected_v), "len mismatch");
        HARDEN_ASSERT(memcmp(buf, expected_v, len) == 0, "payload mismatch");
    }

    /* Test that new writes and reads succeed on the same store after failed compaction */
    HARDEN_ASSERT(kv_put(kv, "stage_new_key", "NewPayloadAfterFail", 19) == KV_SUCCESS, "put after fail");
    len = sizeof(buf);
    HARDEN_ASSERT(kv_get(kv, "stage_new_key", buf, &len) == KV_SUCCESS, "get new key");
    HARDEN_ASSERT(len == 19 && memcmp(buf, "NewPayloadAfterFail", 19) == 0, "new key mismatch");

    kv_close(kv);
    return 1;
}

/* Test 3.2: Staged index commit preserves in-memory index when compaction
 * write encounters an I/O error */
static int test_two_phase_commit_index_preserved_on_write_io_error(void) {
    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "open failed");

    for (int i = 0; i < 5; i++) {
        char k[32], v[32];
        snprintf(k, sizeof(k), "iokey_%d", i);
        snprintf(v, sizeof(v), "ioval_%d", i);
        HARDEN_ASSERT(kv_put(kv, k, v, strlen(v)) == KV_SUCCESS, "put iokey");
    }

    /* Compaction write sequence:
     * Call 1: write file header to compact_fd
     * Call 2: write rec 0 header to compact_fd
     * Call 3: write rec 0 payload
     * Call 4: write rec 1 header -> FAIL WITH ENOSPC
     */
    g_inject_write_err = 1;
    g_write_target_call = 4;
    g_write_call_count = 0;

    int rc = kv_compact(kv);
    HARDEN_ASSERT(rc == KV_ERR_IO, "compact must fail with KV_ERR_IO on write failure");

    reset_interceptors();

    char compact_tmp[256];
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", HARDEN_TEST_DB);
    HARDEN_ASSERT(access(compact_tmp, F_OK) != 0, ".compact must be unlinked on I/O error");

    /* In-memory index must remain 100% valid for all 5 keys */
    char buf[32];
    size_t len = sizeof(buf);
    for (int i = 0; i < 5; i++) {
        char k[32], expected_v[32];
        snprintf(k, sizeof(k), "iokey_%d", i);
        snprintf(expected_v, sizeof(expected_v), "ioval_%d", i);
        len = sizeof(buf);
        HARDEN_ASSERT(kv_get(kv, k, buf, &len) == KV_SUCCESS, "all keys must remain accessible after write failure");
        HARDEN_ASSERT(len == strlen(expected_v), "len mismatch");
        HARDEN_ASSERT(memcmp(buf, expected_v, len) == 0, "payload mismatch");
    }

    kv_close(kv);
    return 1;
}

/* ========================================================================= */
/* 4. Argument Bounds Validation: val_len > UINT32_MAX, empty keys, NULLs    */
/* ========================================================================= */

static int test_argument_bounds_and_empty_keys(void) {
    /* kv_open bounds */
    HARDEN_ASSERT(kv_open(NULL) == NULL, "kv_open(NULL) must return NULL");

    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "open failed");

    /* Empty key bounds */
    HARDEN_ASSERT(kv_put(kv, "", "val", 3) == KV_ERR_INVALID_ARG, "kv_put with empty key must return INVALID_ARG");
    char getbuf[32];
    size_t getlen = sizeof(getbuf);
    HARDEN_ASSERT(kv_get(kv, "", getbuf, &getlen) == KV_ERR_INVALID_ARG, "kv_get with empty key must return INVALID_ARG");
    HARDEN_ASSERT(kv_delete(kv, "") == KV_ERR_INVALID_ARG, "kv_delete with empty key must return INVALID_ARG");

    /* NULL key bounds */
    HARDEN_ASSERT(kv_put(kv, NULL, "val", 3) == KV_ERR_INVALID_ARG, "kv_put NULL key");
    HARDEN_ASSERT(kv_get(kv, NULL, getbuf, &getlen) == KV_ERR_INVALID_ARG, "kv_get NULL key");
    HARDEN_ASSERT(kv_delete(kv, NULL) == KV_ERR_INVALID_ARG, "kv_delete NULL key");

    /* NULL kv_store bounds */
    HARDEN_ASSERT(kv_put(NULL, "k", "v", 1) == KV_ERR_INVALID_ARG, "kv_put NULL kv");
    HARDEN_ASSERT(kv_get(NULL, "k", getbuf, &getlen) == KV_ERR_INVALID_ARG, "kv_get NULL kv");
    HARDEN_ASSERT(kv_delete(NULL, "k") == KV_ERR_INVALID_ARG, "kv_delete NULL kv");
    HARDEN_ASSERT(kv_compact(NULL) == KV_ERR_INVALID_ARG, "kv_compact NULL kv");

    /* NULL val_len pointer in kv_get */
    HARDEN_ASSERT(kv_get(kv, "k", getbuf, NULL) == KV_ERR_INVALID_ARG, "kv_get NULL val_len pointer");

    /* NULL value with val_len > 0 */
    HARDEN_ASSERT(kv_put(kv, "k", NULL, 1) == KV_ERR_INVALID_ARG, "kv_put NULL val with len 1");
    HARDEN_ASSERT(kv_put(kv, "k", NULL, 1024) == KV_ERR_INVALID_ARG, "kv_put NULL val with len 1024");

    /* Out-of-bounds val_len > UINT32_MAX */
    if (sizeof(size_t) > 4) {
        size_t oob_len1 = (size_t)UINT32_MAX + 1ULL;
        HARDEN_ASSERT(kv_put(kv, "k", "dummy", oob_len1) == KV_ERR_INVALID_ARG, "val_len UINT32_MAX + 1");

        size_t oob_len2 = (size_t)UINT32_MAX + 65536ULL;
        HARDEN_ASSERT(kv_put(kv, "k", "dummy", oob_len2) == KV_ERR_INVALID_ARG, "val_len UINT32_MAX + 65536");

        size_t oob_len3 = (size_t)0xFFFFFFFFFFFFFFFFULL; /* SIZE_MAX */
        HARDEN_ASSERT(kv_put(kv, "k", "dummy", oob_len3) == KV_ERR_INVALID_ARG, "val_len SIZE_MAX");

        /* key_len + val_len > UINT32_MAX */
        size_t boundary_len = (size_t)UINT32_MAX - 2ULL;
        HARDEN_ASSERT(kv_put(kv, "long_key", "dummy", boundary_len) == KV_ERR_INVALID_ARG, "key_len + val_len overflow");
    }

    /* Valid zero-length value */
    HARDEN_ASSERT(kv_put(kv, "zero_val_key", NULL, 0) == KV_SUCCESS, "put zero len val");
    size_t qlen = 99;
    HARDEN_ASSERT(kv_get(kv, "zero_val_key", NULL, &qlen) == KV_SUCCESS, "query zero len");
    HARDEN_ASSERT(qlen == 0, "query returned 0");

    /* NULL kv_close safety */
    kv_close(NULL); /* Must not segfault */

    kv_close(kv);
    return 1;
}

/* ========================================================================= */
/* 5. Interleaved High-Volume Stress under ASan/UBSan                        */
/* ========================================================================= */

static int test_high_volume_stress_under_sanitizers(void) {
    kv_store_t* kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "open failed");

    const int N = 300;
    char k[32], v[64];

    /* Phase 1: 300 inserts */
    for (int i = 0; i < N; i++) {
        snprintf(k, sizeof(k), "stress_%04d", i);
        snprintf(v, sizeof(v), "Payload_%04d_abcdefghijkl", i);
        HARDEN_ASSERT(kv_put(kv, k, v, strlen(v)) == KV_SUCCESS, "put stress");
    }

    /* Phase 2: Overwrite half */
    for (int i = 0; i < N / 2; i++) {
        snprintf(k, sizeof(k), "stress_%04d", i);
        snprintf(v, sizeof(v), "Overwritten_%04d_zyxwvuts", i);
        HARDEN_ASSERT(kv_put(kv, k, v, strlen(v)) == KV_SUCCESS, "overwrite stress");
    }

    /* Phase 3: Delete 100 */
    for (int i = N / 4; i < N / 4 + 100; i++) {
        snprintf(k, sizeof(k), "stress_%04d", i);
        HARDEN_ASSERT(kv_delete(kv, k) == KV_SUCCESS, "delete stress");
    }

    /* Phase 4: Compaction */
    HARDEN_ASSERT(kv_compact(kv) == KV_SUCCESS, "compaction failed");

    /* Phase 5: Re-verify all key states */
    char buf[64];
    size_t len = sizeof(buf);
    for (int i = 0; i < N; i++) {
        snprintf(k, sizeof(k), "stress_%04d", i);
        len = sizeof(buf);
        int rc = kv_get(kv, k, buf, &len);
        if (i >= N / 4 && i < N / 4 + 100) {
            HARDEN_ASSERT(rc == KV_ERR_NOT_FOUND, "deleted key should be not found");
        } else if (i < N / 4) {
            HARDEN_ASSERT(rc == KV_SUCCESS, "overwritten key missing");
            snprintf(v, sizeof(v), "Overwritten_%04d_zyxwvuts", i);
            HARDEN_ASSERT(len == strlen(v) && memcmp(buf, v, len) == 0, "overwritten mismatch");
        } else {
            HARDEN_ASSERT(rc == KV_SUCCESS, "original key missing");
            snprintf(v, sizeof(v), "Payload_%04d_abcdefghijkl", i);
            HARDEN_ASSERT(len == strlen(v) && memcmp(buf, v, len) == 0, "original mismatch");
        }
    }

    kv_close(kv);

    /* Persistence check after close and reopen */
    kv = kv_open(HARDEN_TEST_DB);
    HARDEN_ASSERT(kv != NULL, "reopen stress");
    for (int i = 0; i < N; i++) {
        snprintf(k, sizeof(k), "stress_%04d", i);
        len = sizeof(buf);
        int rc = kv_get(kv, k, buf, &len);
        if (i >= N / 4 && i < N / 4 + 100) {
            HARDEN_ASSERT(rc == KV_ERR_NOT_FOUND, "reopened deleted key should be not found");
        } else if (i < N / 4) {
            HARDEN_ASSERT(rc == KV_SUCCESS, "reopened overwritten key missing");
            snprintf(v, sizeof(v), "Overwritten_%04d_zyxwvuts", i);
            HARDEN_ASSERT(len == strlen(v) && memcmp(buf, v, len) == 0, "reopened overwritten mismatch");
        } else {
            HARDEN_ASSERT(rc == KV_SUCCESS, "reopened original key missing");
            snprintf(v, sizeof(v), "Payload_%04d_abcdefghijkl", i);
            HARDEN_ASSERT(len == strlen(v) && memcmp(buf, v, len) == 0, "reopened original mismatch");
        }
    }
    kv_close(kv);

    return 1;
}

int main(void) {
    printf("=================================================================\n");
    printf("   Capstone 3: kv_store Hardening Adversarial Challenge Suite    \n");
    printf("=================================================================\n");

    /* Group 1: Safe read error handling in kv_open */
    RUN_HARDEN_TEST(test_read_error_record_header_aborts_without_truncate);
    RUN_HARDEN_TEST(test_read_error_record_payload_aborts_without_truncate);
    RUN_HARDEN_TEST(test_read_error_later_record_aborts_without_truncate);
    RUN_HARDEN_TEST(test_read_error_file_header_aborts_without_truncate);
    RUN_HARDEN_TEST(test_partial_write_eof_recovery_calls_ftruncate);

    /* Group 2: Compaction corruption rejection */
    RUN_HARDEN_TEST(test_compaction_rejects_payload_corruption);
    RUN_HARDEN_TEST(test_compaction_rejects_header_corruption);

    /* Group 3: Two-phase index offset commit in kv_compact */
    RUN_HARDEN_TEST(test_two_phase_commit_index_preserved_on_corruption);
    RUN_HARDEN_TEST(test_two_phase_commit_index_preserved_on_write_io_error);

    /* Group 4: Argument bounds checking */
    RUN_HARDEN_TEST(test_argument_bounds_and_empty_keys);

    /* Group 5: High-volume stress under sanitizers */
    RUN_HARDEN_TEST(test_high_volume_stress_under_sanitizers);

    printf("=================================================================\n");
    printf("Hardening Challenge Results: %d / %d challenges passed.\n", g_tests_passed, g_tests_run);
    printf("=================================================================\n");

    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
