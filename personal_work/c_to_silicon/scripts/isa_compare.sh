#!/usr/bin/env bash
# ==============================================================================
# isa_compare.sh — Instant 4-ISA Disassembly, Relocation & Pipeline Inspector
# ==============================================================================
# Usage:
#   ./scripts/isa_compare.sh <freestanding_c_file> [function_symbol]
#
# Compiles strict ISO C99 (-std=c99 -ffreestanding -O2) across:
#   1. x86_64-linux-gnu (generic System V AMD64)
#   2. x86_64-linux-gnu -march=alderlake (Host Golden Cove / Gracemont ISA)
#   3. aarch64-linux-gnu (ARM64 Little-Endian AAPCS64)
#   4. aarch64_be-linux-gnu (ARM64 Big-Endian AAPCS64)
#   5. riscv64-linux-gnu (RISC-V RV64GC LP64D)
# ==============================================================================

set -euo pipefail

if [[ $# -lt 1 ]]; then
    echo "Usage: $0 <source.c> [symbol_name]" >&2
    exit 1
fi

SRC="$1"
SYM="${2:-}"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

if [[ ! -f "$SRC" ]]; then
    echo "Error: source file '$SRC' not found." >&2
    exit 1
fi

DIS_FLAG=()
if [[ -n "$SYM" ]]; then
    DIS_FLAG=("--disassemble-symbols=$SYM")
fi

run_target() {
    local label="$1"
    local target="$2"
    local extra_flag="${3:-}"
    local obj="$TMP_DIR/${label}.o"

    # shellcheck disable=SC2086
    clang --target="$target" $extra_flag -std=c99 -ffreestanding \
        -Wall -Wextra -Werror -pedantic -I"$ROOT_DIR/include" \
        -O2 -c "$SRC" -o "$obj"

    echo "======================================================================"
    echo "TARGET: $label ($target ${extra_flag})"
    echo "======================================================================"
    llvm-objdump-21 -dr "${DIS_FLAG[@]}" "$obj"
    echo ""
}

run_target "x86_64_baseline"   "x86_64-linux-gnu"     ""
run_target "x86_64_alderlake"  "x86_64-linux-gnu"     "-march=alderlake"
run_target "aarch64_le"        "aarch64-linux-gnu"    ""
run_target "aarch64_be"        "aarch64_be-linux-gnu" ""
run_target "riscv64_rv64gc"    "riscv64-linux-gnu"    ""

echo "======================================================================"
echo "ALDER LAKE P-CORE vs GRACEMONT E-CORE STATIC PIPELINE SUMMARY (MCA)"
echo "======================================================================"
ASM_AL="$TMP_DIR/alderlake.s"
clang --target=x86_64-linux-gnu -march=alderlake -std=c99 -ffreestanding \
    -I"$ROOT_DIR/include" -O2 -S "$SRC" -o "$ASM_AL"

echo "--- [Golden Cove P-Core (-mcpu=alderlake)] ---"
llvm-mca-21 -mcpu=alderlake -iterations=100 "$ASM_AL" | head -n 16
echo ""
echo "--- [Gracemont E-Core (-mcpu=gracemont)] ---"
llvm-mca-21 -mcpu=gracemont -iterations=100 "$ASM_AL" | head -n 16
