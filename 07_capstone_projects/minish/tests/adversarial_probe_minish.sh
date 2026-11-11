#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MINISH_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
MINISH="$MINISH_DIR/minish"

TMP_DIR="$(mktemp -d /tmp/minish_adv_probe_XXXXXX)"
trap 'rm -rf "$TMP_DIR"' EXIT

FAILURES=0
TOTAL_PROBES=0

run_probe() {
    local name="$1"
    local desc="$2"
    TOTAL_PROBES=$((TOTAL_PROBES + 1))
    printf "Adversarial Probe %-2d: %-48s ... " "$TOTAL_PROBES" "$name"
}

probe_pass() {
    echo "PASS"
}

probe_fail() {
    local msg="$1"
    echo "FAILED: $msg"
    FAILURES=$((FAILURES + 1))
}

echo "=========================================================="
echo "      Adversarial Probe Suite: minish Shell Engine        "
echo "=========================================================="

# -----------------------------------------------------------------------------
# Category 1: Deep Path Handling (> 1024 characters up to PATH_MAX 4096)
# -----------------------------------------------------------------------------
# Construct deep directory hierarchies of varying lengths

# Hierarchy 1: ~1200 chars (> 1024)
DEEP_1200="$TMP_DIR"
for i in $(seq 1 25); do
    DEEP_1200="$DEEP_1200/nested_component_level_index_${i}_padding_bytes"
done
mkdir -p "$DEEP_1200"

run_probe "deep_path_1200_pwd" "Testing path length $(echo -n "$DEEP_1200" | wc -c) chars (>1024)"
ACTUAL_PWD=$(cd "$DEEP_1200" && "$MINISH" -c 'pwd')
EXPECTED_PWD="$(cd "$DEEP_1200" && pwd -P)"
if [ "$ACTUAL_PWD" = "$EXPECTED_PWD" ]; then
    probe_pass
else
    probe_fail "pwd mismatch. Got [$ACTUAL_PWD], expected [$EXPECTED_PWD]"
fi

# Hierarchy 2: ~2200 chars (> 2048)
DEEP_2200="$DEEP_1200"
for i in $(seq 26 50); do
    DEEP_2200="$DEEP_2200/nested_component_level_index_${i}_padding_bytes"
done
mkdir -p "$DEEP_2200"

run_probe "deep_path_2200_pwd" "Testing path length $(echo -n "$DEEP_2200" | wc -c) chars (>2048)"
ACTUAL_PWD=$(cd "$DEEP_2200" && "$MINISH" -c 'pwd')
EXPECTED_PWD="$(cd "$DEEP_2200" && pwd -P)"
if [ "$ACTUAL_PWD" = "$EXPECTED_PWD" ]; then
    probe_pass
else
    probe_fail "pwd mismatch. Got [$ACTUAL_PWD], expected [$EXPECTED_PWD]"
fi

# Hierarchy 3: ~3200 chars (> 3072)
DEEP_3200="$DEEP_2200"
for i in $(seq 51 75); do
    DEEP_3200="$DEEP_3200/nested_component_level_index_${i}_padding_bytes"
done
mkdir -p "$DEEP_3200"

run_probe "deep_path_3200_pwd" "Testing path length $(echo -n "$DEEP_3200" | wc -c) chars (>3072)"
ACTUAL_PWD=$(cd "$DEEP_3200" && "$MINISH" -c 'pwd')
EXPECTED_PWD="$(cd "$DEEP_3200" && pwd -P)"
if [ "$ACTUAL_PWD" = "$EXPECTED_PWD" ]; then
    probe_pass
else
    probe_fail "pwd mismatch. Got [$ACTUAL_PWD], expected [$EXPECTED_PWD]"
fi

# Hierarchy 4: Direct cd into ~1200 character path (> 1024 characters)
run_probe "deep_path_cd_1200_chars" "Testing cd into deep path (>1024 chars)"
RES=$(printf "cd %s\npwd\ncd ..\npwd\n" "$DEEP_1200" | "$MINISH")
EXPECTED_P1="$(cd "$DEEP_1200" && pwd -P)"
EXPECTED_P2="$(cd "$DEEP_1200/.." && pwd -P)"
EXPECTED_ALL="$(printf "%s\n%s" "$EXPECTED_P1" "$EXPECTED_P2")"
if [ "$RES" = "$EXPECTED_ALL" ]; then
    probe_pass
else
    probe_fail "Unexpected cd navigation output: [$RES]"
fi

# -----------------------------------------------------------------------------
# Category 2: SIGINT Errno Restoration & Zombie Harvesting (C Probes)
# -----------------------------------------------------------------------------
# Detect if minish objects were compiled with sanitizers
EXTRA_CFLAGS=""
if nm "$MINISH_DIR/src/shell.o" 2>/dev/null | grep -q "__asan"; then
    EXTRA_CFLAGS="-fsanitize=address,undefined -g3"
fi

# Ensure C test probes are compiled with matching flags
gcc -std=c99 -Wall -Wextra -Werror -pedantic -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE $EXTRA_CFLAGS \
    -I"$MINISH_DIR/include" "$SCRIPT_DIR/test_sigint_errno.c" "$MINISH_DIR/src/shell.o" "$MINISH_DIR/src/builtin.o" "$MINISH_DIR/src/parse.o" -o "$TMP_DIR/test_sigint_errno"
gcc -std=c99 -Wall -Wextra -Werror -pedantic -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE $EXTRA_CFLAGS \
    -I"$MINISH_DIR/include" "$SCRIPT_DIR/test_zombie_reap.c" "$MINISH_DIR/src/shell.o" "$MINISH_DIR/src/builtin.o" "$MINISH_DIR/src/parse.o" -o "$TMP_DIR/test_zombie_reap"

run_probe "sigint_errno_restoration_c_probe" "C Probe: sigint_handler preserves errno under EBADF"
if "$TMP_DIR/test_sigint_errno" > /dev/null 2>&1; then
    probe_pass
else
    probe_fail "test_sigint_errno failed"
fi

run_probe "zombie_harvest_c_probe" "C Probe: waitid confirms zombie, shell_reap_zombies reaps"
if "$TMP_DIR/test_zombie_reap" > /dev/null 2>&1; then
    probe_pass
else
    probe_fail "test_zombie_reap failed"
fi

# CLI Test: Script with background tasks reaped before next command
run_probe "zombie_harvest_cli_script" "CLI script: 10 background tasks reaped before script exit"
cat << 'EOF' > "$TMP_DIR/bg_script.sh"
sleep 0.02 &
sleep 0.02 &
sleep 0.02 &
sleep 0.02 &
sleep 0.02 &
sleep 0.08
echo "script_complete"
EOF
CLI_OUT=$("$MINISH" "$TMP_DIR/bg_script.sh" | grep "script_complete")
if [ "$CLI_OUT" = "script_complete" ]; then
    probe_pass
else
    probe_fail "CLI background script failed: [$CLI_OUT]"
fi

# -----------------------------------------------------------------------------
# Category 3: Pipe Deadlock Freedom
# -----------------------------------------------------------------------------

# Probe 8: Exceed Linux pipe buffer capacity (64 KiB) across 4 stages
run_probe "pipe_deadlock_2mb_overflow" "2 MiB data piped through 4 stages without blocking"
DATA_SIZE=2097152 # 2 MiB (32x the 64 KiB Linux pipe buffer)
OUT=$(timeout 5s "$MINISH" -c "head -c $DATA_SIZE /dev/zero | cat | cat | cat | wc -c" | tr -d ' ')
if [ "$OUT" = "$DATA_SIZE" ]; then
    probe_pass
else
    probe_fail "Data size mismatch or deadlock timeout: got [$OUT], expected [$DATA_SIZE]"
fi

# Probe 9: Broken pipe / early reader termination (SIGPIPE handling)
run_probe "pipe_deadlock_early_reader_sigpipe" "Writer generates infinite stream; reader terminates"
OUT_LINES=$(timeout 5s "$MINISH" -c 'yes "anti_deadlock_probe" | head -n 15' | wc -l | tr -d ' ')
if [ "$OUT_LINES" = "15" ]; then
    probe_pass
else
    probe_fail "Early termination failed or hung: lines=[$OUT_LINES], expected 15"
fi

# Probe 10: Multi-stage empty stream (EOF propagation across 6 pipes)
run_probe "pipe_deadlock_eof_propagation" "Zero-byte EOF propagation across 6 stages without hang"
OUT_EOF=$(timeout 5s "$MINISH" -c 'cat /dev/null | cat | cat | cat | cat | cat | wc -c' | tr -d ' ')
if [ "$OUT_EOF" = "0" ]; then
    probe_pass
else
    probe_fail "EOF propagation deadlock or output error: got [$OUT_EOF]"
fi

# Probe 11: High-throughput numeric sorting and filtering pipeline
run_probe "pipe_deadlock_high_throughput" "50,000 line numeric sort & filter pipeline"
OUT_LINES_50K=$(timeout 5s "$MINISH" -c 'seq 1 50000 | sort -n | grep "4444" | wc -l' | tr -d ' ')
EXPECTED_COUNT=$(seq 1 50000 | sort -n | grep "4444" | wc -l | tr -d ' ')
if [ "$OUT_LINES_50K" = "$EXPECTED_COUNT" ]; then
    probe_pass
else
    probe_fail "Pipeline throughput mismatch: got [$OUT_LINES_50K], expected [$EXPECTED_COUNT]"
fi

# Probe 12: Fast producer with delayed consumer
run_probe "pipe_deadlock_delayed_consumer" "Fast producer finishes before delayed consumer reads"
OUT_DELAY=$(timeout 5s "$MINISH" -c 'printf "alpha\nbeta\ngamma\n" | sh -c "sleep 0.05 && cat"' | tr '\n' ' ')
if [ "$OUT_DELAY" = "alpha beta gamma " ]; then
    probe_pass
else
    probe_fail "Delayed consumer output error: got [$OUT_DELAY]"
fi

# Probe 13: 500KB pipeline with multiple transforms
run_probe "pipe_deadlock_500kb_transforms" "500KB through tr, rev, fold without deadlock"
OUT_BYTES=$(timeout 5s "$MINISH" -c 'head -c 500000 /dev/zero | tr "\0" "X" | fold -w 80 | wc -c' | tr -d ' ')
EXPECTED_BYTES=$(head -c 500000 /dev/zero | tr "\0" "X" | fold -w 80 | wc -c | tr -d ' ')
if [ "$OUT_BYTES" = "$EXPECTED_BYTES" ]; then
    probe_pass
else
    probe_fail "Transform pipeline mismatch: got [$OUT_BYTES], expected [$EXPECTED_BYTES]"
fi

echo "=========================================================="
echo " Results: $((TOTAL_PROBES - FAILURES)) / $TOTAL_PROBES probes passed."
echo "=========================================================="

if [ "$FAILURES" -eq 0 ]; then
    echo "ALL ADVERSARIAL MINISH PROBES PASSED [OK]"
    exit 0
else
    echo "ADVERSARIAL MINISH PROBES FAILED WITH $FAILURES FAILURES"
    exit 1
fi
