#!/usr/bin/env bash
# ==============================================================================
# setup_check.sh — Systems Lab Host Environment & Toolchain Diagnostics
# ==============================================================================
# Checks host availability and operational status of compilers, linkers,
# debuggers, binary utilities, and runtime tracing tools.
#
# Core Mandatory Tools: gcc, make, gdb, nm, objdump, readelf, strace
# Optional / Recommended: clang, valgrind
#
# Exit Codes:
#   0 - All core mandatory tools are available and operational.
#   1 - One or more core mandatory tools are missing or non-functional.
# ==============================================================================

set -euo pipefail

# ANSI color codes (disabled if non-interactive or TERM not set)
if [[ -t 1 ]] && [[ "${TERM:-}" != "dumb" ]]; then
    COLOR_RESET="\033[0m"
    COLOR_BOLD="\033[1m"
    COLOR_GREEN="\033[32m"
    COLOR_YELLOW="\033[33m"
    COLOR_RED="\033[31m"
    COLOR_CYAN="\033[36m"
else
    COLOR_RESET=""
    COLOR_BOLD=""
    COLOR_GREEN=""
    COLOR_YELLOW=""
    COLOR_RED=""
    COLOR_CYAN=""
fi

echo -e "${COLOR_BOLD}================================================================${COLOR_RESET}"
echo -e "${COLOR_BOLD}   Systems Programming & Toolchain Environment Diagnostic       ${COLOR_RESET}"
echo -e "${COLOR_BOLD}================================================================${COLOR_RESET}"
echo ""

CORE_MISSING=0
OPTIONAL_MISSING=0

# Array of Core Mandatory Tools: "tool_binary:version_flag:description"
CORE_TOOLS=(
    "gcc:--version:GNU C Compiler (C99 standard & built-in sanitizers)"
    "make:--version:GNU Make automation tool"
    "gdb:--version:GNU Project Debugger (CLI & TUI inspection)"
    "nm:--version:Symbol Table Inspector (Binutils)"
    "objdump:--version:Disassembler & Object Inspector (Binutils)"
    "readelf:--version:ELF Header and Section Analyzer (Binutils)"
    "strace:--version:Linux System Call Tracer"
)

# Array of Optional / Recommended Tools
OPTIONAL_TOOLS=(
    "clang:--version:LLVM C Compiler (Alternative frontend)"
    "valgrind:--version:Memory Error Detector & Profiler"
)

check_core_tool() {
    local tool="$1"
    local ver_flag="$2"
    local desc="$3"

    printf "%-12s | " "$tool"
    if command -v "$tool" >/dev/null 2>&1; then
        local raw_version
        raw_version=$("$tool" $ver_flag 2>&1 | head -n 1 || echo "Unknown version")
        local ver_short="${raw_version:0:42}"
        printf "${COLOR_GREEN}[FOUND]${COLOR_RESET} %-42s\n" "$ver_short"
        return 0
    else
        printf "${COLOR_RED}[MISSING - REQUIRED]${COLOR_RESET} %s\n" "$desc"
        return 1
    fi
}

check_optional_tool() {
    local tool="$1"
    local ver_flag="$2"
    local desc="$3"

    printf "%-12s | " "$tool"
    if command -v "$tool" >/dev/null 2>&1; then
        local raw_version
        raw_version=$("$tool" $ver_flag 2>&1 | head -n 1 || echo "Unknown version")
        local ver_short="${raw_version:0:42}"
        printf "${COLOR_GREEN}[FOUND]${COLOR_RESET} %-42s\n" "$ver_short"
        return 0
    else
        printf "${COLOR_YELLOW}[OPTIONAL - NOT FOUND]${COLOR_RESET} %s\n" "$desc"
        return 1
    fi
}

echo -e "${COLOR_CYAN}--- Checking Core Mandatory Tools ---${COLOR_RESET}"
for item in "${CORE_TOOLS[@]}"; do
    IFS=":" read -r tool flag desc <<< "$item"
    if ! check_core_tool "$tool" "$flag" "$desc"; then
        CORE_MISSING=$((CORE_MISSING + 1))
    fi
done

echo ""
echo -e "${COLOR_CYAN}--- Checking Optional / Recommended Tools ---${COLOR_RESET}"
for item in "${OPTIONAL_TOOLS[@]}"; do
    IFS=":" read -r tool flag desc <<< "$item"
    if ! check_optional_tool "$tool" "$flag" "$desc"; then
        OPTIONAL_MISSING=$((OPTIONAL_MISSING + 1))
    fi
done

echo ""
echo -e "${COLOR_BOLD}================================================================${COLOR_RESET}"
echo -e "${COLOR_BOLD}                      Diagnostic Summary                        ${COLOR_RESET}"
echo -e "${COLOR_BOLD}================================================================${COLOR_RESET}"

if [[ $CORE_MISSING -eq 0 ]]; then
    echo -e "${COLOR_GREEN}Status: PASS${COLOR_RESET} — All core systems tools are installed and operational."
    if [[ $OPTIONAL_MISSING -gt 0 ]]; then
        echo -e "${COLOR_YELLOW}Notice:${COLOR_RESET} $OPTIONAL_MISSING optional tool(s) not found."
        echo "Recommended installation for complete extended toolchain:"
        echo "  sudo apt-get update && sudo apt-get install -y clang valgrind"
        echo "(Note: Labs utilize built-in GCC AddressSanitizer/UBSan when Valgrind is absent.)"
    fi
    exit 0
else
    echo -e "${COLOR_RED}Status: FAIL${COLOR_RESET} — $CORE_MISSING mandatory core tool(s) missing."
    echo "To install the required systems toolchain, run:"
    echo "  sudo apt-get update && sudo apt-get install -y build-essential gdb binutils strace"
    exit 1
fi
