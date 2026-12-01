#!/usr/bin/env bash
set -euo pipefail

STRICT="${1:-0}"
cd "$(dirname "${BASH_SOURCE[0]}")"

./build/ref_object_bytes >/dev/null
./build/ref_ub_vrp_O0 >/dev/null
./build/ref_ub_vrp_O2 >/dev/null

# Verify -O2 actually optimized overflow_check_bad_ub to return 0 (`xor eax, eax`)
if ! objdump -d -M intel --disassemble=overflow_check_bad_ub ./build/ref_ub_vrp_O2 | grep -E "xor\s+eax,\s*eax" >/dev/null; then
    echo "[FAIL] Expected GCC -O2 VRP to fold overflow_check_bad_ub to xor eax,eax!" >&2
    exit 1
fi

echo "[PASS] Day 02 Reference Binaries (Object Bytes + GCC -O2 VRP Proof)"
./build/ex02_twos_comp_codec "$STRICT"
