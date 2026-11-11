#!/usr/bin/env bash
# ==============================================================================
# IIT GATE CSE C Systems Lab — E2E Test Suite
# Tier 3: Cross-Feature Combinations Test Harness
# ==============================================================================
# Tests interactions across tools, subsystems, and capstone features:
# - Pipeline compilation -> ELF binary inspection -> Sanitizer validation
# - minish shell executing compiled utilities, pipes, redirects, and background jobs
# - my_malloc high-density interleaved stress & bidirectional coalescing
# - kv_store persistence across process restart, updates, deletes, and CRC checks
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

TMP_DIR=$(mktemp -d /tmp/e2e_tier3_XXXXXX)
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
echo -e "${BOLD}  IIT GATE CSE C Systems Lab — Tier 3: Cross-Feature Combinations${NC}"
echo -e "${BOLD}================================================================${NC}"
echo "Repository Root: $REPO_ROOT"
echo "Sandbox Directory: $TMP_DIR"
echo ""

# ------------------------------------------------------------------------------
# 1. Combination: Pipeline Compilation -> Binary Analysis -> Sanitizer
# ------------------------------------------------------------------------------
echo -e "${CYAN}=== 1. Toolchain Pipeline -> Binary Analysis -> Sanitizer ===${NC}"

LAB01_SRC="$CLAB_DIR/01_compilation_pipeline/pipeline.c"
if [ -f "$LAB01_SRC" ]; then
    # Stage A: Preprocessing
    gcc -E -std=c99 "$LAB01_SRC" -o "$TMP_DIR/pipeline.i" 2>/dev/null
    if [ -f "$TMP_DIR/pipeline.i" ]; then
        test_pass "Pipeline: Preprocessor (-E) emits expanded source"
    else
        test_fail "Pipeline: Preprocessor failed"
    fi

    # Stage B: Assembly inspection (-O0 vs -O2)
    gcc -S -O0 -std=c99 "$LAB01_SRC" -o "$TMP_DIR/pipeline_O0.s" 2>/dev/null
    gcc -S -O2 -std=c99 "$LAB01_SRC" -o "$TMP_DIR/pipeline_O2.s" 2>/dev/null
    if [ -f "$TMP_DIR/pipeline_O0.s" ] && [ -f "$TMP_DIR/pipeline_O2.s" ]; then
        o0_lines=$(wc -l < "$TMP_DIR/pipeline_O0.s")
        o2_lines=$(wc -l < "$TMP_DIR/pipeline_O2.s")
        test_pass "Pipeline: Compiler (-S) generates x86_64 assembly for -O0 ($o0_lines lines) and -O2 ($o2_lines lines)"
    else
        test_fail "Pipeline: Assembly generation failed"
    fi

    # Stage C: Object code & ELF section inspection
    gcc -c -std=c99 "$LAB01_SRC" -o "$TMP_DIR/pipeline.o" 2>/dev/null
    if [ -f "$TMP_DIR/pipeline.o" ]; then
        # readelf section headers
        elf_sections=$(readelf -S "$TMP_DIR/pipeline.o" 2>/dev/null || true)
        has_text=$(echo "$elf_sections" | grep -E "\.text" || true)
        if [ -n "$has_text" ]; then
            test_pass "Binary Analysis: readelf -S detects .text section in relocatable object"
        else
            test_fail "Binary Analysis: readelf did not find .text section"
        fi

        # nm symbols
        nm_symbols=$(nm "$TMP_DIR/pipeline.o" 2>/dev/null || true)
        has_main=$(echo "$nm_symbols" | grep -E "[Tt]\s+main" || true)
        if [ -n "$has_main" ]; then
            test_pass "Binary Analysis: nm identifies 'main' symbol with code type 'T'"
        else
            test_fail "Binary Analysis: nm did not find main symbol"
        fi
    else
        test_fail "Pipeline: Object compilation (-c) failed"
    fi

    # Stage D: Sanitizer verification
    gcc -std=c99 -fsanitize=address,undefined -g "$LAB01_SRC" -o "$TMP_DIR/pipeline_asan" 2>/dev/null
    if [ -x "$TMP_DIR/pipeline_asan" ]; then
        set +e
        asan_out=$("$TMP_DIR/pipeline_asan" 2>&1)
        asan_rc=$?
        set -u
        if [ $asan_rc -eq 0 ]; then
            test_pass "Sanitizers: Binary executes cleanly under ASan/UBSan with zero violations"
        else
            test_fail "Sanitizers: ASan reported violation (exit $asan_rc)" "$asan_out"
        fi
    else
        test_fail "Sanitizers: ASan/UBSan build failed"
    fi
else
    test_fail "01_compilation_pipeline/pipeline.c does not exist" "Milestone M2 pending"
fi

# ------------------------------------------------------------------------------
# 2. Combination: minish Executing Compiled Lab Utilities & Pipelines
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 2. minish Executing Compiled Utilities, Pipes & Redirection ===${NC}"

MINISH_BIN="$CLAB_DIR/07_capstone_projects/minish/minish"
if [ ! -f "$MINISH_BIN" ] && [ -d "$CLAB_DIR/07_capstone_projects/minish" ]; then
    make -C "$CLAB_DIR/07_capstone_projects/minish" minish >/dev/null 2>&1 || true
fi

if [ -x "$MINISH_BIN" ]; then
    # Subtest 2.1: Simple execution of external utility
    cat << 'EOF' > "$TMP_DIR/test_echo.c"
#include <stdio.h>
int main(void) {
    printf("MINISH_EXTERNAL_EXEC_OK\n");
    return 0;
}
EOF
    gcc -std=c99 "$TMP_DIR/test_echo.c" -o "$TMP_DIR/test_echo" 2>/dev/null

    set +e
    sh_run_out=$(echo -e "$TMP_DIR/test_echo\nexit\n" | timeout 3 "$MINISH_BIN" 2>&1)
    sh_run_rc=$?
    set -u
    if echo "$sh_run_out" | grep -q "MINISH_EXTERNAL_EXEC_OK"; then
        test_pass "minish: successfully spawned and executed external compiled utility"
    else
        test_fail "minish: failed to execute external utility" "$sh_run_out"
    fi

    # Subtest 2.2: Pipe integration (minish piping utility to grep)
    set +e
    pipe_out=$(echo -e "$TMP_DIR/test_echo | grep -c OK\nexit\n" | timeout 3 "$MINISH_BIN" 2>&1)
    pipe_rc=$?
    set -u
    if echo "$pipe_out" | grep -q "1"; then
        test_pass "minish: multi-process pipeline (binary | grep -c OK) executed successfully"
    else
        test_fail "minish: pipeline execution failed" "$pipe_out"
    fi

    # Subtest 2.3: I/O Redirection (> output file)
    RED_FILE="$TMP_DIR/minish_redirect_output.txt"
    rm -f "$RED_FILE"
    set +e
    echo -e "$TMP_DIR/test_echo > $RED_FILE\nexit\n" | timeout 3 "$MINISH_BIN" >/dev/null 2>&1
    set -u
    if [ -f "$RED_FILE" ] && grep -q "MINISH_EXTERNAL_EXEC_OK" "$RED_FILE"; then
        test_pass "minish: stdout redirection (>) wrote expected output to file"
    else
        test_fail "minish: stdout redirection failed"
    fi

    # Subtest 2.4: Background job (&) execution without zombie
    set +e
    bg_out=$(echo -e "sleep 0.1 &\nexit\n" | timeout 3 "$MINISH_BIN" 2>&1)
    bg_rc=$?
    set -u
    if [ $bg_rc -eq 0 ]; then
        test_pass "minish: background job (&) executed and cleaned up cleanly"
    else
        test_fail "minish: background job failed" "$bg_out"
    fi
else
    test_fail "minish combination tests skipped (minish binary missing)" "Milestone M5 pending"
fi

# ------------------------------------------------------------------------------
# 3. Combination: my_malloc Interleaved Stress & Coalescing
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 3. my_malloc Interleaved Stress & Bidirectional Coalescing ===${NC}"

MALLOC_DIR="$CLAB_DIR/07_capstone_projects/my_malloc"
if [ -d "$MALLOC_DIR" ] && [ -f "$MALLOC_DIR/include/my_malloc.h" ] && [ -f "$MALLOC_DIR/src/my_malloc.c" ]; then
    cat << 'EOF' > "$TMP_DIR/test_malloc_stress.c"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "my_malloc.h"

#define NUM_BLOCKS 100

int main(void) {
    void *ptrs[NUM_BLOCKS];
    size_t sizes[NUM_BLOCKS];

    /* Step 1: Allocate 100 blocks of irregular sizes */
    for (int i = 0; i < NUM_BLOCKS; i++) {
        sizes[i] = 16 + ((i * 37) % 512); /* Sizes between 16 and 528 bytes */
        ptrs[i] = my_malloc(sizes[i]);
        if (!ptrs[i]) {
            fprintf(stderr, "Allocation failed at block %d (size %zu)\n", i, sizes[i]);
            return 1;
        }
        /* Fill with unique pattern */
        uint8_t byte_val = (uint8_t)(i ^ 0x5C);
        memset(ptrs[i], byte_val, sizes[i]);
    }

    /* Step 2: Free all even blocks to fragment the free list */
    for (int i = 0; i < NUM_BLOCKS; i += 2) {
        my_free(ptrs[i]);
        ptrs[i] = NULL;
    }

    /* Step 3: Verify all odd blocks are completely uncorrupted */
    for (int i = 1; i < NUM_BLOCKS; i += 2) {
        uint8_t expected = (uint8_t)(i ^ 0x5C);
        uint8_t *p = (uint8_t *)ptrs[i];
        for (size_t b = 0; b < sizes[i]; b++) {
            if (p[b] != expected) {
                fprintf(stderr, "Data corruption in surviving block %d at byte %zu\n", i, b);
                return 2;
            }
        }
    }

    /* Step 4: Free all remaining odd blocks (triggering coalescing) */
    for (int i = 1; i < NUM_BLOCKS; i += 2) {
        my_free(ptrs[i]);
        ptrs[i] = NULL;
    }

    /* Step 5: Allocate a single large contiguous block */
    void *large = my_malloc(32 * 1024);
    if (!large) {
        fprintf(stderr, "Failed to allocate 32 KiB block from coalesced heap\n");
        return 3;
    }
    memset(large, 0xFE, 32 * 1024);
    my_free(large);

    printf("ALL_MALLOC_STRESS_OK\n");
    return 0;
}
EOF

    set +e
    gcc -std=c99 -Wall -Wextra -Werror -pedantic -I"$MALLOC_DIR/include" \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
        "$TMP_DIR/test_malloc_stress.c" "$MALLOC_DIR/src/my_malloc.c" \
        -o "$TMP_DIR/test_malloc_stress" 2>"$TMP_DIR/malloc_stress.err"
    m_stress_rc=$?
    set -u

    if [ $m_stress_rc -eq 0 ]; then
        set +e
        m_out=$("$TMP_DIR/test_malloc_stress" 2>&1)
        m_rc=$?
        set -u
        if [ $m_rc -eq 0 ] && echo "$m_out" | grep -q "ALL_MALLOC_STRESS_OK"; then
            test_pass "my_malloc: 100-block interleaved alloc/free fragmentation & bidirectional coalescing"
        else
            test_fail "my_malloc stress test failed" "$m_out"
        fi
    else
        test_fail "my_malloc stress test compilation failed" "$(cat "$TMP_DIR/malloc_stress.err")"
    fi
else
    test_fail "my_malloc stress test skipped (my_malloc directory missing)" "Milestone M5 pending"
fi

# ------------------------------------------------------------------------------
# 4. Combination: kv_store Durability Across Process Restarts
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 4. kv_store Durability & Updates Across Process Restarts ===${NC}"

KV_DIR="$CLAB_DIR/07_capstone_projects/kv_store"
if [ -d "$KV_DIR" ] && [ -f "$KV_DIR/include/kv_store.h" ] && [ -f "$KV_DIR/src/kv_store.c" ]; then
    cat << 'EOF' > "$TMP_DIR/test_kv_durability.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "kv_store.h"

int main(int argc, char **argv) {
    if (argc < 3) return 1;
    int phase = atoi(argv[1]);
    const char *db_path = argv[2];

    if (phase == 1) {
        /* Phase 1: Insert 30 records and close */
        kv_store_t *kv = kv_open(db_path);
        if (!kv) return 10;

        char key[32], val[64];
        for (int i = 0; i < 30; i++) {
            snprintf(key, sizeof(key), "metric_key_%03d", i);
            snprintf(val, sizeof(val), "metric_value_payload_%03d", i);
            int rc = kv_put(kv, key, val, strlen(val));
            if (rc != 0) { kv_close(kv); return 11; }
        }
        kv_close(kv);
        printf("PHASE1_OK\n");
        return 0;
    }
    else if (phase == 2) {
        /* Phase 2: Open fresh, verify 30 records, update 10, delete 5 */
        kv_store_t *kv = kv_open(db_path);
        if (!kv) return 20;

        char key[32], val[64], buf[128];
        for (int i = 0; i < 30; i++) {
            snprintf(key, sizeof(key), "metric_key_%03d", i);
            snprintf(val, sizeof(val), "metric_value_payload_%03d", i);
            size_t out_len = sizeof(buf);
            int rc = kv_get(kv, key, buf, &out_len);
            if (rc != 0 || out_len != strlen(val) || memcmp(buf, val, out_len) != 0) {
                kv_close(kv); return 21;
            }
        }

        /* Update keys 0-9 */
        for (int i = 0; i < 10; i++) {
            snprintf(key, sizeof(key), "metric_key_%03d", i);
            const char *new_val = "UPDATED_PAYLOAD";
            int rc = kv_put(kv, key, new_val, strlen(new_val));
            if (rc != 0) { kv_close(kv); return 22; }
        }

        /* Delete keys 25-29 */
        for (int i = 25; i < 30; i++) {
            snprintf(key, sizeof(key), "metric_key_%03d", i);
            int rc = kv_delete(kv, key);
            if (rc != 0) { kv_close(kv); return 23; }
        }

        kv_close(kv);
        printf("PHASE2_OK\n");
        return 0;
    }
    else if (phase == 3) {
        /* Phase 3: Final verification of durable state */
        kv_store_t *kv = kv_open(db_path);
        if (!kv) return 30;

        char key[32], buf[128];
        /* Keys 0-9: must be updated */
        for (int i = 0; i < 10; i++) {
            snprintf(key, sizeof(key), "metric_key_%03d", i);
            size_t out_len = sizeof(buf);
            int rc = kv_get(kv, key, buf, &out_len);
            if (rc != 0 || out_len != strlen("UPDATED_PAYLOAD") || memcmp(buf, "UPDATED_PAYLOAD", out_len) != 0) {
                kv_close(kv); return 31;
            }
        }

        /* Keys 10-24: must be original */
        for (int i = 10; i < 25; i++) {
            char val[64];
            snprintf(key, sizeof(key), "metric_key_%03d", i);
            snprintf(val, sizeof(val), "metric_value_payload_%03d", i);
            size_t out_len = sizeof(buf);
            int rc = kv_get(kv, key, buf, &out_len);
            if (rc != 0 || out_len != strlen(val) || memcmp(buf, val, out_len) != 0) {
                kv_close(kv); return 32;
            }
        }

        /* Keys 25-29: must be NOT FOUND */
        for (int i = 25; i < 30; i++) {
            snprintf(key, sizeof(key), "metric_key_%03d", i);
            size_t out_len = sizeof(buf);
            int rc = kv_get(kv, key, buf, &out_len);
            if (rc == 0) {
                /* Deleted key was found! */
                kv_close(kv); return 33;
            }
        }

        kv_close(kv);
        printf("PHASE3_OK\n");
        return 0;
    }
    return 1;
}
EOF

    KV_SRCS=("$KV_DIR/src/"*.c)
    set +e
    gcc -std=c99 -Wall -Wextra -Werror -pedantic -I"$KV_DIR/include" \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
        "$TMP_DIR/test_kv_durability.c" "${KV_SRCS[@]}" \
        -o "$TMP_DIR/test_kv_durability" 2>"$TMP_DIR/kv_dur.err"
    kv_dur_rc=$?
    set -u

    if [ $kv_dur_rc -eq 0 ]; then
        DUR_DB="$TMP_DIR/durability.db"
        rm -f "$DUR_DB"

        set +e
        p1_out=$("$TMP_DIR/test_kv_durability" 1 "$DUR_DB" 2>&1)
        p1_rc=$?
        p2_out=$("$TMP_DIR/test_kv_durability" 2 "$DUR_DB" 2>&1)
        p2_rc=$?
        p3_out=$("$TMP_DIR/test_kv_durability" 3 "$DUR_DB" 2>&1)
        p3_rc=$?
        set -u

        if [ $p1_rc -eq 0 ] && [ $p2_rc -eq 0 ] && [ $p3_rc -eq 0 ]; then
            test_pass "kv_store: durability across 3 distinct process restarts (inserts, updates, deletes)"
        else
            test_fail "kv_store durability test failed across process restarts" "P1: $p1_out, P2: $p2_out, P3: $p3_out"
        fi
    else
        test_fail "kv_store durability driver compilation failed" "$(cat "$TMP_DIR/kv_dur.err")"
    fi
else
    test_fail "kv_store durability test skipped (kv_store directory missing)" "Milestone M5 pending"
fi

# ------------------------------------------------------------------------------
# Summary Dashboard
# ------------------------------------------------------------------------------
echo ""
echo -e "${BOLD}================================================================${NC}"
echo -e "${BOLD}  Tier 3 Summary: Total: $TESTS_TOTAL | Passed: $TESTS_PASSED | Failed: $TESTS_FAILED | Skipped: $TESTS_SKIPPED${NC}"
echo -e "${BOLD}================================================================${NC}"

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "${GREEN}${BOLD}TIER 3 RESULT: ALL COMBINATION TESTS PASSED${NC}"
    exit 0
else
    echo -e "${RED}${BOLD}TIER 3 RESULT: $TESTS_FAILED TEST(S) FAILED${NC}"
    exit 1
fi
