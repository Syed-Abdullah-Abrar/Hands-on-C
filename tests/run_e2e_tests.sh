#!/usr/bin/env bash
# ==============================================================================
# IIT GATE CSE C Systems Lab — Master E2E Test Suite Runner
# ==============================================================================
# Orchestrates execution of the 4-tier E2E testing architecture:
#   Tier 1: Feature Coverage (Structure, deliverables, builds)
#   Tier 2: Boundary & Corner Cases (Limits, corruption, syntax)
#   Tier 3: Cross-Feature Combinations (Pipeline -> Binary -> Sanitizer, Shell)
#   Tier 4: Real-World Workloads (Code audits, rebuild lifecycle, workflows)
#
# Usage:
#   ./run_e2e_tests.sh              # Run all tiers (default)
#   ./run_e2e_tests.sh --all        # Run all tiers
#   ./run_e2e_tests.sh --tier 1     # Run Tier 1 only
#   ./run_e2e_tests.sh --tier 2     # Run Tier 2 only
#   ./run_e2e_tests.sh --tier 3     # Run Tier 3 only
#   ./run_e2e_tests.sh --tier 4     # Run Tier 4 only
#   ./run_e2e_tests.sh --verbose    # Detailed subtest output
#   ./run_e2e_tests.sh --summary    # Show compact summary only
# ==============================================================================

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
CLAB_DIR="$REPO_ROOT/C-lab"

TIER_SELECTION="ALL"
VERBOSE=0
SUMMARY_ONLY=0

show_help() {
    cat << 'EOF'
IIT GATE CSE C Systems Lab — Master E2E Test Suite Runner

Usage:
  ./run_e2e_tests.sh [OPTIONS]

Options:
  --all            Execute all 4 test tiers (default)
  --tier N         Execute specific test tier (1, 2, 3, or 4)
  -v, --verbose    Show verbose output from all subtests
  -s, --summary    Show only the executive summary dashboard
  -h, --help       Display this help message and exit

Test Tiers:
  Tier 1: Feature Coverage (README, setup_check, modules 1-7, labs 01-06, capstones)
  Tier 2: Boundary & Corner Cases (zero/extreme allocations, CRC detection, minish syntax)
  Tier 3: Cross-Feature Combinations (toolchain -> binutils, shell pipes, allocator stress)
  Tier 4: Real-World Workloads (curriculum snippet compile/run, clean rebuilds, workflows)

Exit Status:
  0  All executed tiers passed successfully.
  1  One or more executed tiers failed.
  2  Invalid command-line arguments.
EOF
}

# Parse command line arguments
while [ $# -gt 0 ]; do
    case "$1" in
        --all)
            TIER_SELECTION="ALL"
            shift
            ;;
        --tier)
            if [ -n "${2:-}" ] && [[ "$2" =~ ^[1-4]$ ]]; then
                TIER_SELECTION="$2"
                shift 2
            else
                echo "Error: --tier requires an argument between 1 and 4." >&2
                exit 2
            fi
            ;;
        -v|--verbose)
            VERBOSE=1
            shift
            ;;
        -s|--summary)
            SUMMARY_ONLY=1
            shift
            ;;
        -h|--help)
            show_help
            exit 0
            ;;
        *)
            echo "Unknown option: $1" >&2
            show_help
            exit 2
            ;;
    esac
done

# Colors
if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
    RED='\033[0;31m'
    GREEN='\033[0;32m'
    YELLOW='\033[1;33m'
    BLUE='\033[0;34m'
    CYAN='\033[0;36m'
    BOLD='\033[1m'
    NC='\033[0m'
else
    RED=''
    GREEN=''
    YELLOW=''
    BLUE=''
    CYAN=''
    BOLD=''
    NC=''
fi

TIER_SCRIPTS=(
    "1:$SCRIPT_DIR/test_tier1_features.sh:Tier 1: Feature Coverage"
    "2:$SCRIPT_DIR/test_tier2_boundaries.sh:Tier 2: Boundary & Corner Cases"
    "3:$SCRIPT_DIR/test_tier3_combinations.sh:Tier 3: Cross-Feature Combinations"
    "4:$SCRIPT_DIR/test_tier4_workloads.sh:Tier 4: Real-World Workloads"
)

declare -A TIER_STATUS
declare -A TIER_DURATION
MASTER_START_TIME=$(date +%s)
OVERALL_SUCCESS=1

echo -e "${BOLD}================================================================================${NC}"
echo -e "${BOLD}         IIT GATE CSE C Systems Lab — Master E2E Test Suite Runner              ${NC}"
echo -e "${BOLD}================================================================================${NC}"
echo "Execution Mode: $TIER_SELECTION | Verbose: $VERBOSE | Summary Only: $SUMMARY_ONLY"
echo "Repository Root: $REPO_ROOT"
echo "Start Timestamp: $(date -u +"%Y-%m-%dT%H:%M:%SZ")"
echo ""

run_tier() {
    local tier_id="$1"
    local script_path="$2"
    local title="$3"

    echo -e "${BOLD}${CYAN}>>> Executing $title <<<${NC}"

    if [ ! -f "$script_path" ]; then
        echo -e "${RED}[ERROR] Test script not found: $script_path${NC}"
        TIER_STATUS["$tier_id"]="MISSING"
        TIER_DURATION["$tier_id"]="0s"
        OVERALL_SUCCESS=0
        return 1
    fi

    if [ ! -x "$script_path" ]; then
        chmod +x "$script_path"
    fi

    local t_start
    t_start=$(date +%s)

    local flags=()
    [ $VERBOSE -eq 1 ] && flags+=("--verbose")

    set +e
    if [ $SUMMARY_ONLY -eq 1 ]; then
        local out
        out=$("$script_path" "${flags[@]}" 2>&1)
        local rc=$?
    else
        "$script_path" "${flags[@]}"
        local rc=$?
    fi
    set -u

    local t_end
    t_end=$(date +%s)
    local duration=$((t_end - t_start))
    TIER_DURATION["$tier_id"]="${duration}s"

    if [ $rc -eq 0 ]; then
        TIER_STATUS["$tier_id"]="PASSED"
        echo -e "${GREEN}[RESULT] $title: PASSED (${duration}s)${NC}"
    else
        TIER_STATUS["$tier_id"]="FAILED"
        echo -e "${RED}[RESULT] $title: FAILED (Exit Code: $rc, ${duration}s)${NC}"
        OVERALL_SUCCESS=0
    fi
    echo ""
    return $rc
}

# Execute Selected Tiers
for item in "${TIER_SCRIPTS[@]}"; do
    tid="${item%%:*}"
    rest="${item#*:}"
    spath="${rest%%:*}"
    ttitle="${rest#*:}"

    if [ "$TIER_SELECTION" = "ALL" ] || [ "$TIER_SELECTION" = "$tid" ]; then
        run_tier "$tid" "$spath" "$ttitle" || true
    else
        TIER_STATUS["$tid"]="SKIPPED"
        TIER_DURATION["$tid"]="—"
    fi
done

MASTER_END_TIME=$(date +%s)
TOTAL_DURATION=$((MASTER_END_TIME - MASTER_START_TIME))

# Print Final Summary Dashboard
echo -e "${BOLD}================================================================================${NC}"
echo -e "${BOLD}                        E2E MASTER TEST SUITE SUMMARY                           ${NC}"
echo -e "${BOLD}================================================================================${NC}"
printf "%-10s %-45s %-12s %-10s\n" "Tier" "Description" "Status" "Duration"
echo "--------------------------------------------------------------------------------"

for item in "${TIER_SCRIPTS[@]}"; do
    tid="${item%%:*}"
    rest="${item#*:}"
    ttitle="${rest#*:}"
    status="${TIER_STATUS[$tid]:-NOT RUN}"
    dur="${TIER_DURATION[$tid]:-0s}"

    if [ "$status" = "PASSED" ]; then
        printf "%-10s %-45s ${GREEN}%-12s${NC} %-10s\n" "Tier $tid" "$ttitle" "$status" "$dur"
    elif [ "$status" = "FAILED" ]; then
        printf "%-10s %-45s ${RED}%-12s${NC} %-10s\n" "Tier $tid" "$ttitle" "$status" "$dur"
    elif [ "$status" = "SKIPPED" ]; then
        printf "%-10s %-45s ${YELLOW}%-12s${NC} %-10s\n" "Tier $tid" "$ttitle" "$status" "$dur"
    else
        printf "%-10s %-45s %-12s %-10s\n" "Tier $tid" "$ttitle" "$status" "$dur"
    fi
done

echo "--------------------------------------------------------------------------------"
echo "Total Execution Time: ${TOTAL_DURATION}s"

if [ $OVERALL_SUCCESS -eq 1 ]; then
    echo -e "${BOLD}${GREEN}FINAL VERDICT: ALL EXECUTED TEST TIERS PASSED [OK]${NC}"
    exit 0
else
    echo -e "${BOLD}${RED}FINAL VERDICT: ONE OR MORE TEST TIERS FAILED [FAIL]${NC}"
    exit 1
fi
