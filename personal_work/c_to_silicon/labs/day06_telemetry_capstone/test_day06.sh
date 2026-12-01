#!/usr/bin/env bash
set -euo pipefail

STRICT="${1:-0}"
cd "$(dirname "${BASH_SOURCE[0]}")"

# Verify automatic header dependency files (.d) were emitted by -MMD -MP
if [[ ! -f ./build/telemetry.d ]] || ! grep -q "telemetry.h" ./build/telemetry.d; then
    echo "[FAIL] Expected -MMD -MP dependency file build/telemetry.d referencing telemetry.h!" >&2
    exit 1
fi

echo "[PASS] Day 06 Multi-File Build & -MMD -MP Dependency Graph Verified"
./build/test_telemetry "$STRICT"
