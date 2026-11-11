#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=== Building kv_store and Test Suite ==="
make clean
make all

echo "=== Executing kv_store Unit Tests ==="
./tests/test_kv_store

echo "=== kv_store Test Suite PASSED ==="
