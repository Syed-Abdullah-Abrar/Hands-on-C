#!/usr/bin/env bash
# ==============================================================================
# host_silicon_probe.sh — Empirical Linux, ABI, Compiler & Silicon Baseline
# ==============================================================================
# Queries live kernel/sysfs/procfs interfaces and toolchain binaries.
# Writes reproducible ground truth to reports/00_host_baseline.txt.
# ==============================================================================

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPORT_DIR="$ROOT_DIR/reports"
OUT="$REPORT_DIR/00_host_baseline.txt"

mkdir -p "$REPORT_DIR"

{
    echo "======================================================================"
    echo "C-TO-SILICON HOST HARDWARE, KERNEL & ABI BASELINE"
    echo "Generated: $(date -Is)"
    echo "======================================================================"
    echo ""
    echo "--- [1] KERNEL, PAGE SIZE & DATA MODEL ---"
    uname -a
    printf "LONG_BIT      : %s\n" "$(getconf LONG_BIT)"
    printf "PAGE_SIZE     : %s bytes\n" "$(getconf PAGE_SIZE)"
    printf "LEVEL1_DCACHE_LINESIZE : %s bytes\n" "$(getconf LEVEL1_DCACHE_LINESIZE 2>/dev/null || echo unknown)"

    echo ""
    echo "--- [2] HYBRID CPU TOPOLOGY & PMU DOMAINS ---"
    if [[ -r /sys/bus/event_source/devices/cpu_core/cpus ]]; then
        printf "Golden Cove P-core CPUs (cpu_core): %s\n" "$(cat /sys/bus/event_source/devices/cpu_core/cpus)"
    fi
    if [[ -r /sys/bus/event_source/devices/cpu_atom/cpus ]]; then
        printf "Gracemont   E-core CPUs (cpu_atom): %s\n" "$(cat /sys/bus/event_source/devices/cpu_atom/cpus)"
    fi
    lscpu -e

    echo ""
    echo "--- [3] EXACT CACHE GEOMETRY FROM SYSFS (CPU0 P-CORE vs CPU8 E-CORE) ---"
    for cpu in cpu0 cpu8; do
        if [[ -d "/sys/devices/system/cpu/$cpu/cache" ]]; then
            echo "[$cpu]"
            for idx in /sys/devices/system/cpu/"$cpu"/cache/index*; do
                [[ -d "$idx" ]] || continue
                printf "  %-6s L%s %-11s size=%-7s line=%sB ways=%-2s shared_cpus=%s\n" \
                    "$(basename "$idx")" \
                    "$(cat "$idx/level")" \
                    "$(cat "$idx/type")" \
                    "$(cat "$idx/size")" \
                    "$(cat "$idx/coherency_line_size")" \
                    "$(cat "$idx/ways_of_associativity")" \
                    "$(cat "$idx/shared_cpu_list")"
            done
        fi
    done

    echo ""
    echo "--- [4] MEMORY & PERF KERNEL POLICY ---"
    free -h || true
    printf "perf_event_paranoid : %s\n" "$(cat /proc/sys/kernel/perf_event_paranoid 2>/dev/null || echo unknown)"
    printf "randomize_va_space  : %s (2 = full ASLR)\n" "$(cat /proc/sys/kernel/randomize_va_space 2>/dev/null || echo unknown)"

    echo ""
    echo "--- [5] VERIFIED TOOLCHAIN VERSIONS ---"
    for tool in gcc clang gdb make ld readelf objdump nm llvm-objdump-21 llvm-readelf-21 llvm-mca-21 valgrind strace perf; do
        if command -v "$tool" >/dev/null 2>&1; then
            ver="$("$tool" --version 2>&1 | head -n 1)"
            printf "  %-16s : %s\n" "$tool" "$ver"
        else
            printf "  %-16s : NOT INSTALLED\n" "$tool"
        fi
    done

    echo ""
    echo "--- [6] MULTI-ISA ABI DEFAULTS (PLAIN CHAR SIGNEDNESS & ENDIANNESS) ---"
    for tgt in x86_64-linux-gnu aarch64-linux-gnu aarch64_be-linux-gnu riscv64-linux-gnu; do
        defs="$(clang --target="$tgt" -dM -E -x c /dev/null | grep -E '__(BYTE_ORDER|CHAR_UNSIGNED|LP64)__' | tr '\n' ' ')"
        printf "  %-22s -> %s\n" "$tgt" "$defs"
    done
} > "$OUT"

echo "[PROBE] Saved host hardware & toolchain baseline -> $OUT"
