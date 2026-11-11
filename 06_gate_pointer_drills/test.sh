#!/usr/bin/env bash
# ==============================================================================
# test.sh — Automated Verification Harness for Lab 06 (GATE Pointer Gauntlet)
# ==============================================================================
# Verifies:
#   1. Clean compilation under strict C99 standards with zero warnings/errors.
#   2. Execution of gauntlet binary passing all 10 pointer unit test assertions:
#      - Drill 01: Pointer Arithmetic & Scaling
#      - Drill 02: Endianness Detection (Little-Endian verification)
#      - Drill 03: Struct Padding & Natural Alignment
#      - Drill 04: Generic Pointer Swapping (void **)
#      - Drill 05: Function Pointer Dispatch Table
#      - Drill 06: 2D Array Row-Major Flattening
#      - Drill 07: Dynamic Reallocation Simulation
#      - Drill 08: Pointer State Machine Tokenizer (my_strtok_r)
#      - Drill 09: Array of Pointers vs Pointer to Array
#      - Drill 10: Complex Declaration Evaluation
#   3. Sanitizer verification under ASan & UBSan (zero leaks, zero UB).
#
# Exit Code: 0 on complete pass, non-zero on failure.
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
# 1. Clean Build Verification
# ------------------------------------------------------------------------------
log_info "Cleaning prior artifacts and compiling gauntlet..."
make clean >/dev/null 2>&1 || true
make all >/dev/null

if [[ ! -x ./gauntlet ]]; then
    log_fail "gauntlet binary was not built or is not executable!"
fi
log_pass "Clean C99 compilation succeeded (-std=c99 -Wall -Wextra -Werror -pedantic)."

# ------------------------------------------------------------------------------
# 2. Gauntlet Test Execution & Assertions Check
# ------------------------------------------------------------------------------
log_info "Executing ./gauntlet to run all 10 pointer drills..."
OUTPUT=$(./gauntlet)

EXPECTED_DRILLS=(
    "Drill 01: Pointer Arithmetic & Scaling"
    "Drill 02: Endianness Detection (Host: Little-Endian)"
    "Drill 03: Struct Padding & Natural Alignment"
    "Drill 04: Generic Pointer Swapping (void **)"
    "Drill 05: Function Pointer Dispatch Table"
    "Drill 06: 2D Array Row-Major Flattening"
    "Drill 07: Dynamic Reallocation Simulation"
    "Drill 08: Pointer State Machine Tokenizer"
    "Drill 09: Array of Pointers vs Pointer to Array"
    "Drill 10: Complex Declaration Evaluation"
)

for drill in "${EXPECTED_DRILLS[@]}"; do
    if ! echo "$OUTPUT" | grep -F "[PASS] $drill" >/dev/null 2>&1; then
        log_fail "Assertion check missing or failed for '$drill'!"
    fi
    log_pass "Verified output: [PASS] $drill"
done

if ! echo "$OUTPUT" | grep -F "All 10 Pointer Drills Passed with Zero Errors!" >/dev/null 2>&1; then
    log_fail "Final success banner missing from gauntlet output!"
fi
log_pass "Master assertion banner verified: All 10 Pointer Drills Passed with Zero Errors!"

# ------------------------------------------------------------------------------
# 3. Memory Sanitizer Verification (ASan + UBSan)
# ------------------------------------------------------------------------------
log_info "Compiling with AddressSanitizer and UndefinedBehaviorSanitizer..."
make sanitize >/dev/null

if [[ ! -x ./gauntlet_asan ]]; then
    log_fail "gauntlet_asan binary was not built or is not executable!"
fi

log_info "Executing ./gauntlet_asan to verify zero memory leaks & zero undefined behavior..."
ASAN_OUTPUT=$(./gauntlet_asan 2>&1)

if echo "$ASAN_OUTPUT" | grep -Ei "AddressSanitizer|runtime error|leak" >/dev/null 2>&1; then
    log_fail "Sanitizer error detected during execution:\n$ASAN_OUTPUT"
fi
log_pass "Memory sanitizers confirmed: 0 leaks, 0 buffer overflows, 0 undefined behavior."

echo ""
log_pass "Lab 06 GATE Pointer Drills Gauntlet: 100% PASS (All 10 Drills Verified)."
exit 0
