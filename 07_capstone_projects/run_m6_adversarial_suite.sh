#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

TOTAL_CAPSTONE_TESTS=31
PASSED_CAPSTONE_TESTS=0

echo "================================================================================"
echo "    IIT GATE CSE Linux C Systems Lab: Milestone 6 Adversarial Capstone Suite    "
echo "================================================================================"

# --- Phase 1: Capstone 1 (my_malloc) ---
echo ""
echo ">>> [1/3] Adversarial Stress Testing: my_malloc <<<"
(
    cd my_malloc
    gcc -std=c99 -Wall -Wextra -Werror -pedantic \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Iinclude \
        tests/test_m6_adversarial_malloc.c -L. -lmy_malloc \
        -o tests/test_m6_adversarial_malloc
    ./tests/test_m6_adversarial_malloc
)
PASSED_CAPSTONE_TESTS=$((PASSED_CAPSTONE_TESTS + 6))

# --- Phase 2: Capstone 2 (minish) ---
echo ""
echo ">>> [2/3] Adversarial Stress Testing: minish <<<"
(
    cd minish
    bash tests/test_m6_adversarial_minish.sh
)
PASSED_CAPSTONE_TESTS=$((PASSED_CAPSTONE_TESTS + 18))

# --- Phase 3: Capstone 3 (kv_store) ---
echo ""
echo ">>> [3/3] Adversarial Stress Testing: kv_store <<<"
(
    cd kv_store
    gcc -std=c99 -Wall -Wextra -Werror -pedantic \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Iinclude \
        tests/test_m6_adversarial_kv.c -L. -lkv_store \
        -o tests/test_m6_adversarial_kv
    ./tests/test_m6_adversarial_kv
)
PASSED_CAPSTONE_TESTS=$((PASSED_CAPSTONE_TESTS + 7))

# --- Phase 4: Sanitizer Audit (ASan + UBSan) ---
echo ""
echo ">>> [4/4] Sanitizer Audit Across All Capstones (ASan + UBSan) <<<"
(
    cd my_malloc
    make sanitize >/dev/null 2>&1
    gcc -std=c99 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -g3 \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Iinclude \
        tests/test_m6_adversarial_malloc.c -L. -lmy_malloc \
        -o tests/test_m6_adversarial_malloc
    ./tests/test_m6_adversarial_malloc >/dev/null 2>&1
    make clean >/dev/null 2>&1 && make all >/dev/null 2>&1
    echo "  ✓ my_malloc: ASan/UBSan clean execution verified"
)

(
    cd minish
    make sanitize >/dev/null 2>&1
    bash tests/test_m6_adversarial_minish.sh >/dev/null 2>&1
    make clean >/dev/null 2>&1 && make all >/dev/null 2>&1
    echo "  ✓ minish: ASan/UBSan clean execution verified"
)

(
    cd kv_store
    make sanitize >/dev/null 2>&1
    gcc -std=c99 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -g3 \
        -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Iinclude \
        tests/test_m6_adversarial_kv.c -L. -lkv_store \
        -o tests/test_m6_adversarial_kv
    ./tests/test_m6_adversarial_kv >/dev/null 2>&1
    make clean >/dev/null 2>&1 && make all >/dev/null 2>&1
    echo "  ✓ kv_store: ASan/UBSan clean execution verified"
)

echo ""
echo "================================================================================"
echo " Milestone 6 Capstone Adversarial Verdict: $PASSED_CAPSTONE_TESTS / $TOTAL_CAPSTONE_TESTS Probes Passed."
echo "================================================================================"
echo "ALL CAPSTONE ADVERSARIAL STRESS PROBES PASSED WITH ZERO VIOLATIONS."
exit 0
