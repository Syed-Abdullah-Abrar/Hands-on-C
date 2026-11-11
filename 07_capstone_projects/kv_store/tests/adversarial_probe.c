#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "kv_store.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdint.h>

#define ADV_TEST_DB "/tmp/test_kv_adversarial.bin"

static int g_adv_run = 0;
static int g_adv_passed = 0;

#define ADV_ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "\n[ADVERSARIAL FAIL] %s (line %d): %s\n", __func__, __LINE__, msg); \
        return 0; \
    } \
} while(0)

#define RUN_ADV_TEST(fn) do { \
    g_adv_run++; \
    unlink(ADV_TEST_DB); \
    char compact_tmp[256]; \
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", ADV_TEST_DB); \
    unlink(compact_tmp); \
    printf("[ADV-TEST %02d] %-45s ... ", g_adv_run, #fn); \
    fflush(stdout); \
    if (fn()) { \
        g_adv_passed++; \
        printf("PASS\n"); \
    } else { \
        printf("FAILED\n"); \
    } \
    unlink(ADV_TEST_DB); \
    unlink(compact_tmp); \
} while(0)

/* 1. Large binary values (64 KiB and 128 KiB) */
static int test_large_binary_payloads(void) {
    kv_store_t* kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "Failed to open kv_store");

    const size_t sz_64k = 65536;
    uint8_t* buf_64k = (uint8_t*)malloc(sz_64k);
    ADV_ASSERT(buf_64k != NULL, "malloc 64k failed");
    for (size_t i = 0; i < sz_64k; i++) {
        buf_64k[i] = (uint8_t)((i * 37 + 13) & 0xFF);
    }

    /* Put 64 KiB record */
    ADV_ASSERT(kv_put(kv, "large_64k_key", buf_64k, sz_64k) == KV_SUCCESS, "put 64k failed");

    /* Size query with NULL buffer */
    size_t qlen = 0;
    ADV_ASSERT(kv_get(kv, "large_64k_key", NULL, &qlen) == KV_SUCCESS, "size query failed");
    ADV_ASSERT(qlen == sz_64k, "size query returned incorrect length");

    /* Undersized buffer check */
    uint8_t small_buf[100];
    size_t small_len = sizeof(small_buf);
    ADV_ASSERT(kv_get(kv, "large_64k_key", small_buf, &small_len) == KV_ERR_BUFFER_SMALL, "expected KV_ERR_BUFFER_SMALL");
    ADV_ASSERT(small_len == sz_64k, "undersized buffer query should report 65536");

    /* Full read and verify exact byte match */
    uint8_t* out_64k = (uint8_t*)malloc(sz_64k);
    ADV_ASSERT(out_64k != NULL, "malloc out_64k failed");
    size_t out_len = sz_64k;
    ADV_ASSERT(kv_get(kv, "large_64k_key", out_64k, &out_len) == KV_SUCCESS, "get 64k failed");
    ADV_ASSERT(out_len == sz_64k, "out length mismatch");
    ADV_ASSERT(memcmp(buf_64k, out_64k, sz_64k) == 0, "64k payload mismatch");

    /* Put 128 KiB record */
    const size_t sz_128k = 131072;
    uint8_t* buf_128k = (uint8_t*)malloc(sz_128k);
    ADV_ASSERT(buf_128k != NULL, "malloc 128k failed");
    for (size_t i = 0; i < sz_128k; i++) {
        buf_128k[i] = (uint8_t)((i * 59 + 101) & 0xFF);
    }
    ADV_ASSERT(kv_put(kv, "large_128k_key", buf_128k, sz_128k) == KV_SUCCESS, "put 128k failed");

    uint8_t* out_128k = (uint8_t*)malloc(sz_128k);
    ADV_ASSERT(out_128k != NULL, "malloc out_128k failed");
    size_t out_128k_len = sz_128k;
    ADV_ASSERT(kv_get(kv, "large_128k_key", out_128k, &out_128k_len) == KV_SUCCESS, "get 128k failed");
    ADV_ASSERT(out_128k_len == sz_128k, "out 128k length mismatch");
    ADV_ASSERT(memcmp(buf_128k, out_128k, sz_128k) == 0, "128k payload mismatch");

    kv_close(kv);

    /* Verify persistence across reopen */
    kv_store_t* kv_reopen = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv_reopen != NULL, "reopen failed");
    memset(out_64k, 0, sz_64k);
    out_len = sz_64k;
    ADV_ASSERT(kv_get(kv_reopen, "large_64k_key", out_64k, &out_len) == KV_SUCCESS, "get 64k after reopen failed");
    ADV_ASSERT(memcmp(buf_64k, out_64k, sz_64k) == 0, "64k payload mismatch after reopen");

    memset(out_128k, 0, sz_128k);
    out_128k_len = sz_128k;
    ADV_ASSERT(kv_get(kv_reopen, "large_128k_key", out_128k, &out_128k_len) == KV_SUCCESS, "get 128k after reopen failed");
    ADV_ASSERT(memcmp(buf_128k, out_128k, sz_128k) == 0, "128k payload mismatch after reopen");

    kv_close(kv_reopen);

    free(buf_64k);
    free(out_64k);
    free(buf_128k);
    free(out_128k);
    return 1;
}

/* 2. Binary payloads with null bytes (\0) and edge patterns */
static int test_binary_null_bytes(void) {
    kv_store_t* kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "kv_open failed");

    /* Pattern 1: Leading null byte */
    uint8_t p1[] = {0x00, 0x41, 0x42, 0x00, 0x43, 0x00};
    ADV_ASSERT(kv_put(kv, "lead_null", p1, sizeof(p1)) == KV_SUCCESS, "put p1 failed");

    /* Pattern 2: All zeros (1024 bytes) */
    uint8_t p2[1024];
    memset(p2, 0, sizeof(p2));
    ADV_ASSERT(kv_put(kv, "all_zeros", p2, sizeof(p2)) == KV_SUCCESS, "put p2 failed");

    /* Pattern 3: Alternating 0x00 and 0xFF */
    uint8_t p3[512];
    for (size_t i = 0; i < sizeof(p3); i++) {
        p3[i] = (i % 2 == 0) ? 0x00 : 0xFF;
    }
    ADV_ASSERT(kv_put(kv, "alt_null_ff", p3, sizeof(p3)) == KV_SUCCESS, "put p3 failed");

    kv_close(kv);

    /* Reopen and verify bit-for-bit */
    kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "reopen failed");

    uint8_t out1[sizeof(p1)];
    size_t l1 = sizeof(out1);
    ADV_ASSERT(kv_get(kv, "lead_null", out1, &l1) == KV_SUCCESS, "get p1 failed");
    ADV_ASSERT(l1 == sizeof(p1), "l1 mismatch");
    ADV_ASSERT(memcmp(p1, out1, sizeof(p1)) == 0, "p1 content mismatch");

    uint8_t out2[sizeof(p2)];
    size_t l2 = sizeof(out2);
    ADV_ASSERT(kv_get(kv, "all_zeros", out2, &l2) == KV_SUCCESS, "get p2 failed");
    ADV_ASSERT(l2 == sizeof(p2), "l2 mismatch");
    ADV_ASSERT(memcmp(p2, out2, sizeof(p2)) == 0, "p2 content mismatch");

    uint8_t out3[sizeof(p3)];
    size_t l3 = sizeof(out3);
    ADV_ASSERT(kv_get(kv, "alt_null_ff", out3, &l3) == KV_SUCCESS, "get p3 failed");
    ADV_ASSERT(l3 == sizeof(p3), "l3 mismatch");
    ADV_ASSERT(memcmp(p3, out3, sizeof(p3)) == 0, "p3 content mismatch");

    kv_close(kv);
    return 1;
}

/* 3. Rapid repeated overwrites on the same key */
static int test_rapid_repeated_overwrites(void) {
    kv_store_t* kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "kv_open failed");

    const int iterations = 1000;
    char val_buf[64];
    for (int i = 0; i < iterations; i++) {
        snprintf(val_buf, sizeof(val_buf), "iteration_val_%05d", i);
        ADV_ASSERT(kv_put(kv, "rapid_key", val_buf, strlen(val_buf)) == KV_SUCCESS, "put rapid failed");

        if (i % 250 == 0) {
            char check_buf[64];
            size_t clen = sizeof(check_buf);
            ADV_ASSERT(kv_get(kv, "rapid_key", check_buf, &clen) == KV_SUCCESS, "interim get failed");
            ADV_ASSERT(clen == strlen(val_buf), "interim len mismatch");
            ADV_ASSERT(memcmp(check_buf, val_buf, clen) == 0, "interim data mismatch");
        }
    }

    struct stat st_before;
    ADV_ASSERT(stat(ADV_TEST_DB, &st_before) == 0, "stat before failed");
    /* 1000 records * ~(24 header + 9 key + 19 val) ≈ 52 KB */
    ADV_ASSERT(st_before.st_size > 40000, "file should have grown with 1000 appends");

    /* Run compaction */
    ADV_ASSERT(kv_compact(kv) == KV_SUCCESS, "compaction failed");

    struct stat st_after;
    ADV_ASSERT(stat(ADV_TEST_DB, &st_after) == 0, "stat after failed");
    /* After compaction: 32 byte file header + 24 byte record header + 9 key + 19 val = ~84 bytes */
    ADV_ASSERT(st_after.st_size < 200, "compaction should shrink file to < 200 bytes");

    /* Verify latest value is preserved */
    char final_buf[64];
    size_t flen = sizeof(final_buf);
    ADV_ASSERT(kv_get(kv, "rapid_key", final_buf, &flen) == KV_SUCCESS, "get after compact failed");
    char expected[64];
    snprintf(expected, sizeof(expected), "iteration_val_%05d", iterations - 1);
    ADV_ASSERT(flen == strlen(expected), "final len mismatch");
    ADV_ASSERT(memcmp(final_buf, expected, flen) == 0, "final data mismatch");

    kv_close(kv);

    /* Reopen and re-verify */
    kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "reopen failed");
    flen = sizeof(final_buf);
    ADV_ASSERT(kv_get(kv, "rapid_key", final_buf, &flen) == KV_SUCCESS, "get after reopen failed");
    ADV_ASSERT(memcmp(final_buf, expected, flen) == 0, "final data mismatch after reopen");
    kv_close(kv);

    return 1;
}

/* 4. Deleted keys (tombstone verification, resurrection, duplicate deletion) */
static int test_tombstone_lifecycle(void) {
    kv_store_t* kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "kv_open failed");

    ADV_ASSERT(kv_put(kv, "k_dead", "initial_val", 11) == KV_SUCCESS, "put failed");
    ADV_ASSERT(kv_delete(kv, "k_dead") == KV_SUCCESS, "delete failed");

    char buf[32];
    size_t len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "k_dead", buf, &len) == KV_ERR_NOT_FOUND, "deleted key should return NOT_FOUND");

    /* Duplicate delete must return NOT_FOUND */
    ADV_ASSERT(kv_delete(kv, "k_dead") == KV_ERR_NOT_FOUND, "duplicate delete should fail");

    /* Delete never-existing key */
    ADV_ASSERT(kv_delete(kv, "never_existed") == KV_ERR_NOT_FOUND, "delete non-existent should fail");

    /* Close and reopen: deleted key must remain deleted */
    kv_close(kv);
    kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "reopen failed");
    len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "k_dead", buf, &len) == KV_ERR_NOT_FOUND, "deleted key must remain deleted after restart");

    /* Resurrect key: put again */
    ADV_ASSERT(kv_put(kv, "k_dead", "resurrected", 11) == KV_SUCCESS, "resurrect put failed");
    len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "k_dead", buf, &len) == KV_SUCCESS, "resurrected get failed");
    ADV_ASSERT(len == 11, "len mismatch");
    ADV_ASSERT(memcmp(buf, "resurrected", 11) == 0, "resurrected content mismatch");

    /* Re-delete and compact */
    ADV_ASSERT(kv_delete(kv, "k_dead") == KV_SUCCESS, "re-delete failed");
    ADV_ASSERT(kv_compact(kv) == KV_SUCCESS, "compact failed");
    len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "k_dead", buf, &len) == KV_ERR_NOT_FOUND, "should remain deleted after compact");

    kv_close(kv);
    return 1;
}

/* 5. Simulated bit-flips in file headers or record payloads verifying CRC-32 detects corruption */
static int test_crc32_corruption_detection(void) {
    /* Step A: Bit-flip in file header magic */
    {
        kv_store_t* kv = kv_open(ADV_TEST_DB);
        ADV_ASSERT(kv != NULL, "open failed");
        ADV_ASSERT(kv_put(kv, "hdr_test", "12345", 5) == KV_SUCCESS, "put failed");
        kv_close(kv);

        int fd = open(ADV_TEST_DB, O_RDWR);
        ADV_ASSERT(fd >= 0, "open raw failed");
        uint8_t magic_byte = 0;
        ADV_ASSERT(read(fd, &magic_byte, 1) == 1, "read magic byte failed");
        magic_byte ^= 0x55; /* Corrupt file magic */
        lseek(fd, 0, SEEK_SET);
        ADV_ASSERT(write(fd, &magic_byte, 1) == 1, "write corrupt magic failed");
        fsync(fd);
        close(fd);

        /* kv_open must reject file with invalid magic */
        kv_store_t* kv_bad = kv_open(ADV_TEST_DB);
        ADV_ASSERT(kv_bad == NULL, "kv_open should fail on corrupt file header magic");
    }

    unlink(ADV_TEST_DB);

    /* Step B: Bit-flip in record payload */
    {
        kv_store_t* kv = kv_open(ADV_TEST_DB);
        ADV_ASSERT(kv != NULL, "open failed");
        ADV_ASSERT(kv_put(kv, "corrupt_payload_key", "SuperSecretDataString", 21) == KV_SUCCESS, "put 1 failed");
        ADV_ASSERT(kv_put(kv, "intact_key", "SafeAndSound", 12) == KV_SUCCESS, "put 2 failed");
        kv_close(kv);

        /* Find offset of "SuperSecretDataString" in file and flip a bit */
        int fd = open(ADV_TEST_DB, O_RDWR);
        ADV_ASSERT(fd >= 0, "open raw failed");

        /* File layout: 32-byte file header + 24-byte rec header + 19-byte key ("corrupt_payload_key") + 21-byte val */
        off_t payload_offset = 32 + 24 + 19 + 5; /* 5th byte of value */
        lseek(fd, payload_offset, SEEK_SET);
        uint8_t byte = 0;
        ADV_ASSERT(read(fd, &byte, 1) == 1, "read payload byte failed");
        byte ^= 0x08; /* Flip bit 3 */
        lseek(fd, payload_offset, SEEK_SET);
        ADV_ASSERT(write(fd, &byte, 1) == 1, "write bitflip failed");
        fsync(fd);
        close(fd);

        /* Open store: corrupt record payload must trigger KV_ERR_CORRUPT */
        kv_store_t* kv_chk = kv_open(ADV_TEST_DB);
        ADV_ASSERT(kv_chk != NULL, "open after payload bitflip failed");

        char buf[64];
        size_t len = sizeof(buf);
        int ret = kv_get(kv_chk, "corrupt_payload_key", buf, &len);
        ADV_ASSERT(ret == KV_ERR_CORRUPT, "Expected KV_ERR_CORRUPT on payload bitflip");

        /* Independent record "intact_key" must still be read cleanly */
        len = sizeof(buf);
        ret = kv_get(kv_chk, "intact_key", buf, &len);
        ADV_ASSERT(ret == KV_SUCCESS, "Intact record should be unaffected");
        ADV_ASSERT(len == 12, "Intact length mismatch");
        ADV_ASSERT(memcmp(buf, "SafeAndSound", 12) == 0, "Intact content mismatch");

        kv_close(kv_chk);
    }

    unlink(ADV_TEST_DB);

    /* Step C: Bit-flip in record header */
    {
        kv_store_t* kv = kv_open(ADV_TEST_DB);
        ADV_ASSERT(kv != NULL, "open failed");
        ADV_ASSERT(kv_put(kv, "rec_hdr_test", "HeaderPayload", 13) == KV_SUCCESS, "put failed");
        kv_close(kv);

        int fd = open(ADV_TEST_DB, O_RDWR);
        ADV_ASSERT(fd >= 0, "open raw failed");
        /* Record header starts at offset 32. Corrupt byte at offset 34 */
        lseek(fd, 34, SEEK_SET);
        uint8_t byte = 0;
        ADV_ASSERT(read(fd, &byte, 1) == 1, "read hdr byte failed");
        byte ^= 0x80;
        lseek(fd, 34, SEEK_SET);
        ADV_ASSERT(write(fd, &byte, 1) == 1, "write corrupt hdr byte failed");
        fsync(fd);
        close(fd);

        /* Reopen: Header CRC mismatch should be caught at recovery */
        kv_store_t* kv_chk = kv_open(ADV_TEST_DB);
        ADV_ASSERT(kv_chk != NULL, "reopen should recover by truncating corrupt tail");
        char buf[64];
        size_t len = sizeof(buf);
        /* Corrupt record at EOF was truncated away */
        ADV_ASSERT(kv_get(kv_chk, "rec_hdr_test", buf, &len) == KV_ERR_NOT_FOUND, "Corrupted record should not be found");
        kv_close(kv_chk);
    }

    return 1;
}

/* 6. Simulated crash / truncation at EOF */
static int test_simulated_crash_eof_truncation(void) {
    /* Setup 2 valid records */
    kv_store_t* kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "open failed");
    ADV_ASSERT(kv_put(kv, "survivor_1", "val_one", 7) == KV_SUCCESS, "put 1 failed");
    ADV_ASSERT(kv_put(kv, "survivor_2", "val_two", 7) == KV_SUCCESS, "put 2 failed");
    kv_close(kv);

    struct stat st_valid;
    ADV_ASSERT(stat(ADV_TEST_DB, &st_valid) == 0, "stat valid failed");

    /* Sub-case 6a: Partial record header at EOF (only 11 bytes of 24-byte header) */
    int fd = open(ADV_TEST_DB, O_WRONLY | O_APPEND);
    ADV_ASSERT(fd >= 0, "open append failed");
    uint8_t partial_hdr[11] = {0x44, 0x43, 0x45, 0x52, 0x08, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00};
    ADV_ASSERT(write(fd, partial_hdr, sizeof(partial_hdr)) == sizeof(partial_hdr), "write partial hdr failed");
    fsync(fd);
    close(fd);

    /* Open store: engine should truncate back to st_valid.st_size */
    kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "open after crash 6a failed");

    struct stat st_recovered;
    ADV_ASSERT(stat(ADV_TEST_DB, &st_recovered) == 0, "stat recovered failed");
    ADV_ASSERT(st_recovered.st_size == st_valid.st_size, "File not truncated back to valid boundary");

    char buf[32];
    size_t len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "survivor_1", buf, &len) == KV_SUCCESS, "survivor_1 get failed");
    ADV_ASSERT(memcmp(buf, "val_one", 7) == 0, "survivor_1 content mismatch");
    len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "survivor_2", buf, &len) == KV_SUCCESS, "survivor_2 get failed");
    ADV_ASSERT(memcmp(buf, "val_two", 7) == 0, "survivor_2 content mismatch");

    /* Write new record after recovery */
    ADV_ASSERT(kv_put(kv, "survivor_3", "val_three", 9) == KV_SUCCESS, "put 3 failed");
    len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "survivor_3", buf, &len) == KV_SUCCESS, "get 3 failed");
    ADV_ASSERT(memcmp(buf, "val_three", 9) == 0, "survivor_3 content mismatch");
    kv_close(kv);

    /* Sub-case 6b: Full header but truncated payload (power cut during write) */
    fd = open(ADV_TEST_DB, O_RDWR);
    ADV_ASSERT(fd >= 0, "open raw failed");
    off_t valid_size_2 = lseek(fd, 0, SEEK_END);

    /* Craft a valid 24-byte record header with key_len=5, val_len=50, but write only 3 payload bytes */
    /* magic 0x52454344, key_len 5, val_len 50, flags 1 */
    kv_record_header_t broken_rh;
    broken_rh.magic = KV_RECORD_MAGIC;
    broken_rh.key_len = 5;
    broken_rh.val_len = 50;
    broken_rh.flags = KV_FLAG_ACTIVE;
    broken_rh.crc32 = 0x12345678; /* doesn't matter, payload will be short */
    /* compute header_crc over first 20 bytes so header itself is valid */
    /* We can call crc32 directly or emulate it */
    extern uint32_t crc32_calculate(const void* buf, size_t len);
    broken_rh.header_crc = crc32_calculate(&broken_rh, 20);

    ADV_ASSERT(write(fd, &broken_rh, sizeof(broken_rh)) == sizeof(broken_rh), "write broken header failed");
    uint8_t short_payload[3] = {'k', 'e', 'y'};
    ADV_ASSERT(write(fd, short_payload, sizeof(short_payload)) == sizeof(short_payload), "write short payload failed");
    fsync(fd);
    close(fd);

    /* Reopen: engine must detect payload < key_len + val_len and truncate back to valid_size_2 */
    kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "open after crash 6b failed");

    struct stat st_recovered_2;
    ADV_ASSERT(stat(ADV_TEST_DB, &st_recovered_2) == 0, "stat recovered 2 failed");
    ADV_ASSERT(st_recovered_2.st_size == valid_size_2, "File not truncated back to valid size after short payload");

    len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "survivor_1", buf, &len) == KV_SUCCESS, "survivor_1 survived crash 6b");
    len = sizeof(buf);
    ADV_ASSERT(kv_get(kv, "survivor_3", buf, &len) == KV_SUCCESS, "survivor_3 survived crash 6b");

    kv_close(kv);
    return 1;
}

/* 7. Compaction while reading/writing (interleaved operations) */
static int test_interleaved_compaction_and_io(void) {
    kv_store_t* kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "open failed");

    char kbuf[32];
    char vbuf[64];

    /* Phase 1: Insert 200 keys */
    for (int i = 0; i < 200; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        snprintf(vbuf, sizeof(vbuf), "InitialPayload_%04d", i);
        ADV_ASSERT(kv_put(kv, kbuf, vbuf, strlen(vbuf)) == KV_SUCCESS, "phase 1 put failed");
    }

    /* Phase 2: Overwrite first 50 keys */
    for (int i = 0; i < 50; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        snprintf(vbuf, sizeof(vbuf), "Overwritten_%04d", i);
        ADV_ASSERT(kv_put(kv, kbuf, vbuf, strlen(vbuf)) == KV_SUCCESS, "phase 2 put failed");
    }

    /* Phase 3: Delete keys 50..99 */
    for (int i = 50; i < 100; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        ADV_ASSERT(kv_delete(kv, kbuf) == KV_SUCCESS, "phase 3 delete failed");
    }

    /* Phase 4: Compact immediately */
    ADV_ASSERT(kv_compact(kv) == KV_SUCCESS, "compaction 1 failed");

    /* Phase 5: Without closing, immediately do more writes and reads */
    for (int i = 200; i < 250; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        snprintf(vbuf, sizeof(vbuf), "NewAppended_%04d", i);
        ADV_ASSERT(kv_put(kv, kbuf, vbuf, strlen(vbuf)) == KV_SUCCESS, "phase 5 put failed");
    }

    /* Delete keys 0..19 */
    for (int i = 0; i < 20; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        ADV_ASSERT(kv_delete(kv, kbuf) == KV_SUCCESS, "phase 5 delete failed");
    }

    /* Verify all key states */
    char out[64];
    size_t olen = sizeof(out);

    /* 0..19: deleted */
    for (int i = 0; i < 20; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        ADV_ASSERT(kv_get(kv, kbuf, out, &olen) == KV_ERR_NOT_FOUND, "0..19 should be NOT_FOUND");
    }

    /* 20..49: overwritten */
    for (int i = 20; i < 50; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        olen = sizeof(out);
        ADV_ASSERT(kv_get(kv, kbuf, out, &olen) == KV_SUCCESS, "20..49 get failed");
        snprintf(vbuf, sizeof(vbuf), "Overwritten_%04d", i);
        ADV_ASSERT(olen == strlen(vbuf), "20..49 len mismatch");
        ADV_ASSERT(memcmp(out, vbuf, olen) == 0, "20..49 content mismatch");
    }

    /* 50..99: deleted */
    for (int i = 50; i < 100; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        ADV_ASSERT(kv_get(kv, kbuf, out, &olen) == KV_ERR_NOT_FOUND, "50..99 should be NOT_FOUND");
    }

    /* 100..199: initial payload */
    for (int i = 100; i < 200; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        olen = sizeof(out);
        ADV_ASSERT(kv_get(kv, kbuf, out, &olen) == KV_SUCCESS, "100..199 get failed");
        snprintf(vbuf, sizeof(vbuf), "InitialPayload_%04d", i);
        ADV_ASSERT(olen == strlen(vbuf), "100..199 len mismatch");
        ADV_ASSERT(memcmp(out, vbuf, olen) == 0, "100..199 content mismatch");
    }

    /* 200..249: new appended */
    for (int i = 200; i < 250; i++) {
        snprintf(kbuf, sizeof(kbuf), "user_%04d", i);
        olen = sizeof(out);
        ADV_ASSERT(kv_get(kv, kbuf, out, &olen) == KV_SUCCESS, "200..249 get failed");
        snprintf(vbuf, sizeof(vbuf), "NewAppended_%04d", i);
        ADV_ASSERT(olen == strlen(vbuf), "200..249 len mismatch");
        ADV_ASSERT(memcmp(out, vbuf, olen) == 0, "200..249 content mismatch");
    }

    /* Compact second time */
    ADV_ASSERT(kv_compact(kv) == KV_SUCCESS, "compaction 2 failed");

    /* Close and reopen, verify again */
    kv_close(kv);

    kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "reopen after compact 2 failed");

    /* Verify one from each bucket */
    olen = sizeof(out);
    ADV_ASSERT(kv_get(kv, "user_0005", out, &olen) == KV_ERR_NOT_FOUND, "user_0005 should be deleted");

    olen = sizeof(out);
    ADV_ASSERT(kv_get(kv, "user_0025", out, &olen) == KV_SUCCESS, "user_0025 should exist");
    ADV_ASSERT(memcmp(out, "Overwritten_0025", 16) == 0, "user_0025 mismatch");

    olen = sizeof(out);
    ADV_ASSERT(kv_get(kv, "user_0075", out, &olen) == KV_ERR_NOT_FOUND, "user_0075 should be deleted");

    olen = sizeof(out);
    ADV_ASSERT(kv_get(kv, "user_0150", out, &olen) == KV_SUCCESS, "user_0150 should exist");
    ADV_ASSERT(memcmp(out, "InitialPayload_0150", 19) == 0, "user_0150 mismatch");

    olen = sizeof(out);
    ADV_ASSERT(kv_get(kv, "user_0225", out, &olen) == KV_SUCCESS, "user_0225 should exist");
    ADV_ASSERT(memcmp(out, "NewAppended_0225", 16) == 0, "user_0225 mismatch");

    kv_close(kv);
    return 1;
}

/* 8. Edge cases: empty values, compacting empty DB, NULL parameter safety */
static int test_edge_cases(void) {
    /* 8a: NULL parameter safety */
    ADV_ASSERT(kv_open(NULL) == NULL, "kv_open(NULL) should return NULL");
    ADV_ASSERT(kv_put(NULL, "k", "v", 1) == KV_ERR_INVALID_ARG, "kv_put(NULL) check");
    ADV_ASSERT(kv_put((kv_store_t*)1, NULL, "v", 1) == KV_ERR_INVALID_ARG, "kv_put(key=NULL) check");
    ADV_ASSERT(kv_put((kv_store_t*)1, "", "v", 1) == KV_ERR_INVALID_ARG, "kv_put(key=\"\") check");
    ADV_ASSERT(kv_put((kv_store_t*)1, "k", NULL, 5) == KV_ERR_INVALID_ARG, "kv_put(val=NULL, len>0) check");
    ADV_ASSERT(kv_get(NULL, "k", NULL, NULL) == KV_ERR_INVALID_ARG, "kv_get(NULL) check");
    ADV_ASSERT(kv_delete(NULL, "k") == KV_ERR_INVALID_ARG, "kv_delete(NULL) check");
    ADV_ASSERT(kv_compact(NULL) == KV_ERR_INVALID_ARG, "kv_compact(NULL) check");
    kv_close(NULL); /* Should be a clean no-op */

    /* 8b: Zero-length value */
    kv_store_t* kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "open failed");
    ADV_ASSERT(kv_put(kv, "empty_key", NULL, 0) == KV_SUCCESS, "put empty value failed");

    size_t qlen = 999;
    ADV_ASSERT(kv_get(kv, "empty_key", NULL, &qlen) == KV_SUCCESS, "size query empty key failed");
    ADV_ASSERT(qlen == 0, "size query should return 0 for empty value");

    char empty_buf[16];
    size_t elen = sizeof(empty_buf);
    ADV_ASSERT(kv_get(kv, "empty_key", empty_buf, &elen) == KV_SUCCESS, "get empty key failed");
    ADV_ASSERT(elen == 0, "returned len should be 0");

    /* 8c: Compact store with only 1 empty key */
    ADV_ASSERT(kv_compact(kv) == KV_SUCCESS, "compact store with empty value failed");
    elen = sizeof(empty_buf);
    ADV_ASSERT(kv_get(kv, "empty_key", empty_buf, &elen) == KV_SUCCESS, "get after compact empty key failed");
    ADV_ASSERT(elen == 0, "returned len after compact should be 0");

    /* Delete the key and compact store with 0 active keys */
    ADV_ASSERT(kv_delete(kv, "empty_key") == KV_SUCCESS, "delete failed");
    ADV_ASSERT(kv_compact(kv) == KV_SUCCESS, "compact empty store failed");

    struct stat st;
    ADV_ASSERT(stat(ADV_TEST_DB, &st) == 0, "stat failed");
    ADV_ASSERT(st.st_size == 32, "Store with 0 keys after compaction must be exactly 32 bytes (file header)");

    kv_close(kv);

    /* Reopen empty store */
    kv = kv_open(ADV_TEST_DB);
    ADV_ASSERT(kv != NULL, "reopen empty store failed");
    elen = sizeof(empty_buf);
    ADV_ASSERT(kv_get(kv, "empty_key", empty_buf, &elen) == KV_ERR_NOT_FOUND, "deleted key check in empty store");
    kv_close(kv);

    return 1;
}

int main(void) {
    printf("=====================================================\n");
    printf("   Capstone 3: kv_store Adversarial Stress Suite     \n");
    printf("=====================================================\n");

    RUN_ADV_TEST(test_large_binary_payloads);
    RUN_ADV_TEST(test_binary_null_bytes);
    RUN_ADV_TEST(test_rapid_repeated_overwrites);
    RUN_ADV_TEST(test_tombstone_lifecycle);
    RUN_ADV_TEST(test_crc32_corruption_detection);
    RUN_ADV_TEST(test_simulated_crash_eof_truncation);
    RUN_ADV_TEST(test_interleaved_compaction_and_io);
    RUN_ADV_TEST(test_edge_cases);

    printf("=====================================================\n");
    printf("Adversarial Results: %d / %d probes passed.\n", g_adv_passed, g_adv_run);
    printf("=====================================================\n");

    return (g_adv_passed == g_adv_run) ? 0 : 1;
}
