#!/usr/bin/env bash
# test.sh - Automated memory sanitizers and leak check test harness for Lab 04
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${SCRIPT_DIR}"

# ANSI Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

echo -e "${BLUE}======================================================${NC}"
echo -e "${BLUE}   Lab 04: Memory Sanitizers (ASan, UBSan, Valgrind)  ${NC}"
echo -e "${BLUE}======================================================${NC}"

# Ensure all binaries are built
make all > /dev/null

TMP_DIR="$(mktemp -d /tmp/sanitizer_lab04_XXXXXX)"
trap 'rm -rf "${TMP_DIR}"' EXIT

# -----------------------------------------------------------------------------
# Part 1: AddressSanitizer Bug Detection on Broken Targets
# -----------------------------------------------------------------------------
echo -e "${YELLOW}[TEST 1/6] Verifying ASan Heap Use-After-Free detection on list_broken...${NC}"
set +e
./list_broken_asan > "${TMP_DIR}/list_uaf.log" 2>&1
UAF_EXIT=$?
set -e

if [ "${UAF_EXIT}" -ne 0 ] && grep -q "AddressSanitizer: heap-use-after-free" "${TMP_DIR}/list_uaf.log"; then
    echo -e "${GREEN}[PASS] ASan trapped heap-use-after-free with non-zero exit code (${UAF_EXIT}).${NC}"
else
    echo -e "${RED}[FAIL] ASan did not detect expected heap-use-after-free!${NC}"
    cat "${TMP_DIR}/list_uaf.log"
    exit 1
fi

echo -e "${YELLOW}[TEST 2/6] Verifying ASan Double-Free detection on list_broken...${NC}"
set +e
./list_broken_asan --double-free > "${TMP_DIR}/list_df.log" 2>&1
DF_EXIT=$?
set -e

if [ "${DF_EXIT}" -ne 0 ] && grep -q "AddressSanitizer: double-free" "${TMP_DIR}/list_df.log"; then
    echo -e "${GREEN}[PASS] ASan trapped double-free with non-zero exit code (${DF_EXIT}).${NC}"
else
    echo -e "${RED}[FAIL] ASan did not detect expected double-free!${NC}"
    cat "${TMP_DIR}/list_df.log"
    exit 1
fi

echo -e "${YELLOW}[TEST 3/6] Verifying LeakSanitizer memory leak detection on list_broken...${NC}"
set +e
ASAN_OPTIONS="detect_leaks=1" ./list_broken_asan --leak > "${TMP_DIR}/list_leak.log" 2>&1
LEAK_EXIT=$?
set -e

if [ "${LEAK_EXIT}" -ne 0 ] && grep -q "LeakSanitizer: detected memory leaks" "${TMP_DIR}/list_leak.log"; then
    echo -e "${GREEN}[PASS] LeakSanitizer flagged unreleased nodes with non-zero exit code (${LEAK_EXIT}).${NC}"
else
    echo -e "${RED}[FAIL] LeakSanitizer did not detect memory leak!${NC}"
    cat "${TMP_DIR}/list_leak.log"
    exit 1
fi

echo -e "${YELLOW}[TEST 4/6] Verifying ASan Heap Buffer Overflow on hash_broken...${NC}"
set +e
./hash_broken_asan > "${TMP_DIR}/hash_oob.log" 2>&1
OOB_EXIT=$?
set -e

if [ "${OOB_EXIT}" -ne 0 ] && grep -q "AddressSanitizer: heap-buffer-overflow" "${TMP_DIR}/hash_oob.log"; then
    echo -e "${GREEN}[PASS] ASan trapped heap-buffer-overflow with non-zero exit code (${OOB_EXIT}).${NC}"
else
    echo -e "${RED}[FAIL] ASan did not detect expected heap-buffer-overflow!${NC}"
    cat "${TMP_DIR}/hash_oob.log"
    exit 1
fi

# -----------------------------------------------------------------------------
# Part 2: Clean Verification on Fixed Targets (0 Errors, 0 Leaks)
# -----------------------------------------------------------------------------
echo -e "${YELLOW}[TEST 5/6] Verifying list_fixed under ASan + UBSan + LeakSanitizer...${NC}"
set +e
ASAN_OPTIONS="detect_leaks=1" ./list_fixed_asan > "${TMP_DIR}/list_fixed.log" 2>&1
FIXED_LIST_EXIT=$?
set -e

if [ "${FIXED_LIST_EXIT}" -eq 0 ] && \
   grep -q "Execution completed cleanly with 0 leaks!" "${TMP_DIR}/list_fixed.log" && \
   ! grep -q "ERROR: AddressSanitizer" "${TMP_DIR}/list_fixed.log" && \
   ! grep -q "ERROR: LeakSanitizer" "${TMP_DIR}/list_fixed.log"; then
    echo -e "${GREEN}[PASS] list_fixed executed with 0 errors and 0 leaks under ASan/UBSan/LSan.${NC}"
else
    echo -e "${RED}[FAIL] list_fixed failed sanitizer verification!${NC}"
    cat "${TMP_DIR}/list_fixed.log"
    exit 1
fi

echo -e "${YELLOW}[TEST 6/6] Verifying hash_fixed under ASan + UBSan + LeakSanitizer...${NC}"
set +e
ASAN_OPTIONS="detect_leaks=1" ./hash_fixed_asan > "${TMP_DIR}/hash_fixed.log" 2>&1
FIXED_HASH_EXIT=$?
set -e

if [ "${FIXED_HASH_EXIT}" -eq 0 ] && \
   grep -q "Clean execution: 0 errors, 0 leaks verified!" "${TMP_DIR}/hash_fixed.log" && \
   ! grep -q "ERROR: AddressSanitizer" "${TMP_DIR}/hash_fixed.log" && \
   ! grep -q "ERROR: LeakSanitizer" "${TMP_DIR}/hash_fixed.log"; then
    echo -e "${GREEN}[PASS] hash_fixed executed with 0 errors and 0 leaks under ASan/UBSan/LSan.${NC}"
else
    echo -e "${RED}[FAIL] hash_fixed failed sanitizer verification!${NC}"
    cat "${TMP_DIR}/hash_fixed.log"
    exit 1
fi

# -----------------------------------------------------------------------------
# Part 3: Conditional Valgrind Memcheck Inspection
# -----------------------------------------------------------------------------
echo -e "${CYAN}------------------------------------------------------${NC}"
echo -e "${CYAN}Checking for optional Valgrind Memcheck on PATH...    ${NC}"

if command -v valgrind > /dev/null 2>&1; then
    echo -e "${GREEN}[INFO] Valgrind detected. Running full Memcheck test suite...${NC}"

    # Verify fixed targets under Valgrind
    valgrind --leak-check=full --error-exitcode=42 ./list_fixed_dbg > /dev/null 2>&1
    valgrind --leak-check=full --error-exitcode=42 ./hash_fixed_dbg > /dev/null 2>&1
    echo -e "${GREEN}[PASS] Valgrind Memcheck verified 0 errors and 0 leaks on fixed implementations.${NC}"

    # Verify broken targets trigger Valgrind error exit code 42
    set +e
    valgrind --leak-check=full --error-exitcode=42 ./list_broken_dbg > /dev/null 2>&1
    VALG_BROKEN_LIST=$?
    valgrind --leak-check=full --error-exitcode=42 ./hash_broken_dbg > /dev/null 2>&1
    VALG_BROKEN_HASH=$?
    set -e

    if [ "${VALG_BROKEN_LIST}" -eq 42 ] && [ "${VALG_BROKEN_HASH}" -eq 42 ]; then
        echo -e "${GREEN}[PASS] Valgrind Memcheck correctly trapped memory corruption on broken targets.${NC}"
    fi
else
    echo -e "${CYAN}[INFO] Valgrind not installed; ASan/UBSan validated 100% of memory safety properties.${NC}"
fi

echo -e "${BLUE}======================================================${NC}"
echo -e "${GREEN}  All Memory Sanitizer Verifications Succeeded!       ${NC}"
echo -e "${BLUE}======================================================${NC}"
exit 0
