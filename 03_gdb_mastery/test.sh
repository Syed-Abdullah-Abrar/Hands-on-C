#!/usr/bin/env bash
# test.sh - Automated non-interactive GDB triage test harness for Lab 03
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${SCRIPT_DIR}"

# ANSI Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m'

echo -e "${BLUE}======================================================${NC}"
echo -e "${BLUE}   Lab 03: GDB Mastery & Crash Triage Test Suite     ${NC}"
echo -e "${BLUE}======================================================${NC}"

# Ensure binaries are built
make all > /dev/null

TMP_LOG_DIR="$(mktemp -d /tmp/gdb_lab03_XXXXXX)"
trap 'rm -rf "${TMP_LOG_DIR}"' EXIT

# Test 1: Segfault Triage
echo -e "${YELLOW}[TEST 1/4] Running GDB triage on segfault.c...${NC}"
gdb --batch -x scripts/gdb_segfault.gdb ./segfault > "${TMP_LOG_DIR}/segfault.log" 2>&1 || true

if grep -q "SIGSEGV, Segmentation fault" "${TMP_LOG_DIR}/segfault.log" && \
   grep -q "process_sensor_record" "${TMP_LOG_DIR}/segfault.log" && \
   grep -q "record=0x0" "${TMP_LOG_DIR}/segfault.log"; then
    echo -e "${GREEN}[PASS] Segfault successfully triaged: Null pointer dereference at 0x0 identified.${NC}"
else
    echo -e "${RED}[FAIL] Segfault triage output did not contain expected diagnostic markers!${NC}"
    cat "${TMP_LOG_DIR}/segfault.log"
    exit 1
fi

# Test 2: Infinite Recursion Triage
echo -e "${YELLOW}[TEST 2/4] Running GDB triage on infinite_recursion.c...${NC}"
gdb --batch -x scripts/gdb_recursion.gdb ./infinite_recursion > "${TMP_LOG_DIR}/recursion.log" 2>&1 || true

if grep -q "SIGSEGV, Segmentation fault" "${TMP_LOG_DIR}/recursion.log" && \
   grep -q "recursive_accumulator" "${TMP_LOG_DIR}/recursion.log" && \
   grep -E -q "#9.*recursive_accumulator" "${TMP_LOG_DIR}/recursion.log"; then
    echo -e "${GREEN}[PASS] Infinite recursion triaged: Deep stack frame exhaustion captured.${NC}"
else
    echo -e "${RED}[FAIL] Infinite recursion triage output did not contain expected markers!${NC}"
    cat "${TMP_LOG_DIR}/recursion.log"
    exit 1
fi

# Test 3: Corrupted Pointer (Use-After-Free & Watchpoint)
echo -e "${YELLOW}[TEST 3/4] Running GDB triage on corrupted_pointer.c...${NC}"
gdb --batch -x scripts/gdb_pointer.gdb ./corrupted_pointer > "${TMP_LOG_DIR}/pointer.log" 2>&1 || true

if grep -q "destroy_session" "${TMP_LOG_DIR}/pointer.log" && \
   grep -q "Hardware watchpoint" "${TMP_LOG_DIR}/pointer.log" && \
   grep -q "New value" "${TMP_LOG_DIR}/pointer.log"; then
    echo -e "${GREEN}[PASS] Corrupted pointer triaged: Hardware watchpoint trapped write-after-free.${NC}"
else
    echo -e "${RED}[FAIL] Corrupted pointer triage output did not contain expected markers!${NC}"
    cat "${TMP_LOG_DIR}/pointer.log"
    exit 1
fi

# Test 4: Struct Alignment & Padding Trap
echo -e "${YELLOW}[TEST 4/4] Running GDB triage on struct_alignment.c...${NC}"
gdb --batch -x scripts/gdb_struct.gdb ./struct_alignment > "${TMP_LOG_DIR}/struct.log" 2>&1 || true

if grep -q "12" "${TMP_LOG_DIR}/struct.log" && \
   grep -q "buggy_deserialize_stream" "${TMP_LOG_DIR}/struct.log" && \
   grep -q "0x1" "${TMP_LOG_DIR}/struct.log"; then
    echo -e "${GREEN}[PASS] Struct alignment triaged: ABI natural padding (12 bytes vs 7 bytes) isolated.${NC}"
else
    echo -e "${RED}[FAIL] Struct alignment triage output did not contain expected markers!${NC}"
    cat "${TMP_LOG_DIR}/struct.log"
    exit 1
fi

echo -e "${BLUE}======================================================${NC}"
echo -e "${GREEN}  All 4 GDB Triage Missions Passed Successfully!     ${NC}"
echo -e "${BLUE}======================================================${NC}"
exit 0
