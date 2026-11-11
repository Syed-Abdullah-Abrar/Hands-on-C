#!/usr/bin/env bash
# ==============================================================================
# IIT GATE CSE C Systems Lab — E2E Test Suite
# Tier 1: Feature Coverage Test Harness
# ==============================================================================
# Verifies existence, complete 6-part structure of modules 1-7, ROADMAP.md,
# setup_check.sh, README.md, and make all/test across labs 01-06 and capstones 07.
# ==============================================================================

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
CLAB_DIR="$REPO_ROOT/C-lab"

VERBOSE=0
for arg in "$@"; do
    case "$arg" in
        -v|--verbose) VERBOSE=1 ;;
        *) ;;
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

TESTS_TOTAL=0
TESTS_PASSED=0
TESTS_FAILED=0
TESTS_SKIPPED=0

TMP_DIR=$(mktemp -d /tmp/e2e_tier1_XXXXXX)
trap 'rm -rf "$TMP_DIR"' EXIT INT TERM

log_info() {
    echo -e "${BLUE}[INFO]${NC} $*"
}

test_pass() {
    local name="$1"
    TESTS_TOTAL=$((TESTS_TOTAL + 1))
    TESTS_PASSED=$((TESTS_PASSED + 1))
    echo -e "  ${GREEN}✓ PASS${NC}: $name"
}

test_fail() {
    local name="$1"
    local reason="${2:-}"
    TESTS_TOTAL=$((TESTS_TOTAL + 1))
    TESTS_FAILED=$((TESTS_FAILED + 1))
    echo -e "  ${RED}✗ FAIL${NC}: $name"
    if [ -n "$reason" ]; then
        echo -e "         ${RED}Reason: $reason${NC}"
    fi
}

test_skip() {
    local name="$1"
    local reason="${2:-}"
    TESTS_TOTAL=$((TESTS_TOTAL + 1))
    TESTS_SKIPPED=$((TESTS_SKIPPED + 1))
    echo -e "  ${YELLOW}○ SKIP${NC}: $name ($reason)"
}

echo -e "${BOLD}================================================================${NC}"
echo -e "${BOLD}  IIT GATE CSE C Systems Lab — Tier 1: Feature Coverage Suite   ${NC}"
echo -e "${BOLD}================================================================${NC}"
echo "Repository Root: $REPO_ROOT"
echo "C-lab Directory: $CLAB_DIR"
echo ""

# ------------------------------------------------------------------------------
# 1. Infrastructure & Diagnostics Verification
# ------------------------------------------------------------------------------
echo -e "${CYAN}=== 1. Infrastructure & Diagnostics Verification ===${NC}"

# Check C-lab/README.md
if [ -f "$CLAB_DIR/README.md" ]; then
    line_count=$(wc -l < "$CLAB_DIR/README.md")
    if [ "$line_count" -ge 40 ]; then
        # Check required sections
        has_flags=$(grep -E -i "std=c99|CFLAGS" "$CLAB_DIR/README.md" || true)
        has_abi=$(grep -E -i "rdi|rsi|rdx|System V|AMD64" "$CLAB_DIR/README.md" || true)
        has_tools=$(grep -E -i "gcc|gdb|readelf|objdump" "$CLAB_DIR/README.md" || true)
        if [ -n "$has_flags" ] && [ -n "$has_abi" ] && [ -n "$has_tools" ]; then
            test_pass "C-lab/README.md exists and contains complete toolchain & ABI specs"
        else
            test_fail "C-lab/README.md missing critical sections (flags, ABI, or tools)"
        fi
    else
        test_fail "C-lab/README.md is too short ($line_count lines, expected >= 40)"
    fi
else
    test_fail "C-lab/README.md does not exist"
fi

# Check C-lab/setup_check.sh
if [ -f "$CLAB_DIR/setup_check.sh" ]; then
    if [ -x "$CLAB_DIR/setup_check.sh" ]; then
        # Run setup_check.sh non-interactively
        set +e
        setup_out=$(bash "$CLAB_DIR/setup_check.sh" 2>&1)
        setup_rc=$?
        set -u
        if [ $setup_rc -eq 0 ]; then
            # Verify it probes core tools
            has_core=$(echo "$setup_out" | grep -E "gcc|make|gdb" || true)
            if [ -n "$has_core" ]; then
                test_pass "C-lab/setup_check.sh is executable, runs cleanly (exit 0), and audits toolchain"
            else
                test_fail "C-lab/setup_check.sh did not audit expected core tools (gcc, make, gdb)"
            fi
        else
            test_fail "C-lab/setup_check.sh failed with exit code $setup_rc" "$setup_out"
        fi
    else
        test_fail "C-lab/setup_check.sh is not executable (chmod +x required)"
    fi
else
    test_fail "C-lab/setup_check.sh does not exist"
fi

# ------------------------------------------------------------------------------
# 2. Curriculum Master Roadmap Verification
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 2. Curriculum Master Roadmap Verification ===${NC}"

ROADMAP_FILE="$CLAB_DIR/modules/ROADMAP.md"
if [ -f "$ROADMAP_FILE" ]; then
    has_kr_map=$(grep -E -i "K&R|Chapter" "$ROADMAP_FILE" || true)
    has_std_matrix=$(grep -E -i "C89|C99|C11" "$ROADMAP_FILE" || true)
    has_syllabus=$(grep -E -i "GATE|Syllabus|Weightage" "$ROADMAP_FILE" || true)
    has_dag=$(grep -E "\-\-\>|\|\s*v|\+---" "$ROADMAP_FILE" || true)

    if [ -n "$has_kr_map" ] && [ -n "$has_std_matrix" ] && [ -n "$has_syllabus" ]; then
        test_pass "C-lab/modules/ROADMAP.md exists and contains K&R mapping, standard matrix, and syllabus weightage"
    else
        test_fail "C-lab/modules/ROADMAP.md missing required sections (K&R map, standard matrix, or syllabus)"
    fi
else
    test_fail "C-lab/modules/ROADMAP.md does not exist"
fi

# ------------------------------------------------------------------------------
# 3. Curriculum Modules 01 through 07 Structure Verification
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 3. Curriculum Modules 01 through 07 (6-Part Structure) ===${NC}"

MODULE_NAMES=(
    "module_01.md:Foundations, Types, Operators & Expressions (K&R Ch 1-2)"
    "module_02.md:Control Flow & The Execution Stack (K&R Ch 3)"
    "module_03.md:Functions, Program Structure & Recursion (K&R Ch 4)"
    "module_04.md:Pointers & Arrays — The Core of C (K&R Ch 5 Pt 1)"
    "module_05.md:Advanced Pointers & Complex Declarations (K&R Ch 5 Pt 2)"
    "module_06.md:Structures, Unions & Dynamic Memory Management (K&R Ch 6 & 8)"
    "module_07.md:Standard I/O & The UNIX System Interface (K&R Ch 7 & 8)"
)

for entry in "${MODULE_NAMES[@]}"; do
    mod_file="${entry%%:*}"
    mod_title="${entry#*:}"
    target_path="$CLAB_DIR/modules/$mod_file"

    if [ -f "$target_path" ]; then
        lines=$(wc -l < "$target_path")
        if [ "$lines" -lt 80 ]; then
            test_fail "$mod_file is incomplete ($lines lines, expected >= 80)"
            continue
        fi

        # Verify all 6 mandatory parts
        part1=$(grep -E -i "First-Principles|Memory Layout" "$target_path" || true)
        part2=$(grep -E -i "K&R Idiomatic|Code Analysis" "$target_path" || true)
        part3=$(grep -E -i "Compiler.*Assembly|Assembly View" "$target_path" || true)
        part4=$(grep -E -i "GATE Trap Playbook|Trap" "$target_path" || true)
        part5=$(grep -E -i "Hands-On Exercises|Exercise" "$target_path" || true)
        part6=$(grep -E -i "GATE CSE Mock|Mock Problem" "$target_path" || true)

        # Verify ASCII diagram present
        has_diagram=$(grep -E "\+---|\+===|\|.*\|" "$target_path" || true)

        # Verify K&R chapter citation
        has_kr_ref=$(grep -E -i "K&R|Kernighan|Chapter" "$target_path" || true)

        missing_parts=()
        [ -z "$part1" ] && missing_parts+=("Part 1: First-Principles Theory")
        [ -z "$part2" ] && missing_parts+=("Part 2: K&R Code Analysis")
        [ -z "$part3" ] && missing_parts+=("Part 3: Compiler/Assembly")
        [ -z "$part4" ] && missing_parts+=("Part 4: Trap Playbook")
        [ -z "$part5" ] && missing_parts+=("Part 5: Exercises")
        [ -z "$part6" ] && missing_parts+=("Part 6: Mock Problems")
        [ -z "$has_diagram" ] && missing_parts+=("ASCII Memory Diagram")
        [ -z "$has_kr_ref" ] && missing_parts+=("K&R Chapter Reference")

        if [ ${#missing_parts[@]} -eq 0 ]; then
            test_pass "$mod_file: Complete 6-part structure with memory diagrams & K&R citations"
        else
            test_fail "$mod_file missing components: ${missing_parts[*]}"
        fi
    else
        test_fail "$mod_file does not exist ($mod_title)" "Milestone M1 file missing"
    fi
done

# ------------------------------------------------------------------------------
# 4. Labs 01 through 06 Verification
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 4. Hands-On Labs 01 through 06 Verification ===${NC}"

LABS=(
    "01_compilation_pipeline:Compilation Pipeline Lab"
    "02_make_and_multifile:Make & Multi-file Architecture Lab"
    "03_gdb_mastery:GDB Mastery Lab"
    "04_memory_sanitizers:Memory Sanitizers Lab"
    "05_binary_analysis:Binary Analysis Lab"
    "06_gate_pointer_drills:GATE Pointer Drills Gauntlet"
)

for entry in "${LABS[@]}"; do
    lab_dir="${entry%%:*}"
    lab_name="${entry#*:}"
    target_dir="$CLAB_DIR/$lab_dir"

    if [ ! -d "$target_dir" ]; then
        test_fail "$lab_dir ($lab_name) directory does not exist" "Lab directory missing"
        continue
    fi

    # Check Makefile
    if [ -f "$target_dir/Makefile" ]; then
        # Check all, clean, test targets
        has_all=$(grep -E "^all:" "$target_dir/Makefile" || true)
        has_clean=$(grep -E "^clean:" "$target_dir/Makefile" || true)
        has_test=$(grep -E "^test:" "$target_dir/Makefile" || true)

        if [ -n "$has_clean" ] && [ -n "$has_test" ]; then
            test_pass "$lab_dir/Makefile supports clean and test targets"
        else
            test_fail "$lab_dir/Makefile missing standard clean or test targets"
        fi
    else
        test_fail "$lab_dir/Makefile does not exist"
    fi

    # Check test.sh
    if [ -f "$target_dir/test.sh" ]; then
        if [ -x "$target_dir/test.sh" ]; then
            test_pass "$lab_dir/test.sh exists and is executable"

            # Execute lab native test.sh
            set +e
            test_output=$(cd "$target_dir" && bash ./test.sh 2>&1)
            test_rc=$?
            set -u

            if [ $test_rc -eq 0 ]; then
                test_pass "$lab_dir test harness passes cleanly (exit 0)"
            else
                test_fail "$lab_dir test harness failed (exit $test_rc)" "$test_output"
            fi
        else
            test_fail "$lab_dir/test.sh is not executable"
        fi
    else
        test_fail "$lab_dir/test.sh does not exist"
    fi

    # Lab-specific deliverable checks
    case "$lab_dir" in
        01_compilation_pipeline)
            if [ -f "$target_dir/pipeline.c" ] && [ -f "$target_dir/freestanding.c" ]; then
                test_pass "01_compilation_pipeline: pipeline.c and freestanding.c exist"
            else
                test_fail "01_compilation_pipeline: pipeline.c or freestanding.c missing"
            fi
            ;;
        02_make_and_multifile)
            if [ -d "$target_dir/include" ] && [ -d "$target_dir/src" ]; then
                test_pass "02_make_and_multifile: include/ and src/ modular layout exists"
            else
                test_fail "02_make_and_multifile: include/ or src/ missing"
            fi
            ;;
        03_gdb_mastery)
            if [ -f "$target_dir/GDB_MISSION.md" ] && [ -d "$target_dir/scripts" ]; then
                test_pass "03_gdb_mastery: GDB_MISSION.md and batch scripts exist"
            else
                test_fail "03_gdb_mastery: GDB_MISSION.md or scripts/ missing"
            fi
            ;;
        04_memory_sanitizers)
            if [ -f "$target_dir/list_buggy.c" ] && [ -f "$target_dir/list_fixed.c" ]; then
                test_pass "04_memory_sanitizers: paired buggy and fixed targets exist"
            else
                test_fail "04_memory_sanitizers: list_buggy.c or list_fixed.c missing"
            fi
            ;;
        05_binary_analysis)
            if [ -f "$target_dir/target.c" ]; then
                test_pass "05_binary_analysis: target.c exists"
            else
                test_fail "05_binary_analysis: target.c missing"
            fi
            ;;
        06_gate_pointer_drills)
            if [ -f "$target_dir/gauntlet.c" ]; then
                test_pass "06_gate_pointer_drills: gauntlet.c exists"
            else
                test_fail "06_gate_pointer_drills: gauntlet.c missing"
            fi
            ;;
    esac
done

# ------------------------------------------------------------------------------
# 5. Capstone Projects (07_capstone_projects) Verification
# ------------------------------------------------------------------------------
echo ""
echo -e "${CYAN}=== 5. Capstone Projects 07 Verification ===${NC}"

CAPSTONE_DIR="$CLAB_DIR/07_capstone_projects"
if [ ! -d "$CAPSTONE_DIR" ]; then
    test_fail "07_capstone_projects directory does not exist" "Milestone M5 pending"
else
    # Check master Makefile and test_all.sh
    if [ -f "$CAPSTONE_DIR/Makefile" ]; then
        test_pass "07_capstone_projects/Makefile exists"
    else
        test_fail "07_capstone_projects/Makefile does not exist"
    fi

    if [ -f "$CAPSTONE_DIR/test_all.sh" ] && [ -x "$CAPSTONE_DIR/test_all.sh" ]; then
        test_pass "07_capstone_projects/test_all.sh exists and is executable"
        # Run test_all.sh
        set +e
        cap_out=$(cd "$CAPSTONE_DIR" && bash ./test_all.sh 2>&1)
        cap_rc=$?
        set -u
        if [ $cap_rc -eq 0 ]; then
            test_pass "07_capstone_projects master test_all.sh passes cleanly (exit 0)"
        else
            test_fail "07_capstone_projects master test_all.sh failed (exit $cap_rc)" "$cap_out"
        fi
    else
        test_fail "07_capstone_projects/test_all.sh missing or not executable"
    fi

    # Subproject 1: my_malloc
    MALLOC_DIR="$CAPSTONE_DIR/my_malloc"
    if [ -d "$MALLOC_DIR" ]; then
        if [ -f "$MALLOC_DIR/include/my_malloc.h" ] && [ -f "$MALLOC_DIR/src/my_malloc.c" ]; then
            test_pass "my_malloc: public header and source exist"
        else
            test_fail "my_malloc: include/my_malloc.h or src/my_malloc.c missing"
        fi
        if [ -f "$MALLOC_DIR/test.sh" ] && [ -x "$MALLOC_DIR/test.sh" ]; then
            set +e
            m_out=$(cd "$MALLOC_DIR" && bash ./test.sh 2>&1)
            m_rc=$?
            set -u
            if [ $m_rc -eq 0 ]; then
                test_pass "my_malloc test harness passes cleanly"
            else
                test_fail "my_malloc test harness failed (exit $m_rc)" "$m_out"
            fi
        fi
    else
        test_fail "07_capstone_projects/my_malloc directory does not exist"
    fi

    # Subproject 2: minish
    MINISH_DIR="$CAPSTONE_DIR/minish"
    if [ -d "$MINISH_DIR" ]; then
        if [ -f "$MINISH_DIR/Makefile" ]; then
            test_pass "minish: Makefile exists"
        else
            test_fail "minish: Makefile missing"
        fi
        if [ -f "$MINISH_DIR/test.sh" ] && [ -x "$MINISH_DIR/test.sh" ]; then
            set +e
            s_out=$(cd "$MINISH_DIR" && bash ./test.sh 2>&1)
            s_rc=$?
            set -u
            if [ $s_rc -eq 0 ]; then
                test_pass "minish test harness passes cleanly"
            else
                test_fail "minish test harness failed (exit $s_rc)" "$s_out"
            fi
        fi
    else
        test_fail "07_capstone_projects/minish directory does not exist"
    fi

    # Subproject 3: kv_store
    KV_DIR="$CAPSTONE_DIR/kv_store"
    if [ -d "$KV_DIR" ]; then
        if [ -f "$KV_DIR/include/kv_store.h" ] && [ -f "$KV_DIR/src/kv_store.c" ]; then
            test_pass "kv_store: public header and source exist"
        else
            test_fail "kv_store: include/kv_store.h or src/kv_store.c missing"
        fi
        if [ -f "$KV_DIR/test.sh" ] && [ -x "$KV_DIR/test.sh" ]; then
            set +e
            k_out=$(cd "$KV_DIR" && bash ./test.sh 2>&1)
            k_rc=$?
            set -u
            if [ $k_rc -eq 0 ]; then
                test_pass "kv_store test harness passes cleanly"
            else
                test_fail "kv_store test harness failed (exit $k_rc)" "$k_out"
            fi
        fi
    else
        test_fail "07_capstone_projects/kv_store directory does not exist"
    fi
fi

# ------------------------------------------------------------------------------
# Summary Dashboard
# ------------------------------------------------------------------------------
echo ""
echo -e "${BOLD}================================================================${NC}"
echo -e "${BOLD}  Tier 1 Summary: Total: $TESTS_TOTAL | Passed: $TESTS_PASSED | Failed: $TESTS_FAILED | Skipped: $TESTS_SKIPPED${NC}"
echo -e "${BOLD}================================================================${NC}"

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "${GREEN}${BOLD}TIER 1 RESULT: ALL FEATURE COVERAGE CHECKS PASSED${NC}"
    exit 0
else
    echo -e "${RED}${BOLD}TIER 1 RESULT: $TESTS_FAILED CHECK(S) FAILED${NC}"
    exit 1
fi
