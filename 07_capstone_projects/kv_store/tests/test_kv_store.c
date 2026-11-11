#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "kv_store.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST_DB "/tmp/test_kv_store_db.bin"

#define TEST_ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s (line %d): %s\n", __func__, __LINE__, msg); \
        return 0; \
    } \
} while(0)

#define RUN_TEST(fn) do { \
    g_tests_run++; \
    unlink(TEST_DB); \
    char compact_tmp[128]; \
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", TEST_DB); \
    unlink(compact_tmp); \
    printf("Running %-35s ... ", #fn); \
    fflush(stdout); \
    if (fn()) { \
        g_tests_passed++; \
        printf("PASS\n"); \
    } else { \
        printf("FAILED\n"); \
    } \
    unlink(TEST_DB); \
    unlink(compact_tmp); \
} while(0)

/* Test K1: Basic Put and Get */
static int test_basic_put_get(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "Failed to open kv_store");

    const char* val = "beta";
    int ret = kv_put(kv, "alpha", val, strlen(val));
    TEST_ASSERT(ret == KV_SUCCESS, "kv_put failed");

    char buf[64];
    size_t len = sizeof(buf);
    ret = kv_get(kv, "alpha", buf, &len);
    TEST_ASSERT(ret == KV_SUCCESS, "kv_get failed");
    TEST_ASSERT(len == 4, "Returned length mismatch");
    TEST_ASSERT(memcmp(buf, "beta", 4) == 0, "Payload mismatch");

    kv_close(kv);
    return 1;
}

/* Test K2: Overwrite Durability */
static int test_overwrite(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    TEST_ASSERT(kv_put(kv, "user", "Alice", 5) == KV_SUCCESS, "put 1 failed");
    TEST_ASSERT(kv_put(kv, "user", "Bob", 3) == KV_SUCCESS, "put 2 failed");

    char buf[64];
    size_t len = sizeof(buf);
    TEST_ASSERT(kv_get(kv, "user", buf, &len) == KV_SUCCESS, "get failed");
    TEST_ASSERT(len == 3, "Length should be 3");
    TEST_ASSERT(memcmp(buf, "Bob", 3) == 0, "Payload should be Bob");

    kv_close(kv);
    return 1;
}

/* Test K3: Tombstone Deletion */
static int test_tombstone_delete(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    TEST_ASSERT(kv_put(kv, "temp", "123", 3) == KV_SUCCESS, "put failed");
    TEST_ASSERT(kv_delete(kv, "temp") == KV_SUCCESS, "delete failed");

    char buf[32];
    size_t len = sizeof(buf);
    int ret = kv_get(kv, "temp", buf, &len);
    TEST_ASSERT(ret == KV_ERR_NOT_FOUND, "Deleted key should return KV_ERR_NOT_FOUND");

    /* Deleting non-existent key returns KV_ERR_NOT_FOUND */
    TEST_ASSERT(kv_delete(kv, "temp") == KV_ERR_NOT_FOUND, "Duplicate delete should fail");

    kv_close(kv);
    return 1;
}

/* Test K4: Arbitrary Binary Data (embedded nulls and 0xFF) */
static int test_binary_data(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    uint8_t bin_in[512];
    for (size_t i = 0; i < sizeof(bin_in); i++) {
        bin_in[i] = (uint8_t)(i % 256);
    }
    bin_in[0] = 0x00;
    bin_in[10] = 0x00;
    bin_in[100] = 0xFF;

    TEST_ASSERT(kv_put(kv, "bin_key", bin_in, sizeof(bin_in)) == KV_SUCCESS, "put binary failed");

    uint8_t bin_out[512];
    size_t len = sizeof(bin_out);
    TEST_ASSERT(kv_get(kv, "bin_key", bin_out, &len) == KV_SUCCESS, "get binary failed");
    TEST_ASSERT(len == sizeof(bin_in), "Binary length mismatch");
    TEST_ASSERT(memcmp(bin_in, bin_out, sizeof(bin_in)) == 0, "Binary payload mismatch");

    kv_close(kv);
    return 1;
}

/* Test K5: Cross-Process / Restart Persistence */
static int test_persistence_restart(void) {
    /* Instance 1: write 100 keys and close */
    kv_store_t* kv1 = kv_open(TEST_DB);
    TEST_ASSERT(kv1 != NULL, "kv_open 1 failed");

    char kbuf[32];
    char vbuf[32];
    for (int i = 0; i < 100; i++) {
        snprintf(kbuf, sizeof(kbuf), "key_%03d", i);
        snprintf(vbuf, sizeof(vbuf), "val_%03d", i);
        TEST_ASSERT(kv_put(kv1, kbuf, vbuf, strlen(vbuf)) == KV_SUCCESS, "put failed");
    }
    kv_close(kv1);

    /* Instance 2: reopen store and verify all 100 keys */
    kv_store_t* kv2 = kv_open(TEST_DB);
    TEST_ASSERT(kv2 != NULL, "kv_open 2 failed");

    for (int i = 0; i < 100; i++) {
        snprintf(kbuf, sizeof(kbuf), "key_%03d", i);
        snprintf(vbuf, sizeof(vbuf), "val_%03d", i);
        char out[32];
        size_t len = sizeof(out);
        TEST_ASSERT(kv_get(kv2, kbuf, out, &len) == KV_SUCCESS, "get failed after reopen");
        TEST_ASSERT(len == strlen(vbuf), "Length mismatch");
        TEST_ASSERT(memcmp(out, vbuf, len) == 0, "Data mismatch");
    }
    kv_close(kv2);
    return 1;
}

/* Test K6: CRC-32 Bit-flip Corruption Detection */
static int test_crc_bitflip_detection(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    const char* val = "SecretPayload12345";
    TEST_ASSERT(kv_put(kv, "integrity_key", val, strlen(val)) == KV_SUCCESS, "put failed");
    kv_close(kv);

    /* Inject bit-flip directly into the payload bytes on disk */
    int fd = open(TEST_DB, O_RDWR);
    TEST_ASSERT(fd >= 0, "open for corruption failed");
    off_t size = lseek(fd, 0, SEEK_END);
    TEST_ASSERT(size > 5, "file too small");

    /* Corrupt byte near end of file */
    off_t corrupt_pos = size - 3;
    lseek(fd, corrupt_pos, SEEK_SET);
    uint8_t b = 0;
    TEST_ASSERT(read(fd, &b, 1) == 1, "read failed");
    b ^= 0x01; /* flip lowest bit */
    lseek(fd, corrupt_pos, SEEK_SET);
    TEST_ASSERT(write(fd, &b, 1) == 1, "write failed");
    fsync(fd);
    close(fd);

    /* Reopen store and attempt get */
    kv_store_t* kv_corrupt = kv_open(TEST_DB);
    TEST_ASSERT(kv_corrupt != NULL, "open after corruption failed");

    char buf[64];
    size_t len = sizeof(buf);
    int ret = kv_get(kv_corrupt, "integrity_key", buf, &len);
    TEST_ASSERT(ret == KV_ERR_CORRUPT, "Expected KV_ERR_CORRUPT on bit-flip");

    kv_close(kv_corrupt);
    return 1;
}

/* Test K7: Undersized Buffer and Size Query */
static int test_buffer_query(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    const char* val = "0123456789";
    TEST_ASSERT(kv_put(kv, "size_key", val, 10) == KV_SUCCESS, "put failed");

    /* Size query with NULL buffer */
    size_t required_len = 0;
    int ret = kv_get(kv, "size_key", NULL, &required_len);
    TEST_ASSERT(ret == KV_SUCCESS, "NULL buffer size query failed");
    TEST_ASSERT(required_len == 10, "Required size should be 10");

    /* Undersized buffer */
    char small_buf[4];
    size_t small_len = sizeof(small_buf);
    ret = kv_get(kv, "size_key", small_buf, &small_len);
    TEST_ASSERT(ret == KV_ERR_BUFFER_SMALL, "Expected KV_ERR_BUFFER_SMALL");
    TEST_ASSERT(small_len == 10, "Should report required size 10");

    kv_close(kv);
    return 1;
}

/* Test K8: Truncated Record Crash Recovery */
static int test_crash_truncation_recovery(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    TEST_ASSERT(kv_put(kv, "valid1", "data1", 5) == KV_SUCCESS, "put 1 failed");
    TEST_ASSERT(kv_put(kv, "valid2", "data2", 5) == KV_SUCCESS, "put 2 failed");
    kv_close(kv);

    /* Simulate partial record write caused by power cut */
    int fd = open(TEST_DB, O_WRONLY | O_APPEND);
    TEST_ASSERT(fd >= 0, "open failed");
    uint8_t partial_bytes[12] = {0x44, 0x43, 0x45, 0x52, 0x05, 0x00, 0x00, 0x00, 0xAA, 0xBB};
    TEST_ASSERT(write(fd, partial_bytes, sizeof(partial_bytes)) == sizeof(partial_bytes), "write partial failed");
    fsync(fd);
    close(fd);

    /* Open store: engine should detect truncated write at EOF and truncate */
    kv_store_t* kv_recovered = kv_open(TEST_DB);
    TEST_ASSERT(kv_recovered != NULL, "Crash recovery open failed");

    char buf[32];
    size_t len = sizeof(buf);
    TEST_ASSERT(kv_get(kv_recovered, "valid1", buf, &len) == KV_SUCCESS, "valid1 should survive");
    TEST_ASSERT(memcmp(buf, "data1", 5) == 0, "valid1 content check");

    len = sizeof(buf);
    TEST_ASSERT(kv_get(kv_recovered, "valid2", buf, &len) == KV_SUCCESS, "valid2 should survive");
    TEST_ASSERT(memcmp(buf, "data2", 5) == 0, "valid2 content check");

    /* Can append new records after crash recovery */
    TEST_ASSERT(kv_put(kv_recovered, "valid3", "data3", 5) == KV_SUCCESS, "put after recovery failed");
    len = sizeof(buf);
    TEST_ASSERT(kv_get(kv_recovered, "valid3", buf, &len) == KV_SUCCESS, "get after recovery failed");

    kv_close(kv_recovered);
    return 1;
}

/* Test K9: Compaction Space Reclaim */
static int test_compaction(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    /* Write 300 keys */
    char kbuf[32];
    char vbuf[64];
    for (int i = 0; i < 300; i++) {
        snprintf(kbuf, sizeof(kbuf), "k_%04d", i);
        snprintf(vbuf, sizeof(vbuf), "PayloadData_%04d_abcdefghijklmnop", i);
        TEST_ASSERT(kv_put(kv, kbuf, vbuf, strlen(vbuf)) == KV_SUCCESS, "put failed");
    }

    /* Delete 250 keys */
    for (int i = 0; i < 250; i++) {
        snprintf(kbuf, sizeof(kbuf), "k_%04d", i);
        TEST_ASSERT(kv_delete(kv, kbuf) == KV_SUCCESS, "delete failed");
    }

    struct stat st_before;
    TEST_ASSERT(stat(TEST_DB, &st_before) == 0, "stat before failed");

    /* Run compaction */
    TEST_ASSERT(kv_compact(kv) == KV_SUCCESS, "kv_compact failed");

    struct stat st_after;
    TEST_ASSERT(stat(TEST_DB, &st_after) == 0, "stat after failed");

    /* Verify size reclaimed */
    TEST_ASSERT(st_after.st_size < st_before.st_size / 2, "Compaction did not reclaim >50% space");

    /* Verify surviving 50 keys are intact */
    for (int i = 250; i < 300; i++) {
        snprintf(kbuf, sizeof(kbuf), "k_%04d", i);
        snprintf(vbuf, sizeof(vbuf), "PayloadData_%04d_abcdefghijklmnop", i);
        char out[64];
        size_t len = sizeof(out);
        TEST_ASSERT(kv_get(kv, kbuf, out, &len) == KV_SUCCESS, "surviving key missing");
        TEST_ASSERT(len == strlen(vbuf), "surviving length mismatch");
        TEST_ASSERT(memcmp(out, vbuf, len) == 0, "surviving content mismatch");
    }

    /* Verify deleted keys are still not found */
    for (int i = 0; i < 250; i++) {
        snprintf(kbuf, sizeof(kbuf), "k_%04d", i);
        char out[64];
        size_t len = sizeof(out);
        TEST_ASSERT(kv_get(kv, kbuf, out, &len) == KV_ERR_NOT_FOUND, "deleted key reappeared");
    }

    kv_close(kv);
    return 1;
}

/* Test K10: Invalid Arguments Validation */
static int test_invalid_arguments(void) {
    TEST_ASSERT(kv_open(NULL) == NULL, "kv_open(NULL) should return NULL");

    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    /* Empty key and NULL key checks */
    TEST_ASSERT(kv_put(kv, "", "val", 3) == KV_ERR_INVALID_ARG, "empty key in put");
    TEST_ASSERT(kv_put(kv, NULL, "val", 3) == KV_ERR_INVALID_ARG, "NULL key in put");
    TEST_ASSERT(kv_put(NULL, "key", "val", 3) == KV_ERR_INVALID_ARG, "NULL kv in put");

    /* NULL value with non-zero length */
    TEST_ASSERT(kv_put(kv, "key", NULL, 5) == KV_ERR_INVALID_ARG, "NULL val with len > 0");

    /* Oversized val_len (> UINT32_MAX) */
    size_t huge_len = ((size_t)UINT32_MAX) + 10ULL;
    TEST_ASSERT(kv_put(kv, "key", "dummy", huge_len) == KV_ERR_INVALID_ARG, "huge val_len in put");

    /* kv_get checks */
    char buf[16];
    size_t len = sizeof(buf);
    TEST_ASSERT(kv_get(NULL, "key", buf, &len) == KV_ERR_INVALID_ARG, "NULL kv in get");
    TEST_ASSERT(kv_get(kv, NULL, buf, &len) == KV_ERR_INVALID_ARG, "NULL key in get");
    TEST_ASSERT(kv_get(kv, "", buf, &len) == KV_ERR_INVALID_ARG, "empty key in get");
    TEST_ASSERT(kv_get(kv, "key", buf, NULL) == KV_ERR_INVALID_ARG, "NULL len ptr in get");

    /* kv_delete checks */
    TEST_ASSERT(kv_delete(NULL, "key") == KV_ERR_INVALID_ARG, "NULL kv in delete");
    TEST_ASSERT(kv_delete(kv, NULL) == KV_ERR_INVALID_ARG, "NULL key in delete");
    TEST_ASSERT(kv_delete(kv, "") == KV_ERR_INVALID_ARG, "empty key in delete");

    /* kv_compact checks */
    TEST_ASSERT(kv_compact(NULL) == KV_ERR_INVALID_ARG, "NULL kv in compact");

    kv_close(kv);
    return 1;
}

/* Test K11: Compaction Corrupted Payload Rejection */
static int test_compaction_corrupt_rejection(void) {
    kv_store_t* kv = kv_open(TEST_DB);
    TEST_ASSERT(kv != NULL, "kv_open failed");

    TEST_ASSERT(kv_put(kv, "healthy_key1", "healthy_data_1", 14) == KV_SUCCESS, "put 1");
    TEST_ASSERT(kv_put(kv, "corrupt_key2", "corrupt_data_2", 14) == KV_SUCCESS, "put 2");
    kv_close(kv);

    /* Corrupt the payload bytes of corrupt_key2 directly on disk */
    int fd = open(TEST_DB, O_RDWR);
    TEST_ASSERT(fd >= 0, "open for corruption failed");
    off_t size = lseek(fd, 0, SEEK_END);
    TEST_ASSERT(size > 2, "file too small");

    off_t corrupt_pos = size - 2;
    lseek(fd, corrupt_pos, SEEK_SET);
    uint8_t byte_val = 0;
    TEST_ASSERT(read(fd, &byte_val, 1) == 1, "read byte");
    byte_val ^= 0x5A;
    lseek(fd, corrupt_pos, SEEK_SET);
    TEST_ASSERT(write(fd, &byte_val, 1) == 1, "write corrupted byte");
    fsync(fd);
    close(fd);

    /* Open store: indexing succeeds because header is intact */
    kv_store_t* kv_test = kv_open(TEST_DB);
    TEST_ASSERT(kv_test != NULL, "kv_open after disk corruption failed");

    /* Compaction must detect corrupted payload CRC and abort with KV_ERR_CORRUPT */
    int compact_ret = kv_compact(kv_test);
    TEST_ASSERT(compact_ret == KV_ERR_CORRUPT, "kv_compact should reject corrupt record");

    /* Verify temporary .compact file was unlinked */
    char compact_tmp[128];
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", TEST_DB);
    struct stat st;
    TEST_ASSERT(stat(compact_tmp, &st) != 0, "compact temporary file must be unlinked");

    /* Verify uncorrupted key remains fully readable via kv_get */
    char out[32];
    size_t out_len = sizeof(out);
    TEST_ASSERT(kv_get(kv_test, "healthy_key1", out, &out_len) == KV_SUCCESS, "healthy key must survive");
    TEST_ASSERT(memcmp(out, "healthy_data_1", 14) == 0, "healthy key content match");

    kv_close(kv_test);
    return 1;
}

int main(void) {
    printf("=========================================\n");
    printf("    Capstone 3: kv_store Unit Tests      \n");
    printf("=========================================\n");

    RUN_TEST(test_basic_put_get);
    RUN_TEST(test_overwrite);
    RUN_TEST(test_tombstone_delete);
    RUN_TEST(test_binary_data);
    RUN_TEST(test_persistence_restart);
    RUN_TEST(test_crc_bitflip_detection);
    RUN_TEST(test_buffer_query);
    RUN_TEST(test_crash_truncation_recovery);
    RUN_TEST(test_compaction);
    RUN_TEST(test_invalid_arguments);
    RUN_TEST(test_compaction_corrupt_rejection);

    printf("=========================================\n");
    printf("Result: %d / %d tests passed.\n", g_tests_passed, g_tests_run);
    printf("=========================================\n");

    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
