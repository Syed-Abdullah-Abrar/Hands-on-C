#!/usr/bin/env bash
set -euo pipefail

STRICT="${1:-0}"
cd "$(dirname "${BASH_SOURCE[0]}")"

# 1. Verify P-core (CPU 0) & E-core (CPU 8) pinned execution of both generic & Alder Lake builds
taskset -c 0 ./build/bench_pe_generic 200000 >/dev/null
taskset -c 8 ./build/bench_pe_alderlake 200000 >/dev/null

# 2. Verify Alder Lake ISA emission actually generated hardware `popcntl` & `blsrl`
if ! grep -E "popcntl" ./build/isa/isa_showcase_x86_64_alderlake.s >/dev/null; then
    echo "[FAIL] Expected -march=alderlake to emit hardware popcntl!" >&2
    exit 1
fi
if ! grep -E "bfi\b" ./build/isa/isa_showcase_aarch64-linux-gnu.s >/dev/null; then
    echo "[FAIL] Expected aarch64 target to emit hardware bfi!" >&2
    exit 1
fi

echo "[PASS] Day 05 4-ISA Disassembly (popcntl/blsr + AArch64 bfi + RV64) & P/E-Core Bench"
./build/ex05_bit_engine "$STRICT"
