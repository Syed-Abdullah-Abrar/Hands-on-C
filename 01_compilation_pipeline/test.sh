#!/usr/bin/env bash
# ==============================================================================
# test.sh — Automated Verification Suite for Lab 01 (Compilation Pipeline)
# ==============================================================================
# Verifies:
#   1. Preprocessing output (.i) expands macros and strips directives.
#   2. Assembly output (.s) demonstrates optimization contrasts (-O0 vs -O2).
#   3. Object file (.o) retains unresolved symbol relocations.
#   4. Hosted binary executes with expected computation results.
#   5. Freestanding binary executes via _start syscall without libc runtime.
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

log_info "Building all compilation pipeline artifacts..."
make clean >/dev/null 2>&1 || true
make all >/dev/null

# ------------------------------------------------------------------------------
# Test 1: Preprocessor Expansion (.i)
# ------------------------------------------------------------------------------
log_info "Verifying Stage 1: Preprocessing (pipeline.i)..."
if [[ ! -f pipeline.i ]]; then
    log_fail "pipeline.i was not generated!"
fi

# Ensure #define directives were consumed and expanded
if grep -E "^#define SQUARE" pipeline.i >/dev/null 2>&1; then
    log_fail "pipeline.i still contains unexpanded #define SQUARE directive!"
fi

# Ensure macro stringification expanded
if ! grep -F '"PIPELINE_DEMO"' pipeline.i >/dev/null 2>&1; then
    log_fail "pipeline.i missing stringified macro literal '\"PIPELINE_DEMO\"'!"
fi

# Ensure macro expansion occurred in sum_squares
if ! grep -E "((i) \* (i))|\(i\) \* \(i\)" pipeline.i >/dev/null 2>&1; then
    log_fail "pipeline.i missing expanded SQUARE(i) token multiplication!"
fi
log_pass "Stage 1 Preprocessing: Macros expanded and preprocessor directives consumed."

# ------------------------------------------------------------------------------
# Test 2: Assembly Optimization Inspection (-O0 vs -O2)
# ------------------------------------------------------------------------------
log_info "Verifying Stage 2: Assembly generation and optimizations..."
if [[ ! -f pipeline_O0.s ]] || [[ ! -f pipeline_O2.s ]]; then
    log_fail "Assembly files pipeline_O0.s or pipeline_O2.s missing!"
fi

# In -O0, local variables are bound to stack frame (%rbp offsets)
rbp_count_O0=$(grep -c "%rbp" pipeline_O0.s || true)
rbp_count_O2=$(grep -c "%rbp" pipeline_O2.s || true)

if [[ "$rbp_count_O0" -le 10 ]]; then
    log_fail "-O0 assembly expected heavy %rbp stack frame usage, found count: $rbp_count_O0"
fi

if [[ "$rbp_count_O2" -gt 5 ]]; then
    log_fail "-O2 assembly expected omitted frame pointers, found %rbp count: $rbp_count_O2"
fi

# Verify constant folding in -O2: literal 720 loaded directly into %eax
if ! grep -E "\$720, %eax|mov.*720" pipeline_O2.s >/dev/null 2>&1; then
    log_fail "pipeline_O2.s does not exhibit constant folding of 2*3*4*5*6 to 720!"
fi
log_pass "Stage 2 Compilation: -O0 stack frame spills vs -O2 register optimization verified (rbp spills: $rbp_count_O0 vs $rbp_count_O2)."

# ------------------------------------------------------------------------------
# Test 3: Relocatable Object File Relocations (.o)
# ------------------------------------------------------------------------------
log_info "Verifying Stage 3: Assembler relocatable object (pipeline.o)..."
if [[ ! -f pipeline.o ]]; then
    log_fail "pipeline.o missing!"
fi

# readelf -r must display unresolved relocations for external symbol printf
if ! readelf -r pipeline.o | grep -E "printf" >/dev/null 2>&1; then
    log_fail "pipeline.o missing expected relocation entry for printf!"
fi

# nm should show printf as Undefined ('U')
if ! nm pipeline.o | grep -E "U printf" >/dev/null 2>&1; then
    log_fail "nm did not report 'U printf' in pipeline.o!"
fi
log_pass "Stage 3 Assembly: Relocation records for unresolved external symbol 'printf' confirmed."

# ------------------------------------------------------------------------------
# Test 4: Hosted Executable Linking & Execution
# ------------------------------------------------------------------------------
log_info "Verifying Stage 4A: Hosted executable linking (./pipeline)..."
if [[ ! -x ./pipeline ]]; then
    log_fail "Executable ./pipeline is missing or not executable!"
fi

pipe_output=$(./pipeline)

if ! echo "$pipe_output" | grep -F "Sum of squares (1..10) = 385" >/dev/null 2>&1; then
    log_fail "./pipeline produced unexpected output: $pipe_output"
fi

if ! echo "$pipe_output" | grep -F "Constant folded value = 720" >/dev/null 2>&1; then
    log_fail "./pipeline missing constant folded value verification!"
fi
log_pass "Stage 4A Hosted Linking: ./pipeline executed cleanly with verified calculation results."

# ------------------------------------------------------------------------------
# Test 5: Freestanding Raw Syscall Execution via _start
# ------------------------------------------------------------------------------
log_info "Verifying Stage 4B: Freestanding bare-metal static linking (./freestanding)..."
if [[ ! -f freestanding.o ]] || [[ ! -x ./freestanding ]]; then
    log_fail "Freestanding binary or object missing!"
fi

# Verify freestanding binary does not link against libc
if command -v ldd >/dev/null 2>&1; then
    ldd_check=$(ldd ./freestanding 2>&1 || true)
    if echo "$ldd_check" | grep -F "libc.so" >/dev/null 2>&1; then
        log_fail "Freestanding binary was unexpectedly linked against libc!"
    fi
fi

freestanding_out=$(./freestanding)
expected_msg="[FREESTANDING] Executed via _start entry point using raw Linux x86_64 syscalls!"

if [[ "$freestanding_out" != "$expected_msg" ]]; then
    log_fail "Freestanding output mismatch! Got: '$freestanding_out', expected: '$expected_msg'"
fi
log_pass "Stage 4B Freestanding Linking: ./freestanding executed via raw Linux syscalls without libc."

echo ""
log_pass "All Lab 01 Compilation Pipeline checks succeeded without errors!"
exit 0
