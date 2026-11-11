#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MALLOC_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

TMP_DIR="$(mktemp -d /tmp/malloc_adv_probe_XXXXXX)"
trap 'rm -rf "$TMP_DIR"' EXIT

EXTRA_CFLAGS=""
if nm "$MALLOC_DIR/libmy_malloc.a" 2>/dev/null | grep -q "__asan"; then
    EXTRA_CFLAGS="-fsanitize=address,undefined -g3"
fi

# Compile probe binary
gcc -std=c99 -Wall -Wextra -Werror -pedantic \
    -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE $EXTRA_CFLAGS \
    -I"$MALLOC_DIR/include" \
    "$SCRIPT_DIR/adversarial_probe_malloc.c" \
    -L"$MALLOC_DIR" -lmy_malloc \
    -o "$TMP_DIR/adversarial_probe_malloc"

"$TMP_DIR/adversarial_probe_malloc"
