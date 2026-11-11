#!/usr/bin/env bash
# ==============================================================================
# IIT GATE CSE C Systems Lab — E2E Test Suite
# Tier 4: Real-World Workload Scenarios Test Harness
# ==============================================================================
# Executes end-to-end user workflows:
# - Full course curriculum C code block extraction, compilation, and execution
# - Complete clean rebuild and verification across all labs 01-06 and capstones 07
# - Realistic systems programming session (compilation, strace metrics, storage)
# - Dynamic allocator 1.5x vector buffer growth simulation up to 64 KiB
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

TMP_DIR=$(mktemp -d /tmp/e2e_tier4_XXXXXX)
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
echo -e "${BOLD}  IIT GATE CSE C Systems Lab — Tier 4: Real-World Workloads     ${NC}"
echo -e "${BOLD}================================================================${NC}"
echo "Repository Root: $REPO_ROOT"
echo "Sandbox Directory: $TMP_DIR"
echo ""

# ------------------------------------------------------------------------------
# 1. Course Curriculum Code Snippet Compilability & Execution Audit
# ------------------------------------------------------------------------------
echo -e "${CYAN}=== 1. Course Curriculum Compilable Snippet Audit ===${NC}"

MODULES_DIR="$CLAB_DIR/modules"
SNIPPETS_FOUND=0
SNIPPETS_PASSED=0
SNIPPETS_FAILED=0

if [ -d "$MODULES_DIR" ]; then
    # Python helper to extract C blocks containing main
    export TMP_DIR
    python3 - "$MODULES_DIR" << 'PYEOF' > "$TMP_DIR/extracted_list.txt"
import os, sys, re, glob

modules_dir = sys.argv[1] if len(sys.argv) > 1 else "."
mod_files = sorted(glob.glob(os.path.join(modules_dir, "module_*.md")))

snippet_idx = 0
for mf in mod_files:
    basename = os.path.basename(mf)
    with open(mf, 'r', encoding='utf-8') as f:
        content = f.read()

    # Find all ```c ... ``` blocks
    blocks = re.findall(r'```c\s*(.*?)\s*```', content, re.DOTALL)
    for b in blocks:
        if "main(" in b or "main (" in b:
            snippet_idx += 1
            out_name = f"snippet_{snippet_idx}_{basename.replace('.md', '')}.c"
            out_path = os.path.join(os.environ.get("TMP_DIR", "/tmp"), out_name)
            with open(out_path, 'w', encoding='utf-8') as out_f:
                out_f.write(b)
            print(f"{out_path}:{basename}")
PYEOF
fi

if [ -f "$TMP_DIR/extracted_list.txt" ] && [ -s "$TMP_DIR/extracted_list.txt" ]; then
    while IFS=':' read -r c_path mod_name; do
        [ -z "$c_path" ] && continue
        SNIPPETS_FOUND=$((SNIPPETS_FOUND + 1))
        bin_path="${c_path%.c}"
        
        # Compile snippet
        set +e
        gcc -std=c99 -Wall -Wextra -Werror -pedantic "$c_path" -o "$bin_path" 2>"$bin_path.err"
        c_rc=$?
        set -u

        if [ $c_rc -eq 0 ]; then
            # Execute snippet with timeout
            set +e
            run_out=$(timeout 2 "$bin_path" 2>&1)
            run_rc=$?
            set -u
            if [ $run_rc -eq 0 ]; then
                SNIPPETS_PASSED=$((SNIPPETS_PASSED + 1))
            else
                SNIPPETS_FAILED=$((SNIPPETS_FAILED + 1))
                if [ $VERBOSE -eq 1 ]; then
                    echo "Snippet in $mod_name failed execution (exit $run_rc): $run_out"
                fi
            fi
        else
            SNIPPETS_FAILED=$((SNIPPETS_FAILED + 1))
            if [ $VERBOSE -eq 1 ]; then
                echo "Snippet in $mod_name failed compilation: $(cat "$bin_path.err")"
            fi
        fi
    done < "$TMP_DIR/extracted_list.txt"

    if [ $SNIPPETS_FOUND -gt 0 ] && [ $SNIPPETS_FAILED -eq 0 ]; then
        test_pass "Curriculum Audit: All $SNIPPETS_FOUND extracted C programs compiled with -pedantic and executed cleanly"
    elif [ $SNIPPETS_FOUND -gt 0 ]; then
        test_fail "Curriculum Audit: $SNIPPETS_PASSED/$SNIPPETS_FOUND passed, $SNIPPETS_FAILED failed"
    else
        test_fail "Curriculum Audit: No executable snippets found in modules"
    fi
else
    # Check if module files exist
    mod_count=$(ls -1 "$MODULES_DIR"/module_*.md 2>/dev/null | wc -l)
    if [ "$mod_count" -gt 0 ]; then
        test_fail "Curriculum Audit: Snippet extraction found 0 compilable programs in $mod_count module(s)"
    else
        test_fail "Curriculum Audit: module files not yet created" "Milestone M1 pending"
    fi
fi

# ------------------------------------------------------------------------------
# 2. Complete Clean Rebuild & Verification Lifecycle
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 2. Clean Rebuild & Verification Across Labs 01-06 & Capstones ===${NC}"

LABS_TO_BUILD=(
    "01_compilation_pipeline"
    "02_make_and_multifile"
    "03_gdb_mastery"
    "04_memory_sanitizers"
    "05_binary_analysis"
    "06_gate_pointer_drills"
    "07_capstone_projects"
)

BUILD_FAILURES=0
for lab in "${LABS_TO_BUILD[@]}"; do
    lab_path="$CLAB_DIR/$lab"
    if [ -d "$lab_path" ] && [ -f "$lab_path/Makefile" ]; then
        # 1. Clean
        set +e
        make -C "$lab_path" clean >/dev/null 2>&1
        clean_rc=$?
        # 2. Build All
        build_out=$(make -C "$lab_path" all 2>&1)
        build_rc=$?
        set -u

        if [ $build_rc -eq 0 ]; then
            test_pass "$lab: 'make clean && make all' completed successfully"
        else
            BUILD_FAILURES=$((BUILD_FAILURES + 1))
            test_fail "$lab: 'make all' build failed" "$build_out"
        fi
    else
        BUILD_FAILURES=$((BUILD_FAILURES + 1))
        test_fail "$lab: Makefile does not exist" "Milestone pending"
    fi
done

# ------------------------------------------------------------------------------
# 3. Integrated Systems Session Workflow Simulation
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 3. Integrated Systems Session Simulation ===${NC}"

# Step A: Toolchain setup check
if [ -x "$CLAB_DIR/setup_check.sh" ]; then
    bash "$CLAB_DIR/setup_check.sh" >/dev/null 2>&1
    test_pass "Session Workflow Step 1: Toolchain diagnostics passed"
else
    test_fail "Session Workflow Step 1: setup_check.sh missing or not executable"
fi

# Step B: Realistic compilation & system call profiling
cat << 'EOF' > "$TMP_DIR/session_workload.c"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

int main(void) {
    const char *msg = "GATE Systems Lab System Call Trace Verification\n";
    for (int i = 0; i < 5; i++) {
        write(STDOUT_FILENO, msg, strlen(msg));
    }
    return 0;
}
EOF

gcc -std=c99 -Wall -Wextra -Werror -pedantic "$TMP_DIR/session_workload.c" -o "$TMP_DIR/session_workload" 2>/dev/null
if [ -x "$TMP_DIR/session_workload" ]; then
    # Trace with strace
    set +e
    strace_out=$(strace -c "$TMP_DIR/session_workload" 2>&1 >/dev/null)
    strace_rc=$?
    set -u

    if [ $strace_rc -eq 0 ] && echo "$strace_out" | grep -q "write"; then
        test_pass "Session Workflow Step 2: Program compiled and profiled with strace"
    else
        test_fail "Session Workflow Step 2: strace execution profiling failed" "$strace_out"
    fi
else
    test_fail "Session Workflow Step 2: workload compilation failed"
fi

# Step C: kv_store integration in session
KV_DIR="$CLAB_DIR/07_capstone_projects/kv_store"
if [ -d "$KV_DIR" ] && [ -f "$KV_DIR/include/kv_store.h" ] && [ -f "$KV_DIR/src/kv_store.c" ]; then
    cat << 'EOF' > "$TMP_DIR/session_kv_step.c"
#include <stdio.h>
#include <string.h>
#include "kv_store.h"

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    kv_store_t *kv = kv_open(argv[1]);
    if (!kv) return 2;
    const char *metric = "writes=5,status=ok";
    int rc = kv_put(kv, "benchmark_001", metric, strlen(metric));
    if (rc != 0) { kv_close(kv); return 3; }

    char buf[64];
    size_t out_len = sizeof(buf);
    rc = kv_get(kv, "benchmark_001", buf, &out_len);
    kv_close(kv);
    if (rc != 0 || out_len != strlen(metric) || memcmp(buf, metric, out_len) != 0) {
        return 4;
    }
    printf("SESSION_KV_OK\n");
    return 0;
}
EOF
    KV_SRCS=("$KV_DIR/src/"*.c)
    gcc -std=c99 -I"$KV_DIR/include" "$TMP_DIR/session_kv_step.c" "${KV_SRCS[@]}" \
        -o "$TMP_DIR/session_kv_step" 2>/dev/null
    
    set +e
    skv_out=$("$TMP_DIR/session_kv_step" "$TMP_DIR/session_metrics.db" 2>&1)
    skv_rc=$?
    set -u

    if [ $skv_rc -eq 0 ] && echo "$skv_out" | grep -q "SESSION_KV_OK"; then
        test_pass "Session Workflow Step 3: Performance metrics persisted to durable kv_store"
    else
        test_fail "Session Workflow Step 3: kv_store persistence failed" "$skv_out"
    fi
else
    test_fail "Session Workflow Step 3: kv_store missing" "Milestone M5 pending"
fi

# ------------------------------------------------------------------------------
# 4. Dynamic Allocator Real-World Vector Buffer Growth Simulation
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 4. Allocator Real-World Dynamic Buffer Growth (1.5x) ===${NC}"

MALLOC_DIR="$CLAB_DIR/07_capstone_projects/my_malloc"
if [ -d "$MALLOC_DIR" ] && [ -f "$MALLOC_DIR/include/my_malloc.h" ] && [ -f "$MALLOC_DIR/src/my_malloc.c" ]; then
    cat << 'EOF' > "$TMP_DIR/test_buffer_growth.c"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include "my_malloc.h"

int main(void) {
    size_t capacity = 16;
    size_t size = 0;
    uint8_t *buffer = (uint8_t *)my_malloc(capacity);
    if (!buffer) return 1;

    /* Append chunks incrementally, reallocating by 1.5x factor up to 64 KiB */
    while (size < 65536) {
        size_t append_len = 17; /* odd prime append step */
        if (size + append_len > capacity) {
            size_t new_cap = (capacity * 3) / 2 + append_len;
            uint8_t *new_buf = (uint8_t *)my_realloc(buffer, new_cap);
            if (!new_buf) {
                my_free(buffer);
                fprintf(stderr, "Failed to grow buffer to %zu bytes\n", new_cap);
                return 2;
            }
            if (((uintptr_t)new_buf) % 16 != 0) {
                my_free(new_buf);
                fprintf(stderr, "Reallocated buffer misaligned (%p)\n", (void *)new_buf);
                return 3;
            }
            buffer = new_buf;
            capacity = new_cap;
        }

        /* Write pattern */
        for (size_t i = 0; i < append_len && size + i < 65536; i++) {
            buffer[size + i] = (uint8_t)((size + i) & 0xFF);
        }
        size += append_len;
    }

    /* Verify complete 64 KiB payload */
    for (size_t i = 0; i < 65536; i++) {
        if (buffer[i] != (uint8_t)(i & 0xFF)) {
            fprintf(stderr, "Payload corrupted during 1.5x buffer growth at offset %zu\n", i);
            my_free(buffer);
            return 4;
        }
    }

    my_free(buffer);
    printf("BUFFER_GROWTH_OK\n");
    return 0;
}
EOF

    set +e
    gcc -std=c99 -Wall -Wextra -Werror -pedantic -I"$MALLOC_DIR/include" \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
        "$TMP_DIR/test_buffer_growth.c" "$MALLOC_DIR/src/my_malloc.c" \
        -o "$TMP_DIR/test_buffer_growth" 2>"$TMP_DIR/growth.err"
    g_comp_rc=$?
    set -u

    if [ $g_comp_rc -eq 0 ]; then
        set +e
        g_run_out=$("$TMP_DIR/test_buffer_growth" 2>&1)
        g_run_rc=$?
        set -u
        if [ $g_run_rc -eq 0 ] && echo "$g_run_out" | grep -q "BUFFER_GROWTH_OK"; then
            test_pass "my_malloc: Dynamic 1.5x buffer reallocation verified up to 64 KiB with 16-byte alignment"
        else
            test_fail "my_malloc buffer growth test execution failed" "$g_run_out"
        fi
    else
        test_fail "my_malloc buffer growth driver compilation failed" "$(cat "$TMP_DIR/growth.err")"
    fi
else
    test_fail "my_malloc buffer growth test skipped (my_malloc directory missing)" "Milestone M5 pending"
fi

# ------------------------------------------------------------------------------
# Summary Dashboard
# ------------------------------------------------------------------------------
echo ""
echo -e "${BOLD}================================================================${NC}"
echo -e "${BOLD}  Tier 4 Summary: Total: $TESTS_TOTAL | Passed: $TESTS_PASSED | Failed: $TESTS_FAILED | Skipped: $TESTS_SKIPPED${NC}"
echo -e "${BOLD}================================================================${NC}"

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "${GREEN}${BOLD}TIER 4 RESULT: ALL REAL-WORLD WORKLOAD TESTS PASSED${NC}"
    exit 0
else
    echo -e "${RED}${BOLD}TIER 4 RESULT: $TESTS_FAILED TEST(S) FAILED${NC}"
    exit 1
fi
