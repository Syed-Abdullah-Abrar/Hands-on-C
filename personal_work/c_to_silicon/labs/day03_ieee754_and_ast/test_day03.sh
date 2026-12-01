#!/usr/bin/env bash
set -euo pipefail

STRICT="${1:-0}"
cd "$(dirname "${BASH_SOURCE[0]}")"

./build/ref_ieee754_probe >/dev/null
echo "[PASS] Day 03 Reference Binary (IEEE 754 Anatomy, ULP @ 2^24 & NaN Probe)"

./build/ex03_fp_and_ast "$STRICT"
