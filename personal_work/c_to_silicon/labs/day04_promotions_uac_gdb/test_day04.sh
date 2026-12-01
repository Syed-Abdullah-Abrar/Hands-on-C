#!/usr/bin/env bash
set -euo pipefail

STRICT="${1:-0}"
cd "$(dirname "${BASH_SOURCE[0]}")"

./build/ref_uac_mechanics_debug >/dev/null
./build/ref_uac_mechanics_O2 >/dev/null

# Verify non-interactive GDB batch script executes cleanly
gdb_out="$(gdb -batch -x gdb_triage_commands.gdb ./build/ref_uac_mechanics_O2 2>&1)"
if [[ "$gdb_out" != *"sdiv8_c99"* ]] || [[ "$gdb_out" != *"rdi"* ]]; then
    echo "[FAIL] GDB batch script did not produce expected register/disassembly trace!" >&2
    exit 1
fi

echo "[PASS] Day 04 Reference Binaries + Batch GDB 17.1 Disassembly/Register Triage"
./build/ex04_gdb_target "$STRICT"
