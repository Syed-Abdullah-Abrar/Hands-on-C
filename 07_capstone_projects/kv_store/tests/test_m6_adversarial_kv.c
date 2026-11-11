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
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdint.h>

#define M6_KV_DB "/tmp/test_m6_adversarial_kv.bin"

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define M6_KV_ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "\n[M6-KV FAIL] %s (line %d): %s\n", __func__, __LINE__, msg); \
        return 0; \
    } \
} while(0)

#define RUN_M6_KV_TEST(fn) do { \
    g_tests_run++; \
    unlink(M6_KV_DB); \
    char compact_tmp[256]; \
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", M6_KV_DB); \
    unlink(compact_tmp); \
    printf("[M6-KV %02d] %-52s ... ", g_tests_run, #fn); \
    fflush(stdout); \
    if (fn()) { \
        g_tests_passed++; \
        printf("PASS\n"); \
    } else { \
        printf("FAILED\n"); \
    } \
    unlink(M6_KV_DB); \
    unlink(compact_tmp); \
} while(0)

/* 1. Extreme Key & Value Sizes */
static int test_m6_extreme_sizes(void) {
    kv_store_t* kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Failed to open store");

    /* 1-byte key and 1-byte val */
    M6_KV_ASSERT(kv_put(kv, "k", "v", 1) == KV_SUCCESS, "Put 1-byte key/val failed");
    char c = 0;
    size_t len = sizeof(c);
    M6_KV_ASSERT(kv_get(kv, "k", &c, &len) == KV_SUCCESS, "Get 1-byte val failed");
    M6_KV_ASSERT(c == 'v' && len == 1, "1-byte val mismatch");

    /* Zero-length value */
    M6_KV_ASSERT(kv_put(kv, "empty_val", "", 0) == KV_SUCCESS, "Put empty val failed");
    len = 10;
    M6_KV_ASSERT(kv_get(kv, "empty_val", NULL, &len) == KV_SUCCESS, "Query length failed");
    M6_KV_ASSERT(len == 0, "Query length expected 0");

    /* 64 KiB binary payload with embedded nulls */
    size_t bin_sz = 64 * 1024;
    char* bin_data = (char*)malloc(bin_sz);
    M6_KV_ASSERT(bin_data != NULL, "Malloc bin_data failed");
    for (size_t i = 0; i < bin_sz; i++) {
        bin_data[i] = (char)(i & 0xFF);
    }
    M6_KV_ASSERT(kv_put(kv, "large_binary", bin_data, bin_sz) == KV_SUCCESS, "Put large binary failed");

    char* read_buf = (char*)malloc(bin_sz);
    M6_KV_ASSERT(read_buf != NULL, "Malloc read_buf failed");
    len = bin_sz;
    M6_KV_ASSERT(kv_get(kv, "large_binary", read_buf, &len) == KV_SUCCESS, "Get large binary failed");
    M6_KV_ASSERT(len == bin_sz, "Read length mismatch");
    M6_KV_ASSERT(memcmp(bin_data, read_buf, bin_sz) == 0, "Binary payload corrupted");

    free(bin_data);
    free(read_buf);
    kv_close(kv);
    return 1;
}

/* 2. Tombstone Reuse & Key Churn */
static int test_m6_tombstone_lifecycle(void) {
    kv_store_t* kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Failed to open store");

    char key[32];
    char val[32];

    /* Put 40 keys */
    for (int i = 0; i < 40; i++) {
        snprintf(key, sizeof(key), "key_%d", i);
        snprintf(val, sizeof(val), "val_initial_%d", i);
        M6_KV_ASSERT(kv_put(kv, key, val, strlen(val)) == KV_SUCCESS, "Put failed");
    }

    /* Delete all 40 keys */
    for (int i = 0; i < 40; i++) {
        snprintf(key, sizeof(key), "key_%d", i);
        M6_KV_ASSERT(kv_delete(kv, key) == KV_SUCCESS, "Delete failed");
        char buf[64];
        size_t len = sizeof(buf);
        M6_KV_ASSERT(kv_get(kv, key, buf, &len) == KV_ERR_NOT_FOUND, "Key should be deleted");
    }

    /* Re-insert the 40 keys with new values (tombstone reuse) */
    for (int i = 0; i < 40; i++) {
        snprintf(key, sizeof(key), "key_%d", i);
        snprintf(val, sizeof(val), "val_reincarnated_%d", i);
        M6_KV_ASSERT(kv_put(kv, key, val, strlen(val)) == KV_SUCCESS, "Re-put failed");
    }

    /* Verify all reincarnated keys */
    for (int i = 0; i < 40; i++) {
        snprintf(key, sizeof(key), "key_%d", i);
        snprintf(val, sizeof(val), "val_reincarnated_%d", i);
        char buf[64];
        size_t len = sizeof(buf);
        M6_KV_ASSERT(kv_get(kv, key, buf, &len) == KV_SUCCESS, "Get reincarnated failed");
        buf[len] = '\0';
        M6_KV_ASSERT(strcmp(buf, val) == 0, "Reincarnated value mismatch");
    }

    kv_close(kv);
    return 1;
}

/* 3. Multiple Consecutive Compactions */
static int test_m6_multiple_compactions(void) {
    kv_store_t* kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Failed to open store");

    for (int i = 0; i < 30; i++) {
        char key[32], val[32];
        snprintf(key, sizeof(key), "k_%d", i);
        snprintf(val, sizeof(val), "v_%d", i);
        kv_put(kv, key, val, strlen(val));
    }

    /* Delete half the keys */
    for (int i = 0; i < 15; i++) {
        char key[32];
        snprintf(key, sizeof(key), "k_%d", i);
        kv_delete(kv, key);
    }

    /* Compact 4 times consecutively */
    for (int c = 1; c <= 4; c++) {
        M6_KV_ASSERT(kv_compact(kv) == KV_SUCCESS, "Consecutive compact failed");

        /* Verify remaining 15 keys */
        for (int i = 15; i < 30; i++) {
            char key[32], val[32], buf[64];
            snprintf(key, sizeof(key), "k_%d", i);
            snprintf(val, sizeof(val), "v_%d", i);
            size_t len = sizeof(buf);
            M6_KV_ASSERT(kv_get(kv, key, buf, &len) == KV_SUCCESS, "Get after compact failed");
            buf[len] = '\0';
            M6_KV_ASSERT(strcmp(buf, val) == 0, "Value mismatch after compact");
        }
    }

    kv_close(kv);
    return 1;
}

/* 4. 100% Tombstones Compaction to Empty Header */
static int test_m6_100_percent_tombstone_compaction(void) {
    kv_store_t* kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Failed to open store");

    for (int i = 0; i < 20; i++) {
        char key[32];
        snprintf(key, sizeof(key), "del_me_%d", i);
        kv_put(kv, key, "some_data", 9);
        kv_delete(kv, key);
    }

    /* Compact store with 0 active keys */
    M6_KV_ASSERT(kv_compact(kv) == KV_SUCCESS, "Compaction with 0 active keys failed");
    kv_close(kv);

    /* Verify file size is exactly sizeof(kv_file_header_t) = 32 */
    struct stat st;
    M6_KV_ASSERT(stat(M6_KV_DB, &st) == 0, "Stat failed");
    M6_KV_ASSERT(st.st_size == (off_t)sizeof(kv_file_header_t), "Compacted file size should be 32 bytes");

    /* Verify reopened empty DB can accept new keys */
    kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Reopening compacted empty DB failed");
    M6_KV_ASSERT(kv_put(kv, "fresh_key", "fresh_val", 9) == KV_SUCCESS, "Put after empty compact failed");
    char buf[32];
    size_t len = sizeof(buf);
    M6_KV_ASSERT(kv_get(kv, "fresh_key", buf, &len) == KV_SUCCESS, "Get after empty compact failed");
    buf[len] = '\0';
    M6_KV_ASSERT(strcmp(buf, "fresh_val") == 0, "Fresh val mismatch");
    kv_close(kv);

    return 1;
}

/* 5. Compaction Rejects Corrupted Payload */
static int test_m6_compaction_rejects_corrupted_payload(void) {
    kv_store_t* kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Failed to open store");
    kv_put(kv, "key1", "val1_clean", 10);
    kv_put(kv, "key2", "val2_clean", 10);
    kv_close(kv);

    /* Corrupt payload of key1 in file: offset 32 (file hdr) + 24 (rec hdr) + 4 (key1) = 60 */
    int fd = open(M6_KV_DB, O_RDWR);
    M6_KV_ASSERT(fd >= 0, "Open failed");
    lseek(fd, 60, SEEK_SET);
    char bad_byte = 0x7F;
    write(fd, &bad_byte, 1);
    close(fd);

    kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Open corrupted store failed");

    /* Attempt compaction: must detect payload CRC mismatch and abort with KV_ERR_CORRUPT */
    int comp_res = kv_compact(kv);
    M6_KV_ASSERT(comp_res == KV_ERR_CORRUPT, "Compaction did not detect payload CRC corruption");

    /* Ensure .compact temporary file was cleaned up */
    char compact_tmp[256];
    snprintf(compact_tmp, sizeof(compact_tmp), "%s.compact", M6_KV_DB);
    M6_KV_ASSERT(access(compact_tmp, F_OK) != 0, "Temporary compact file was not cleaned up");

    kv_close(kv);
    return 1;
}

/* 6. Crash Recovery on Truncated EOF */
static int test_m6_eof_truncation_recovery(void) {
    kv_store_t* kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Failed to open store");
    for (int i = 0; i < 5; i++) {
        char key[16], val[16];
        snprintf(key, sizeof(key), "valid_%d", i);
        snprintf(val, sizeof(val), "data_%d", i);
        kv_put(kv, key, val, strlen(val));
    }
    kv_close(kv);

    /* Append partial 10 bytes of an incomplete record header */
    int fd = open(M6_KV_DB, O_WRONLY | O_APPEND);
    M6_KV_ASSERT(fd >= 0, "Open append failed");
    char partial_hdr[10] = { 'R', 'E', 'C', 'D', 0, 0, 0, 5, 0, 0 };
    write(fd, partial_hdr, sizeof(partial_hdr));
    close(fd);

    /* Open store: should recover by rolling back partial write */
    kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Open after crash truncation failed");

    /* Verify all 5 valid keys exist */
    for (int i = 0; i < 5; i++) {
        char key[16], val[16], buf[32];
        snprintf(key, sizeof(key), "valid_%d", i);
        snprintf(val, sizeof(val), "data_%d", i);
        size_t len = sizeof(buf);
        M6_KV_ASSERT(kv_get(kv, key, buf, &len) == KV_SUCCESS, "Valid key missing after recovery");
        buf[len] = '\0';
        M6_KV_ASSERT(strcmp(buf, val) == 0, "Valid data mismatch");
    }

    kv_close(kv);
    return 1;
}

/* 7. Invalid Arguments Rejection */
static int test_m6_invalid_arguments(void) {
    kv_store_t* kv = kv_open(M6_KV_DB);
    M6_KV_ASSERT(kv != NULL, "Open failed");

    M6_KV_ASSERT(kv_put(NULL, "k", "v", 1) == KV_ERR_INVALID_ARG, "NULL kv rejected");
    M6_KV_ASSERT(kv_put(kv, NULL, "v", 1) == KV_ERR_INVALID_ARG, "NULL key rejected");
    M6_KV_ASSERT(kv_put(kv, "", "v", 1) == KV_ERR_INVALID_ARG, "Empty key rejected");
    M6_KV_ASSERT(kv_put(kv, "k", NULL, 1) == KV_ERR_INVALID_ARG, "NULL val with len>0 rejected");

    size_t len = 10;
    char buf[10];
    M6_KV_ASSERT(kv_get(NULL, "k", buf, &len) == KV_ERR_INVALID_ARG, "NULL kv get rejected");
    M6_KV_ASSERT(kv_get(kv, NULL, buf, &len) == KV_ERR_INVALID_ARG, "NULL key get rejected");
    M6_KV_ASSERT(kv_get(kv, "", buf, &len) == KV_ERR_INVALID_ARG, "Empty key get rejected");
    M6_KV_ASSERT(kv_get(kv, "k", buf, NULL) == KV_ERR_INVALID_ARG, "NULL len get rejected");

    M6_KV_ASSERT(kv_delete(NULL, "k") == KV_ERR_INVALID_ARG, "NULL kv del rejected");
    M6_KV_ASSERT(kv_delete(kv, NULL) == KV_ERR_INVALID_ARG, "NULL key del rejected");
    M6_KV_ASSERT(kv_delete(kv, "") == KV_ERR_INVALID_ARG, "Empty key del rejected");

    kv_close(kv);
    return 1;
}

int main(void) {
    printf("========================================================\n");
    printf("   Milestone 6 Adversarial Challenge: kv_store Suite    \n");
    printf("========================================================\n");

    RUN_M6_KV_TEST(test_m6_extreme_sizes);
    RUN_M6_KV_TEST(test_m6_tombstone_lifecycle);
    RUN_M6_KV_TEST(test_m6_multiple_compactions);
    RUN_M6_KV_TEST(test_m6_100_percent_tombstone_compaction);
    RUN_M6_KV_TEST(test_m6_compaction_rejects_corrupted_payload);
    RUN_M6_KV_TEST(test_m6_eof_truncation_recovery);
    RUN_M6_KV_TEST(test_m6_invalid_arguments);

    printf("========================================================\n");
    printf("Result: %d / %d tests passed.\n", g_tests_passed, g_tests_run);
    printf("========================================================\n");

    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
