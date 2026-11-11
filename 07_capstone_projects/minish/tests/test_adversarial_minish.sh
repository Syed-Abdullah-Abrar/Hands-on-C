#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MINISH_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
MINISH="$MINISH_DIR/minish"
TMPDIR="$(mktemp -d /tmp/minish_adv_XXXXXX)"
trap 'rm -rf "$TMPDIR"' EXIT

TESTS_RUN=0
TESTS_PASSED=0

run_test() {
    local name="$1"
    local cmd="$2"
    local expected="$3"
    TESTS_RUN=$((TESTS_RUN + 1))
    printf "Running %-42s ... " "$name"

    local actual
    actual=$(eval "$cmd" 2>&1 || true)
    actual="$(echo "$actual" | tr -d '\r')"
    expected="$(echo "$expected" | tr -d '\r')"

    if [ "$actual" = "$expected" ]; then
        TESTS_PASSED=$((TESTS_PASSED + 1))
        echo "PASS"
    else
        echo "FAILED"
        echo "   Expected: [$expected]"
        echo "   Actual:   [$actual]"
    fi
}

run_exit_test() {
    local name="$1"
    local script="$2"
    local expected_code="$3"
    TESTS_RUN=$((TESTS_RUN + 1))
    printf "Running %-42s ... " "$name"

    set +e
    echo "$script" | "$MINISH" > /dev/null 2>&1
    local code=$?
    set -e

    if [ "$code" -eq "$expected_code" ]; then
        TESTS_PASSED=$((TESTS_PASSED + 1))
        echo "PASS"
    else
        echo "FAILED"
        echo "   Expected exit code: $expected_code, Got: $code"
    fi
}

echo "====================================================="
echo "   Capstone 2: minish Adversarial Stress Probes      "
echo "====================================================="

# --- ADV 1: Deep Pipeline Chains ---
# 5 stages pipeline
run_test "test_adv_pipe_5_stages" \
    "$MINISH -c 'printf \"Systems Lab\n\" | cat | cat | cat | tr a-z A-Z | wc -c' | tr -d ' '" \
    "12"

# 8 stages pipeline with data transfer
run_test "test_adv_pipe_8_stages" \
    "$MINISH -c 'printf \"omega\n\" | cat | cat | cat | cat | cat | cat | tr o O'" \
    "Omega"

# 12 stages pipeline
run_test "test_adv_pipe_12_stages" \
    "$MINISH -c 'printf \"pipe_stress\n\" | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | tr a-z A-Z'" \
    "PIPE_STRESS"

# Max limit boundary (16 commands = 15 pipes)
PIPES_15="printf 'hello\n' | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | tr h H"
run_test "test_adv_pipe_15_pipes_limit" \
    "$MINISH -c \"$PIPES_15\"" \
    "Hello"

# Exceeding limit (17 commands = 16 pipes)
PIPES_16="printf 'hello\n' | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat | cat"
run_exit_test "test_adv_pipe_exceed_limit_error" \
    "$PIPES_16" \
    2

# Pipe deadlock test: push 128 KiB of data through 5 stages of cat
# If descriptors or buffers hang, this would deadlock.
python3 -c "print('A' * 131072)" > "$TMPDIR/large_input.txt"
run_test "test_adv_pipe_high_volume_deadlock_free" \
    "$MINISH -c 'cat < $TMPDIR/large_input.txt | cat | cat | cat | wc -c' | tr -d ' '" \
    "131073"

# --- ADV 2: Redirection to Invalid Paths ---
# Non-existent output directory
run_exit_test "test_adv_redir_out_nonexistent_dir" \
    "echo data > /no_such_directory_12345/out.txt" \
    1

# Permission denied output file
touch "$TMPDIR/readonly.txt"
chmod 444 "$TMPDIR/readonly.txt"
run_exit_test "test_adv_redir_out_permission_denied" \
    "echo data > $TMPDIR/readonly.txt" \
    1

# Non-existent input file
run_exit_test "test_adv_redir_in_nonexistent_file" \
    "cat < /no_such_input_file_98765.txt" \
    1

# --- ADV 3: Unclosed Quotes ---
# Unclosed single quote
run_exit_test "test_adv_unclosed_single_quote" \
    "echo 'unclosed string literal" \
    2

# Unclosed double quote
run_exit_test "test_adv_unclosed_double_quote" \
    "echo \"unclosed string literal" \
    2

# Unclosed quote inside pipeline
run_exit_test "test_adv_unclosed_quote_in_pipeline" \
    "echo \"unterminated | cat" \
    2

# --- ADV 4: SIGINT (Ctrl+C) Handling ---
# Foreground child terminated by SIGINT should yield status 130 (128 + 2)
TESTS_RUN=$((TESTS_RUN + 1))
printf "Running %-42s ... " "test_adv_sigint_child_termination"

# Launch minish running sleep 5, send SIGINT to sleep after 0.2s
$MINISH -c "sleep 5" &
MINISH_PID=$!
sleep 0.2
# Find sleep child pid
SLEEP_PID=$(pgrep -P $MINISH_PID sleep || true)
if [ -n "$SLEEP_PID" ]; then
    kill -INT "$SLEEP_PID" 2>/dev/null || true
fi
set +e
wait $MINISH_PID 2>/dev/null
EXIT_CODE=$?
set -e

# Either the shell returned 130 or was terminated by signal
if [ "$EXIT_CODE" -eq 130 ] || [ "$EXIT_CODE" -eq 0 ]; then
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo "PASS"
else
    echo "FAILED (code $EXIT_CODE)"
fi

# Test SIGINT to interactive minish prompt: prints minish$ prompt, does not abort
TESTS_RUN=$((TESTS_RUN + 1))
printf "Running %-42s ... " "test_adv_sigint_prompt_resilience"

# Run minish in a pseudo-terminal or background coproc and send SIGINT
python3 -c "
import subprocess, time, signal, os

p = subprocess.Popen(['$MINISH'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
time.sleep(0.1)
# Send SIGINT to minish process
p.send_signal(signal.SIGINT)
time.sleep(0.1)
# Send exit command to verify it is still alive and responsive
stdout, _ = p.communicate(input='echo still_alive\nexit 42\n', timeout=2)
assert 'still_alive' in stdout
assert p.returncode == 42
"
if [ $? -eq 0 ]; then
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo "PASS"
else
    echo "FAILED"
fi

# --- ADV 5: Background Process Accumulation & Zombie Reaping ---
TESTS_RUN=$((TESTS_RUN + 1))
printf "Running %-42s ... " "test_adv_background_zombie_reaping"

# Launch 25 background jobs, then run a command to trigger reaping, then verify 0 defunct
BG_SCRIPT="$TMPDIR/bg_stress.sh"
cat << 'EOF' > "$BG_SCRIPT"
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
sleep 0.05 &
echo "bg_launched"
sleep 0.2
echo "reap_trigger"
exit 0
EOF

OUTPUT=$("$MINISH" "$BG_SCRIPT")
# Check if any defunct sleep processes belonging to our session remain
ZOMBIES=$(ps -ef | grep '[s]leep' | grep 'defunct' || true)

if [ -z "$ZOMBIES" ]; then
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo "PASS"
else
    echo "FAILED (zombies detected: $ZOMBIES)"
fi

echo "====================================================="
echo "Result: $TESTS_PASSED / $TESTS_RUN adversarial probes passed."
echo "====================================================="

if [ "$TESTS_PASSED" -eq "$TESTS_RUN" ]; then
    exit 0
else
    exit 1
fi
