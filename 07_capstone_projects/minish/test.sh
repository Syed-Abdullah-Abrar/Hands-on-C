#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=== Building minish ==="
make clean
make all

echo "=== Executing minish Automated Test Cases ==="
chmod +x tests/test_cases.sh
bash tests/test_cases.sh

echo "=== minish Test Suite PASSED ==="
