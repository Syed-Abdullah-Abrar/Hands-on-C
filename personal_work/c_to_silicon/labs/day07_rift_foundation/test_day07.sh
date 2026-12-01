#!/usr/bin/env bash
set -euo pipefail

STRICT="${1:-0}"
cd "$(dirname "${BASH_SOURCE[0]}")"

# Verify Big-Endian AArch64 assembly emitted hardware `rev` byte-reverse instruction
if ! grep -E "\brev\b" ./build/isa/rift_endian_aarch64_be-linux-gnu.s >/dev/null; then
    echo "[FAIL] Expected Big-Endian aarch64_be target to emit `rev` in rift_endian!" >&2
    exit 1
fi

./build/test_rift_m2 "$STRICT"
