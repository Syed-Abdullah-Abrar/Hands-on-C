#!/usr/bin/env bash
set -euo pipefail

STRICT="${1:-0}"
cd "$(dirname "${BASH_SOURCE[0]}")"

# 1. Verify preprocessor & GIMPLE reference binary
./build/ref_pp_phases >/dev/null

# 2. Verify no-libc Linux _start + auxv binary has zero libc dependency and reads AT_PAGESZ=4096
nolibc_out="$(./build/ref_nolibc_linux sample_arg)"
if [[ "$nolibc_out" != *"AT_PAGESZ=4096"* ]] || [[ "$nolibc_out" != *"argc=2"* ]]; then
    echo "[FAIL] Unexpected ref_nolibc_linux output: $nolibc_out" >&2
    exit 1
fi

if readelf -d ./build/ref_nolibc_linux 2>/dev/null | grep -q "NEEDED"; then
    echo "[FAIL] ref_nolibc_linux should not have DT_NEEDED shared libraries!" >&2
    exit 1
fi

echo "[PASS] Day 01 Reference Binaries (Preprocessor + Raw _start Auxv Syscall)"

# 3. Run student drill suite
./build/ex01_reloc_probe "$STRICT"
