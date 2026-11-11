#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

TOTAL_SUITES=3
SUITES_PASSED=0

echo "=========================================================="
echo "    IIT GATE CSE Linux C Systems Lab: Capstone Suite       "
echo "=========================================================="

# Suite 1: my_malloc
echo ""
echo ">>> Running Capstone 1: my_malloc Test Suite <<<"
if (cd my_malloc && bash test.sh); then
    SUITES_PASSED=$((SUITES_PASSED + 1))
    echo ">>> Capstone 1 (my_malloc): SUCCESS <<<"
else
    echo ">>> Capstone 1 (my_malloc): FAILED <<<"
fi

# Suite 2: minish
echo ""
echo ">>> Running Capstone 2: minish Test Suite <<<"
if (cd minish && bash test.sh); then
    SUITES_PASSED=$((SUITES_PASSED + 1))
    echo ">>> Capstone 2 (minish): SUCCESS <<<"
else
    echo ">>> Capstone 2 (minish): FAILED <<<"
fi

# Suite 3: kv_store
echo ""
echo ">>> Running Capstone 3: kv_store Test Suite <<<"
if (cd kv_store && bash test.sh); then
    SUITES_PASSED=$((SUITES_PASSED + 1))
    echo ">>> Capstone 3 (kv_store): SUCCESS <<<"
else
    echo ">>> Capstone 3 (kv_store): FAILED <<<"
fi

echo ""
echo "=========================================================="
echo " Master Capstone Verification: $SUITES_PASSED / $TOTAL_SUITES Suites Passed."
echo "=========================================================="

if [ "$SUITES_PASSED" -eq "$TOTAL_SUITES" ]; then
    echo "ALL CAPSTONE SYSTEMS PROJECTS VERIFIED SUCCESSFULLY."
    exit 0
else
    echo "SOME CAPSTONE SYSTEMS PROJECTS FAILED."
    exit 1
fi
