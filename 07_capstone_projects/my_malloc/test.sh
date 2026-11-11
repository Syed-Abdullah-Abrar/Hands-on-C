#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=== Building my_malloc and Unit Tests ==="
make clean
make all

echo "=== Executing my_malloc Test Suite ==="
./tests/test_my_malloc

echo "=== my_malloc Test Suite PASSED ==="
