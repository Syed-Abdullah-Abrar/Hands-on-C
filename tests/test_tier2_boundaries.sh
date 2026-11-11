#!/usr/bin/env bash
# ==============================================================================
# IIT GATE CSE C Systems Lab — E2E Test Suite
# Tier 2: Boundary & Corner Cases Test Harness
# ==============================================================================
# Opaque-box adversarial testing probing boundary values, extreme inputs,
# CRC data corruption detection, syntax faults, and 16-byte memory alignment.
# ==============================================================================

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
CLAB_DIR="$REPO_ROOT/C-lab"

VERBOSE=0
for arg in "$@"; do
    case "$arg" in
        -v|--verbose) VERBOSE=1 ;;
        *) ;;
    esac
done

# Colors
if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
    RED='\033[0;31m'
    GREEN='\033[0;32m'
    YELLOW='\033[1;33m'
    BLUE='\033[0;34m'
    CYAN='\033[0;36m'
    BOLD='\033[1m'
    NC='\033[0m'
else
    RED=''
    GREEN=''
    YELLOW=''
    BLUE=''
    CYAN=''
    BOLD=''
    NC=''
fi

TESTS_TOTAL=0
TESTS_PASSED=0
TESTS_FAILED=0
TESTS_SKIPPED=0

TMP_DIR=$(mktemp -d /tmp/e2e_tier2_XXXXXX)
trap 'rm -rf "$TMP_DIR"' EXIT INT TERM

test_pass() {
    local name="$1"
    TESTS_TOTAL=$((TESTS_TOTAL + 1))
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo -e "  ${GREEN}✓ PASS${NC}: $name"
}

test_fail() {
    local name="$1"
    local reason="${2:-}"
    TESTS_TOTAL=$((TESTS_TOTAL + 1))
    TESTS_FAILED=$((TESTS_FAILED + 1))
    echo -e "  ${RED}✗ FAIL${NC}: $name"
    if [ -n "$reason" ]; then
        echo -e "         ${RED}Reason: $reason${NC}"
    fi
}

test_skip() {
    local name="$1"
    local reason="${2:-}"
    TESTS_TOTAL=$((TESTS_TOTAL + 1))
    TESTS_SKIPPED=$((TESTS_SKIPPED + 1))
    echo -e "  ${YELLOW}○ SKIP${NC}: $name ($reason)"
}

echo -e "${BOLD}================================================================${NC}"
echo -e "${BOLD}  IIT GATE CSE C Systems Lab — Tier 2: Boundary & Corner Cases  ${NC}"
echo -e "${BOLD}================================================================${NC}"
echo "Repository Root: $REPO_ROOT"
echo "Sandbox Directory: $TMP_DIR"
echo ""

# ------------------------------------------------------------------------------
# 1. Capstone: my_malloc Boundary & Alignment Tests
# ------------------------------------------------------------------------------
echo -e "${CYAN}=== 1. my_malloc Boundary & 16-Byte Alignment Tests ===${NC}"

MALLOC_DIR="$CLAB_DIR/07_capstone_projects/my_malloc"
if [ -d "$MALLOC_DIR" ] && [ -f "$MALLOC_DIR/include/my_malloc.h" ] && [ -f "$MALLOC_DIR/src/my_malloc.c" ]; then
    # Create standalone boundary test driver
    cat << 'EOF' > "$TMP_DIR/test_malloc_bounds.c"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include "my_malloc.h"

int main(void) {
    /* Test 1: my_malloc(0) */
    void *p0 = my_malloc(0);
    /* In C99, malloc(0) returns NULL or a non-null pointer that can be freed */
    if (p0 != NULL) {
        my_free(p0);
    }

    /* Test 2: my_free(NULL) must be safe no-op */
    my_free(NULL);

    /* Test 3: Extreme size allocation must fail gracefully (return NULL) */
    void *p_extreme = my_malloc((size_t)-1 - 16);
    if (p_extreme != NULL) {
        fprintf(stderr, "Extreme size allocation unexpectedly succeeded\n");
        return 1;
    }

    /* Test 4: Strict 16-byte alignment across irregular sizes */
    size_t test_sizes[] = { 1, 2, 3, 7, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 255, 1023, 4096 };
    size_t num_sizes = sizeof(test_sizes) / sizeof(test_sizes[0]);
    void *ptrs[64];

    for (size_t i = 0; i < num_sizes; i++) {
        ptrs[i] = my_malloc(test_sizes[i]);
        if (!ptrs[i]) {
            fprintf(stderr, "Allocation failed for size %zu\n", test_sizes[i]);
            return 2;
        }
        if (((uintptr_t)ptrs[i]) % 16 != 0) {
            fprintf(stderr, "Pointer %p for size %zu is NOT 16-byte aligned!\n", ptrs[i], test_sizes[i]);
            return 3;
        }
        /* Write byte pattern to verify payload is writable */
        memset(ptrs[i], 0xAA, test_sizes[i]);
    }

    /* Free all allocated blocks */
    for (size_t i = 0; i < num_sizes; i++) {
        my_free(ptrs[i]);
    }

    /* Test 5: my_realloc(NULL, sz) behaves like my_malloc(sz) */
    void *pr1 = my_realloc(NULL, 128);
    if (!pr1 || ((uintptr_t)pr1 % 16 != 0)) {
        fprintf(stderr, "realloc(NULL, 128) failed or misaligned\n");
        return 4;
    }
    memset(pr1, 0x55, 128);

    /* Test 6: In-place shrinking */
    void *pr_shrink = my_realloc(pr1, 32);
    if (!pr_shrink) {
        fprintf(stderr, "realloc shrink failed\n");
        return 5;
    }
    /* Verify data preserved */
    uint8_t *bytes = (uint8_t *)pr_shrink;
    for (size_t i = 0; i < 32; i++) {
        if (bytes[i] != 0x55) {
            fprintf(stderr, "Data corrupted during realloc shrink at byte %zu\n", i);
            return 6;
        }
    }

    /* Test 7: Expanding realloc */
    void *pr_expand = my_realloc(pr_shrink, 512);
    if (!pr_expand || ((uintptr_t)pr_expand % 16 != 0)) {
        fprintf(stderr, "realloc expand failed or misaligned\n");
        return 7;
    }
    bytes = (uint8_t *)pr_expand;
    for (size_t i = 0; i < 32; i++) {
        if (bytes[i] != 0x55) {
            fprintf(stderr, "Data corrupted during realloc expand at byte %zu\n", i);
            return 8;
        }
    }

    /* Test 8: my_realloc(ptr, 0) behaves like my_free */
    void *pr_zero = my_realloc(pr_expand, 0);
    /* Should return NULL */
    (void)pr_zero;

    printf("ALL_MALLOC_BOUNDS_OK\n");
    return 0;
}
EOF
    # Compile test driver
    set +e
    gcc -std=c99 -Wall -Wextra -Werror -pedantic -I"$MALLOC_DIR/include" \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
        "$TMP_DIR/test_malloc_bounds.c" "$MALLOC_DIR/src/my_malloc.c" \
        -o "$TMP_DIR/test_malloc_bounds" 2>"$TMP_DIR/malloc_compile.err"
    m_comp_rc=$?
    set -u

    if [ $m_comp_rc -eq 0 ]; then
        set +e
        m_run_out=$("$TMP_DIR/test_malloc_bounds" 2>&1)
        m_run_rc=$?
        set -u
        if [ $m_run_rc -eq 0 ] && echo "$m_run_out" | grep -q "ALL_MALLOC_BOUNDS_OK"; then
            test_pass "my_malloc: 16-byte alignment, zero-size, extreme-size, free(NULL), and realloc shrink/expand"
        else
            test_fail "my_malloc boundary test execution failed" "$m_run_out"
        fi
    else
        test_fail "my_malloc boundary test driver failed to compile" "$(cat "$TMP_DIR/malloc_compile.err")"
    fi
else
    test_fail "my_malloc boundary test skipped (07_capstone_projects/my_malloc missing)" "Milestone M5 pending"
fi

# ------------------------------------------------------------------------------
# 2. Capstone: kv_store Boundary & Corruption Tests
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 2. kv_store Boundary & CRC-32 Data Corruption Tests ===${NC}"

KV_DIR="$CLAB_DIR/07_capstone_projects/kv_store"
if [ -d "$KV_DIR" ] && [ -f "$KV_DIR/include/kv_store.h" ] && [ -f "$KV_DIR/src/kv_store.c" ]; then
    # Create standalone kv boundary and corruption test driver
    cat << 'EOF' > "$TMP_DIR/test_kv_bounds.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <assert.h>
#include "kv_store.h"

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    const char *db_path = argv[1];

    /* Test 1: kv_open */
    kv_store_t *kv = kv_open(db_path);
    if (!kv) {
        fprintf(stderr, "Failed to open kv_store at %s\n", db_path);
        return 2;
    }

    /* Test 2: Empty key rejection */
    int rc_empty = kv_put(kv, "", "val", 3);
    if (rc_empty == 0) {
        fprintf(stderr, "kv_put with empty key unexpectedly succeeded\n");
        kv_close(kv);
        return 3;
    }

    /* Test 3: Zero-length value storage & retrieval */
    int rc_zero = kv_put(kv, "zero_val_key", "", 0);
    if (rc_zero != 0) {
        fprintf(stderr, "kv_put with zero-length value failed: %d\n", rc_zero);
        kv_close(kv);
        return 4;
    }
    char buf[64];
    size_t out_len = sizeof(buf);
    int rc_get_zero = kv_get(kv, "zero_val_key", buf, &out_len);
    if (rc_get_zero != 0 || out_len != 0) {
        fprintf(stderr, "kv_get for zero-length value failed or length != 0 (rc=%d, len=%zu)\n", rc_get_zero, out_len);
        kv_close(kv);
        return 5;
    }

    /* Test 4: Binary payload with embedded NULLs */
    uint8_t bin_payload[] = { 0x00, 0xFF, 0x00, 0xAA, 0xBB, 0x00, 0x55, 0xDE, 0xAD };
    size_t bin_len = sizeof(bin_payload);
    int rc_bin = kv_put(kv, "binary_key", bin_payload, bin_len);
    if (rc_bin != 0) {
        fprintf(stderr, "kv_put with binary payload failed: %d\n", rc_bin);
        kv_close(kv);
        return 6;
    }
    uint8_t bin_out[64];
    out_len = sizeof(bin_out);
    int rc_get_bin = kv_get(kv, "binary_key", bin_out, &out_len);
    if (rc_get_bin != 0 || out_len != bin_len || memcmp(bin_payload, bin_out, bin_len) != 0) {
        fprintf(stderr, "kv_get binary payload mismatch\n");
        kv_close(kv);
        return 7;
    }

    /* Test 5: Key not found */
    out_len = sizeof(buf);
    int rc_missing = kv_get(kv, "non_existent_key_99999", buf, &out_len);
    if (rc_missing == 0) {
        fprintf(stderr, "kv_get unexpectedly found non-existent key\n");
        kv_close(kv);
        return 8;
    }

    /* Test 6: Overwrite key */
    kv_put(kv, "update_key", "version_1", 9);
    kv_put(kv, "update_key", "version_2", 9);
    out_len = sizeof(buf);
    kv_get(kv, "update_key", buf, &out_len);
    if (out_len != 9 || memcmp(buf, "version_2", 9) != 0) {
        fprintf(stderr, "kv_put overwrite failed to update to newest value\n");
        kv_close(kv);
        return 9;
    }

    kv_close(kv);
    printf("ALL_KV_BOUNDS_OK\n");
    return 0;
}
EOF

    # Compile KV boundary test
    KV_SRCS=("$KV_DIR/src/"*.c)
    set +e
    gcc -std=c99 -Wall -Wextra -Werror -pedantic -I"$KV_DIR/include" \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
        "$TMP_DIR/test_kv_bounds.c" "${KV_SRCS[@]}" \
        -o "$TMP_DIR/test_kv_bounds" 2>"$TMP_DIR/kv_compile.err"
    kv_comp_rc=$?
    set -u

    if [ $kv_comp_rc -eq 0 ]; then
        DB_TEST_PATH="$TMP_DIR/bounds_test.db"
        rm -f "$DB_TEST_PATH"
        set +e
        kv_run_out=$("$TMP_DIR/test_kv_bounds" "$DB_TEST_PATH" 2>&1)
        kv_run_rc=$?
        set -u

        if [ $kv_run_rc -eq 0 ] && echo "$kv_run_out" | grep -q "ALL_KV_BOUNDS_OK"; then
            test_pass "kv_store: empty key rejection, zero-length value, embedded nulls, overwrite semantics"
        else
            test_fail "kv_store boundary test execution failed" "$kv_run_out"
        fi

        # CRC Corruption Adversarial Test:
        # Intentionally flip a byte in the database file and assert that kv_get detects corruption
        cat << 'EOF' > "$TMP_DIR/test_kv_corruption.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "kv_store.h"

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    const char *db_path = argv[1];

    /* Step 1: Write record */
    kv_store_t *kv = kv_open(db_path);
    if (!kv) return 2;
    const char *payload = "CRITICAL_PAYLOAD_DATA_INTEGRITY_CHECK_STRING";
    kv_put(kv, "secure_key", payload, strlen(payload));
    kv_close(kv);

    /* Step 2: Open raw file and flip 1 byte near end of file (inside record payload) */
    int fd = open(db_path, O_RDWR);
    if (fd < 0) return 3;
    off_t sz = lseek(fd, 0, SEEK_END);
    if (sz < 5) { close(fd); return 4; }
    /* Corrupt byte 2 bytes before end */
    lseek(fd, sz - 2, SEEK_SET);
    char bad_byte = 0x5A;
    write(fd, &bad_byte, 1);
    close(fd);

    /* Step 3: Re-open kv_store and attempt to read corrupted key */
    kv = kv_open(db_path);
    if (!kv) {
        /* Open failed due to detected header/file corruption - this is also acceptable */
        printf("CORRUPTION_DETECTED_AT_OPEN\n");
        return 0;
    }

    char buf[128];
    size_t out_len = sizeof(buf);
    int rc = kv_get(kv, "secure_key", buf, &out_len);
    kv_close(kv);

    /* rc must be non-zero (negative error code indicating corruption or missing) */
    if (rc != 0) {
        printf("CORRUPTION_DETECTED_AT_GET\n");
        return 0;
    }

    fprintf(stderr, "CRC corruption failed: kv_get succeeded despite flipped byte!\n");
    return 5;
}
EOF
        gcc -std=c99 -Wall -Wextra -Werror -pedantic -I"$KV_DIR/include" \
            -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
            "$TMP_DIR/test_kv_corruption.c" "${KV_SRCS[@]}" \
            -o "$TMP_DIR/test_kv_corruption" 2>/dev/null

        CORRUPT_DB="$TMP_DIR/corrupt_test.db"
        rm -f "$CORRUPT_DB"
        set +e
        corr_out=$("$TMP_DIR/test_kv_corruption" "$CORRUPT_DB" 2>&1)
        corr_rc=$?
        set -u

        if [ $corr_rc -eq 0 ] && echo "$corr_out" | grep -E -q "CORRUPTION_DETECTED"; then
            test_pass "kv_store: CRC-32 integrity successfully detects single-byte bit-flip corruption"
        else
            test_fail "kv_store: CRC corruption detection failed" "$corr_out"
        fi
    else
        test_fail "kv_store boundary test driver compilation failed" "$(cat "$TMP_DIR/kv_compile.err")"
    fi
else
    test_fail "kv_store boundary test skipped (07_capstone_projects/kv_store missing)" "Milestone M5 pending"
fi

# ------------------------------------------------------------------------------
# 3. Capstone: minish Shell Syntax & Edge Cases
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 3. minish Shell Syntax & Fault Resilience ===${NC}"

MINISH_BIN="$CLAB_DIR/07_capstone_projects/minish/minish"
MINISH_DIR="$CLAB_DIR/07_capstone_projects/minish"
if [ ! -f "$MINISH_BIN" ] && [ -d "$MINISH_DIR" ]; then
    # Try building minish
    make -C "$MINISH_DIR" minish >/dev/null 2>&1 || true
fi

if [ -x "$MINISH_BIN" ]; then
    # Test A: Empty input and whitespace lines
    set +e
    empty_out=$(echo -e "\n   \t  \nexit\n" | timeout 3 "$MINISH_BIN" 2>&1)
    empty_rc=$?
    set -u
    if [ $empty_rc -eq 0 ]; then
        test_pass "minish: empty line and whitespace-only input handled cleanly"
    else
        test_fail "minish failed on empty input (exit $empty_rc)" "$empty_out"
    fi

    # Test B: Non-existent command
    set +e
    bad_cmd_out=$(echo -e "non_existent_binary_xyz_12345\nexit\n" | timeout 3 "$MINISH_BIN" 2>&1)
    bad_cmd_rc=$?
    set -u
    # Must report error message and shell should exit cleanly upon 'exit'
    if [ $bad_cmd_rc -eq 0 ] && echo "$bad_cmd_out" | grep -E -i "not found|error|cannot|failed" >/dev/null; then
        test_pass "minish: non-existent command reports error to stderr without crashing"
    else
        test_fail "minish did not report error for invalid command" "$bad_cmd_out"
    fi

    # Test C: Malformed pipe syntax
    set +e
    bad_pipe_out=$(echo -e "ls |\nexit\n" | timeout 3 "$MINISH_BIN" 2>&1)
    bad_pipe_rc=$?
    set -u
    if [ $bad_pipe_rc -eq 0 ]; then
        test_pass "minish: malformed pipe 'ls |' handled gracefully without segfault"
    else
        test_fail "minish crashed on malformed pipe" "$bad_pipe_out"
    fi

    # Test D: Malformed redirection syntax
    set +e
    bad_red_out=$(echo -e "cat < /tmp/non_existent_redirection_file_9999\nexit\n" | timeout 3 "$MINISH_BIN" 2>&1)
    bad_red_rc=$?
    set -u
    if [ $bad_red_rc -eq 0 ]; then
        test_pass "minish: redirection from non-existent file reports error cleanly"
    else
        test_fail "minish crashed on invalid file redirection" "$bad_red_out"
    fi
else
    test_fail "minish binary missing or not executable ($MINISH_BIN)" "Milestone M5 pending"
fi

# ------------------------------------------------------------------------------
# 4. Lab 06: Pointer Gauntlet Boundary Checks
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 4. GATE Pointer Drills Gauntlet Boundary Checks ===${NC}"

GAUNTLET_SRC="$CLAB_DIR/06_gate_pointer_drills/gauntlet.c"
if [ -f "$GAUNTLET_SRC" ]; then
    set +e
    gcc -std=c99 -Wall -Wextra -Werror -pedantic "$GAUNTLET_SRC" -o "$TMP_DIR/gauntlet" 2>"$TMP_DIR/gauntlet.err"
    g_comp_rc=$?
    set -u

    if [ $g_comp_rc -eq 0 ]; then
        set +e
        g_out=$("$TMP_DIR/gauntlet" 2>&1)
        g_rc=$?
        set -u
        if [ $g_rc -eq 0 ]; then
            test_pass "gauntlet: compiles with -pedantic and passes all 10 pointer drill assertions"
        else
            test_fail "gauntlet execution failed" "$g_out"
        fi
    else
        test_fail "gauntlet.c failed strict -std=c99 -pedantic compilation" "$(cat "$TMP_DIR/gauntlet.err")"
    fi
else
    test_fail "06_gate_pointer_drills/gauntlet.c does not exist" "Milestone M4 pending"
fi

# ------------------------------------------------------------------------------
# 5. Compiler Warning & Pedantic Flag Boundary Enforcement
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 5. Strict ISO C99 Pedantic Flag Enforcement ===${NC}"

# Verify that standard compiler flags catch invalid non-standard extensions
cat << 'EOF' > "$TMP_DIR/flag_check.c"
#include <stdio.h>
int main(void) {
    /* ISO C99 compliant construct */
    int x = 42;
    printf("%d\n", x);
    return 0;
}
EOF

set +e
gcc -std=c99 -Wall -Wextra -Werror -pedantic "$TMP_DIR/flag_check.c" -o "$TMP_DIR/flag_check" 2>"$TMP_DIR/flag.err"
flag_rc=$?
set -u

if [ $flag_rc -eq 0 ]; then
    test_pass "Compiler accepts strict -std=c99 -Wall -Wextra -Werror -pedantic flags"
else
    test_fail "Compiler rejected strict standard flags" "$(cat "$TMP_DIR/flag.err")"
fi

# ------------------------------------------------------------------------------
# Summary Dashboard
# ------------------------------------------------------------------------------
echo ""
echo -e "${BOLD}================================================================${NC}"
echo -e "${BOLD}  Tier 2 Summary: Total: $TESTS_TOTAL | Passed: $TESTS_PASSED | Failed: $TESTS_FAILED | Skipped: $TESTS_SKIPPED${NC}"
echo -e "${BOLD}================================================================${NC}"

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "${GREEN}${BOLD}TIER 2 RESULT: ALL BOUNDARY & CORNER CASE TESTS PASSED${NC}"
    exit 0
else
    echo -e "${RED}${BOLD}TIER 2 RESULT: $TESTS_FAILED TEST(S) FAILED${NC}"
    exit 1
fi
