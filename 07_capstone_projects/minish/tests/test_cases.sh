#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MINISH_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
MINISH="$MINISH_DIR/minish"
TMPDIR="$(mktemp -d /tmp/minish_test_XXXXXX)"
trap 'rm -rf "$TMPDIR"' EXIT

TESTS_RUN=0
TESTS_PASSED=0

run_test() {
    local name="$1"
    local cmd="$2"
    local expected="$3"
    TESTS_RUN=$((TESTS_RUN + 1))
    printf "Running %-35s ... " "$name"

    local actual
    actual=$(eval "$cmd" 2>&1 || true)
    # Trim trailing newlines and whitespace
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
    printf "Running %-35s ... " "$name"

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

echo "========================================="
echo "      Capstone 2: minish Test Suite      "
echo "========================================="

# S1: Simple external command
run_test "test_simple_echo" "$MINISH -c 'echo Hello Unix'" "Hello Unix"

# S2: Builtin pwd
CURRENT_PWD="$(pwd -P)"
run_test "test_builtin_pwd" "$MINISH -c 'pwd'" "$CURRENT_PWD"

# S3: Builtin cd state
run_test "test_builtin_cd" "printf 'cd /tmp\npwd\n' | $MINISH" "/tmp"

# S4: Builtin cd non-existent directory
run_test "test_builtin_cd_invalid" "$MINISH -c 'cd /non_existent_directory_xyz123'" "minish: cd: /non_existent_directory_xyz123: No such file or directory"

# S5: Builtin exit with custom status code
run_exit_test "test_builtin_exit_code" "exit 37" 37

# S6: Output redirection (truncate)
echo "dummy" > "$TMPDIR/out.txt"
run_test "test_output_redirect" "$MINISH -c 'echo Systems Lab > $TMPDIR/out.txt' && cat $TMPDIR/out.txt" "Systems Lab"

# S7: Input redirection
echo "Redirection Input Data" > "$TMPDIR/in.txt"
run_test "test_input_redirect" "$MINISH -c 'cat < $TMPDIR/in.txt'" "Redirection Input Data"

# S8: Output append redirection (>>)
echo "Line 1" > "$TMPDIR/append.txt"
run_test "test_append_redirect" "$MINISH -c 'echo Line 2 >> $TMPDIR/append.txt' && cat $TMPDIR/append.txt" "$(printf 'Line 1\nLine 2')"

# S9: 2-stage pipeline
run_test "test_two_stage_pipe" "$MINISH -c 'printf \"orange\napple\nbanana\n\" | sort'" "$(printf 'apple\nbanana\norange')"

# S10: 3-stage pipeline
run_test "test_three_stage_pipe" "$MINISH -c 'printf \"a\nb\nc\n\" | grep -v b | wc -l' | tr -d ' '" "2"

# S11: Double quotes space preservation
run_test "test_double_quotes" "$MINISH -c 'echo \"foo    bar   baz\"'" "foo    bar   baz"

# S12: Single quotes preservation
run_test "test_single_quotes" "$MINISH -c \"echo 'literal    spaces'\"" "literal    spaces"

# S13: Background job execution
run_test "test_background_job" "printf 'sleep 0.05 &\necho immediate\n' | $MINISH | grep immediate" "immediate"

# S14: Syntax error check (leading pipe)
run_exit_test "test_syntax_error_pipe" "| cat" 2

# S15: Syntax error check (unclosed quote)
run_exit_test "test_syntax_error_quote" "echo 'unclosed" 2

# S16: Script batch execution
cat << 'EOF' > "$TMPDIR/batch.sh"
echo step1
echo step2
echo step3
EOF
run_test "test_batch_script" "$MINISH $TMPDIR/batch.sh" "$(printf 'step1\nstep2\nstep3')"

# S17: Builtin pwd with deep directory path (>1024 characters)
DEEP_DIR="$TMPDIR"
for i in $(seq 1 25); do
    DEEP_DIR="$DEEP_DIR/path_component_padding_string_level_number_$i"
done
mkdir -p "$DEEP_DIR"
run_test "test_deep_directory_pwd" "(cd $DEEP_DIR && $MINISH -c 'pwd')" "$DEEP_DIR"

echo "========================================="
echo "Result: $TESTS_PASSED / $TESTS_RUN tests passed."
echo "========================================="

if [ "$TESTS_PASSED" -eq "$TESTS_RUN" ]; then
    exit 0
else
    exit 1
fi
