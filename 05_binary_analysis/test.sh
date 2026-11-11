#!/usr/bin/env bash
# test.sh - Automated binary inspection & analysis test harness for Lab 05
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
echo -e "${BLUE}   Lab 05: Binary Analysis (nm, readelf, objdump, strace) ${NC}"
echo -e "${BLUE}======================================================${NC}"

# Ensure targets are built
make all > /dev/null

TMP_DIR="$(mktemp -d /tmp/binanalysis_lab05_XXXXXX)"
trap 'rm -rf "${TMP_DIR}"' EXIT

# -----------------------------------------------------------------------------
# Part 1: Symbol Table Inspection via nm
# -----------------------------------------------------------------------------
echo -e "${YELLOW}[TEST 1/4] Inspecting Symbol Table with nm...${NC}"
nm target > "${TMP_DIR}/nm_target.txt"

# Check .data symbol (D)
if grep -E -q "[0-9a-fA-F]+\s+D\s+g_initialized_counter" "${TMP_DIR}/nm_target.txt"; then
    echo -e "${GREEN}[PASS] .data symbol verified: g_initialized_counter (Type D)${NC}"
else
    echo -e "${RED}[FAIL] g_initialized_counter not found as Type D in nm!${NC}"
    exit 1
fi

# Check .bss symbol (B)
if grep -E -q "[0-9a-fA-F]+\s+B\s+g_uninitialized_buffer" "${TMP_DIR}/nm_target.txt"; then
    echo -e "${GREEN}[PASS] .bss symbol verified: g_uninitialized_buffer (Type B)${NC}"
else
    echo -e "${RED}[FAIL] g_uninitialized_buffer not found as Type B in nm!${NC}"
    exit 1
fi

# Check global text symbol (T)
if grep -E -q "[0-9a-fA-F]+\s+T\s+compute_checksum" "${TMP_DIR}/nm_target.txt"; then
    echo -e "${GREEN}[PASS] Global .text symbol verified: compute_checksum (Type T)${NC}"
else
    echo -e "${RED}[FAIL] compute_checksum not found as Type T in nm!${NC}"
    exit 1
fi

# Check static local text symbol (t)
if grep -E -q "[0-9a-fA-F]+\s+t\s+helper_transform" "${TMP_DIR}/nm_target.txt"; then
    echo -e "${GREEN}[PASS] Static local .text symbol verified: helper_transform (Type t)${NC}"
else
    echo -e "${RED}[FAIL] helper_transform not found as Type t in nm!${NC}"
    exit 1
fi

# Check stripped binary has no symbols
set +e
nm target_stripped > "${TMP_DIR}/nm_stripped.txt" 2>&1
set -e
if grep -q "no symbols" "${TMP_DIR}/nm_stripped.txt" || [ ! -s "${TMP_DIR}/nm_stripped.txt" ]; then
    echo -e "${GREEN}[PASS] Stripped binary verified: target_stripped contains no symbol table.${NC}"
else
    echo -e "${RED}[FAIL] target_stripped still contains symbol table!${NC}"
    exit 1
fi

# -----------------------------------------------------------------------------
# Part 2: ELF Section Header Inspection via readelf
# -----------------------------------------------------------------------------
echo -e "${YELLOW}[TEST 2/4] Inspecting ELF Section Headers with readelf -S...${NC}"
readelf -W -S target > "${TMP_DIR}/readelf_sections.txt"

# .text section with AX flags (Alloc, Executable)
if grep -E -q " \.text\s+PROGBITS\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+AX" "${TMP_DIR}/readelf_sections.txt"; then
    echo -e "${GREEN}[PASS] ELF .text section verified: PROGBITS with flags [AX] (Alloc, Executable)${NC}"
else
    echo -e "${RED}[FAIL] ELF .text section flags mismatch!${NC}"
    exit 1
fi

# .rodata section with A flag (Alloc)
if grep -E -q " \.rodata\s+PROGBITS\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+A\b" "${TMP_DIR}/readelf_sections.txt"; then
    echo -e "${GREEN}[PASS] ELF .rodata section verified: PROGBITS with flag [A] (Alloc / Read-Only)${NC}"
else
    echo -e "${RED}[FAIL] ELF .rodata section flag mismatch!${NC}"
    exit 1
fi

# .data section with WA flags (Writable, Alloc)
if grep -E -q " \.data\s+PROGBITS\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+WA" "${TMP_DIR}/readelf_sections.txt"; then
    echo -e "${GREEN}[PASS] ELF .data section verified: PROGBITS with flags [WA] (Writable, Alloc)${NC}"
else
    echo -e "${RED}[FAIL] ELF .data section flags mismatch!${NC}"
    exit 1
fi

# .bss section with NOBITS type and WA flags
if grep -E -q " \.bss\s+NOBITS\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+WA" "${TMP_DIR}/readelf_sections.txt"; then
    echo -e "${GREEN}[PASS] ELF .bss section verified: NOBITS with flags [WA] (0 bytes in file image)${NC}"
else
    echo -e "${RED}[FAIL] ELF .bss section flags mismatch!${NC}"
    exit 1
fi

# -----------------------------------------------------------------------------
# Part 3: Disassembly Inspection via objdump
# -----------------------------------------------------------------------------
echo -e "${YELLOW}[TEST 3/4] Inspecting Disassembly with objdump -d -M intel...${NC}"
objdump -d -M intel target > "${TMP_DIR}/objdump_disasm.txt"

if grep -q "<compute_checksum>:" "${TMP_DIR}/objdump_disasm.txt" && \
   grep -q "<helper_transform>:" "${TMP_DIR}/objdump_disasm.txt"; then
    echo -e "${GREEN}[PASS] Disassembly contains function symbols <compute_checksum> and <helper_transform>.${NC}"
else
    echo -e "${RED}[FAIL] Disassembly missing expected function labels!${NC}"
    exit 1
fi

# Verify function prologue and epilogue
if grep -A 10 "<compute_checksum>:" "${TMP_DIR}/objdump_disasm.txt" | grep -q "push\s\+rbp" && \
   grep -A 35 "<compute_checksum>:" "${TMP_DIR}/objdump_disasm.txt" | grep -q "ret"; then
    echo -e "${GREEN}[PASS] Function prologue (push rbp) and epilogue (ret) verified in disassembly.${NC}"
else
    echo -e "${RED}[FAIL] Function prologue/epilogue verification failed!${NC}"
    exit 1
fi

# -----------------------------------------------------------------------------
# Part 4: System Call Tracing via strace
# -----------------------------------------------------------------------------
echo -e "${YELLOW}[TEST 4/4] Tracing System Calls with strace...${NC}"
strace -e trace=write ./target > "${TMP_DIR}/target_stdout.txt" 2> "${TMP_DIR}/strace.log"

if grep -q "write(1,.*BinaryAnalysis" "${TMP_DIR}/strace.log" && \
   grep -q "+++ exited with 0 +++" "${TMP_DIR}/strace.log"; then
    echo -e "${GREEN}[PASS] strace intercepted write() system call to file descriptor 1 with exit code 0.${NC}"
else
    echo -e "${RED}[FAIL] strace did not capture write() system call!${NC}"
    cat "${TMP_DIR}/strace.log"
    exit 1
fi

echo -e "${BLUE}======================================================${NC}"
echo -e "${GREEN}  All Binary Analysis Tests Passed Successfully!     ${NC}"
echo -e "${BLUE}======================================================${NC}"
exit 0
