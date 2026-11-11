#!/usr/bin/env bash
# ==============================================================================
# test.sh — Automated Verification Suite for Lab 02 (Make & Multi-file)
# ==============================================================================
# Verifies:
#   1. Clean compilation and execution of 'debug' profile (-g3 -O0 -DDEBUG).
#   2. Clean compilation and execution of 'sanitize' profile (ASan & UBSan).
#   3. Clean compilation and execution of 'release' profile (-O3 -DNDEBUG).
#   4. Header dependency tracking (-MMD -MP):
#      Modifying include/vector.h rebuilds vector.o and main.o but NOT math_utils.o.
#
# Exit Code: 0 on complete verification success, non-zero on failure.
# ==============================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# ANSI diagnostic formatting
if [[ -t 1 ]] && [[ "${TERM:-}" != "dumb" ]]; then
    C_RESET="\033[0m"
    C_GREEN="\033[32m"
    C_RED="\033[31m"
    C_CYAN="\033[36m"
else
    C_RESET=""
    C_GREEN=""
    C_RED=""
    C_CYAN=""
fi

log_info() {
    echo -e "${C_CYAN}[INFO]${C_RESET} $1"
}

log_pass() {
    echo -e "${C_GREEN}[PASS]${C_RESET} $1"
}

log_fail() {
    echo -e "${C_RED}[FAIL]${C_RESET} $1" >&2
    exit 1
}

# ------------------------------------------------------------------------------
# Test 1: Debug Profile
# ------------------------------------------------------------------------------
log_info "Testing Debug profile compilation and execution..."
make clean >/dev/null 2>&1 || true
make debug >/dev/null

if [[ ! -x build/debug/app ]]; then
    log_fail "build/debug/app was not created or is not executable!"
fi

debug_out=$(./build/debug/app)
if ! echo "$debug_out" | grep -F "All modular operations completed cleanly with zero memory leaks." >/dev/null 2>&1; then
    log_fail "Debug profile output failed validation: $debug_out"
fi
log_pass "Debug profile (-g3 -O0) compiled and passed execution assertions."

# ------------------------------------------------------------------------------
# Test 2: Sanitize Profile (ASan & UBSan)
# ------------------------------------------------------------------------------
log_info "Testing Sanitize profile (AddressSanitizer + UndefinedBehaviorSanitizer)..."
make sanitize >/dev/null

if [[ ! -x build/sanitize/app ]]; then
    log_fail "build/sanitize/app was not created or is not executable!"
fi

# Execute sanitize binary; check stderr for any ASan/UBSan reports
sanitize_err_log=$(mktemp)
if ! ./build/sanitize/app 2>"$sanitize_err_log"; then
    log_fail "Sanitize profile binary terminated with error! Output: $(cat "$sanitize_err_log")"
fi

if grep -E "AddressSanitizer|runtime error" "$sanitize_err_log" >/dev/null 2>&1; then
    log_fail "Sanitizer detected violations: $(cat "$sanitize_err_log")"
fi
rm -f "$sanitize_err_log"
log_pass "Sanitize profile (-fsanitize=address,undefined) passed with zero memory leaks or violations."

# ------------------------------------------------------------------------------
# Test 3: Release Profile
# ------------------------------------------------------------------------------
log_info "Testing Release profile (-O3 -DNDEBUG)..."
make release >/dev/null

if [[ ! -x build/release/app ]]; then
    log_fail "build/release/app was not created or is not executable!"
fi

release_out=$(./build/release/app)
if ! echo "$release_out" | grep -F "Dot Product Result: 550" >/dev/null 2>&1; then
    log_fail "Release profile output failed validation: $release_out"
fi
log_pass "Release profile (-O3) compiled and passed execution assertions."

# ------------------------------------------------------------------------------
# Test 4: Header Dependency Tracking (-MMD -MP)
# ------------------------------------------------------------------------------
log_info "Verifying automated dependency tracking (-MMD -MP)..."

# Ensure release objects exist
make release >/dev/null

# Capture modification timestamps of existing object files
time_vec_old=$(stat -c %Y build/release/vector.o)
time_main_old=$(stat -c %Y build/release/main.o)
time_math_old=$(stat -c %Y build/release/math_utils.o)

# Wait 1 second to ensure new timestamp on filesystems with 1s mtime granularity
sleep 1.1

# Touch include/vector.h
log_info "Touching include/vector.h to trigger selective rebuild..."
touch include/vector.h

# Rebuild release target
make release >/dev/null

# Capture updated timestamps
time_vec_new=$(stat -c %Y build/release/vector.o)
time_main_new=$(stat -c %Y build/release/main.o)
time_math_new=$(stat -c %Y build/release/math_utils.o)

# vector.o MUST have been rebuilt
if [[ "$time_vec_new" -le "$time_vec_old" ]]; then
    log_fail "build/release/vector.o was NOT rebuilt after updating include/vector.h!"
fi

# main.o MUST have been rebuilt (depends on vector.h)
if [[ "$time_main_new" -le "$time_main_old" ]]; then
    log_fail "build/release/main.o was NOT rebuilt after updating include/vector.h!"
fi

# math_utils.o MUST NOT have been rebuilt (does not depend on vector.h)
if [[ "$time_math_new" -ne "$time_math_old" ]]; then
    log_fail "build/release/math_utils.o was erroneously rebuilt despite no dependency on include/vector.h!"
fi

log_pass "Dependency generation verified: vector.o and main.o rebuilt; math_utils.o untouched."

echo ""
log_pass "All Lab 02 Make & Multi-file checks succeeded without errors!"
exit 0
