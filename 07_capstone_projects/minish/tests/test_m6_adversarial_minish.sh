#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MINISH_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
MINISH="$MINISH_DIR/minish"

TMP_DIR="$(mktemp -d /tmp/minish_m6_adv_XXXXXX)"
trap 'rm -rf "$TMP_DIR"' EXIT

TESTS_RUN=0
TESTS_PASSED=0

assert_exit_code() {
    local test_name="$1"
    local cmd_input="$2"
    local expected_code="$3"
    TESTS_RUN=$((TESTS_RUN + 1))
    printf "[M6-MINISH %02d] %-52s ... " "$TESTS_RUN" "$test_name"

    set +e
    echo "$cmd_input" | "$MINISH" >/dev/null 2>&1
    local actual_code=$?
    set -e

    if [ "$actual_code" -eq "$expected_code" ]; then
        TESTS_PASSED=$((TESTS_PASSED + 1))
        echo "PASS"
    else
        echo "FAILED (Expected: $expected_code, Got: $actual_code)"
    fi
}

assert_output_equals() {
    local test_name="$1"
    local cmd_string="$2"
    local expected_out="$3"
    TESTS_RUN=$((TESTS_RUN + 1))
    printf "[M6-MINISH %02d] %-52s ... " "$TESTS_RUN" "$test_name"

    local actual_out
    actual_out=$("$MINISH" -c "$cmd_string" 2>/dev/null || true)
    actual_out="$(echo "$actual_out" | tr -d '\r')"
    expected_out="$(echo "$expected_out" | tr -d '\r')"

    if [ "$actual_out" = "$expected_out" ]; then
        TESTS_PASSED=$((TESTS_PASSED + 1))
        echo "PASS"
    else
        echo "FAILED (Expected: [$expected_out], Got: [$actual_out])"
    fi
}

echo "========================================================"
echo "   Milestone 6 Adversarial Challenge: minish Suite      "
echo "========================================================"

# 1. Syntax Errors & Exit Code 2
assert_exit_code "test_syntax_unclosed_single_quote" "echo 'hello world" 2
assert_exit_code "test_syntax_unclosed_double_quote" 'echo "hello world' 2
assert_exit_code "test_syntax_empty_pipe" "|" 2
assert_exit_code "test_syntax_leading_pipe" "| ls" 2
assert_exit_code "test_syntax_trailing_pipe" "ls |" 2
assert_exit_code "test_syntax_double_pipe" "echo a | | cat" 2
assert_exit_code "test_syntax_missing_redir_in" "cat <" 2
assert_exit_code "test_syntax_missing_redir_out" "echo a >" 2
assert_exit_code "test_syntax_missing_redir_append" "echo a >>" 2

# 2. Sequential Redirection Behavior
TESTS_RUN=$((TESTS_RUN + 1))
printf "[M6-MINISH %02d] %-52s ... " "$TESTS_RUN" "test_sequential_redirections"
"$MINISH" -c "echo 'multi_dest' > $TMP_DIR/f1.txt > $TMP_DIR/f2.txt > $TMP_DIR/f3.txt"
if [ ! -s "$TMP_DIR/f1.txt" ] && [ ! -s "$TMP_DIR/f2.txt" ] && grep -q "multi_dest" "$TMP_DIR/f3.txt"; then
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo "PASS"
else
    echo "FAILED"
fi

# 3. Append Redirection Accumulation
TESTS_RUN=$((TESTS_RUN + 1))
printf "[M6-MINISH %02d] %-52s ... " "$TESTS_RUN" "test_append_redirection_accumulation"
"$MINISH" -c "echo 'line1' > $TMP_DIR/app.txt"
"$MINISH" -c "echo 'line2' >> $TMP_DIR/app.txt"
"$MINISH" -c "echo 'line3' >> $TMP_DIR/app.txt"
LINES=$(wc -l < "$TMP_DIR/app.txt" | tr -d ' ')
if [ "$LINES" -eq 3 ]; then
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo "PASS"
else
    echo "FAILED (Expected 3 lines, Got $LINES)"
fi

# 4. Simultaneous Input and Output Redirection
TESTS_RUN=$((TESTS_RUN + 1))
printf "[M6-MINISH %02d] %-52s ... " "$TESTS_RUN" "test_simultaneous_in_out_redir"
"$MINISH" -c "cat < $TMP_DIR/app.txt > $TMP_DIR/copy.txt"
LINES=$(wc -l < "$TMP_DIR/copy.txt" | tr -d ' ')
if [ "$LINES" -eq 3 ]; then
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo "PASS"
else
    echo "FAILED"
fi

# 5. Deep Multi-stage Pipeline Execution
assert_output_equals "test_deep_6_stage_pipeline" \
    "printf 'GATE_CSE_EXAM\n' | cat | cat | tr A-Z a-z | tr _ - | cat" \
    "gate-cse-exam"

# 6. High-volume Data Flow Through Multi-stage Pipeline (Deadlock-free)
TESTS_RUN=$((TESTS_RUN + 1))
printf "[M6-MINISH %02d] %-52s ... " "$TESTS_RUN" "test_high_volume_pipeline_throughput"
python3 -c "print('X' * 65536)" > "$TMP_DIR/large_input.txt"
BYTES=$("$MINISH" -c "cat < $TMP_DIR/large_input.txt | cat | cat | cat | wc -c" | tr -d ' ')
if [ "$BYTES" -eq 65537 ]; then
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo "PASS"
else
    echo "FAILED (Expected 65537 bytes, Got: $BYTES)"
fi

# 7. Exit Code Preservation
assert_exit_code "test_builtin_exit_code_0" "exit 0" 0
assert_exit_code "test_builtin_exit_code_42" "exit 42" 42
assert_exit_code "test_builtin_exit_code_invalid" "exit not_a_number" 2
assert_exit_code "test_external_exit_code_preservation" "sh -c 'exit 77'" 77

echo "========================================================"
echo "Result: $TESTS_PASSED / $TESTS_RUN tests passed."
echo "========================================================"

if [ "$TESTS_PASSED" -eq "$TESTS_RUN" ]; then
    exit 0
else
    exit 1
fi
