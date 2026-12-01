# 03 — Host Silicon Manual: 12th Gen Intel Core i5-12450H (Alder Lake)

Every C program you run natively in this repository executes on a **hybrid x86-64 processor** with two distinct CPU microarchitectures sharing a single coherent memory hierarchy. Understanding this silicon explains instruction selection, cache behavior, `endbr64` prologues, and microbenchmark variance.

---

## 1. Hybrid Core Topology (Verified via Host `sysfs`)

```text
+===================================================================================+
|                12th Gen Intel Core i5-12450H (1 Socket, 1 NUMA Node)              |
|                                                                                   |
|  4x Golden Cove P-Cores (PMU: cpu_core, Max 4.40 GHz, 2-way SMT -> CPUs 0..7)     |
|  +-----------------+ +-----------------+ +-----------------+ +-----------------+  |
|  | Core 0 (CPU 0,1)| | Core 1 (CPU 2,3)| | Core 2 (CPU 4,5)| | Core 3 (CPU 6,7)|  |
|  | L1d: 48K 12-way | | L1d: 48K 12-way | | L1d: 48K 12-way | | L1d: 48K 12-way |  |
|  | L1i: 32K  8-way | | L1i: 32K  8-way | | L1i: 32K  8-way | | L1i: 32K  8-way |  |
|  | L2: 1280K 10-way| | L2: 1280K 10-way| | L2: 1280K 10-way| | L2: 1280K 10-way|  |
|  +--------+--------+ +--------+--------+ +--------+--------+ +--------+--------+  |
|           |                   |                   |                   |           |
|  4x Gracemont E-Cores (PMU: cpu_atom, Max 3.30 GHz, No SMT -> CPUs 8..11)         |
|  +-----------------------------------------------------------------------------+  |
|  | [Core 4: CPU 8]   [Core 5: CPU 9]   [Core 6: CPU 10]  [Core 7: CPU 11]      |  |
|  | Each E-core: L1d = 32 KiB (8-way), L1i = 64 KiB (8-way)                     |  |
|  | Cluster-Shared L2 = 2048 KiB (2 MiB, 16-way, shared across CPUs 8-11)       |  |
|  +--------------------------------------+--------------------------------------+  |
|                                         |                                         |
|  +--------------------------------------+--------------------------------------+  |
|  |       Shared Inclusive/Non-Inclusive L3 Smart Cache: 12 MiB (8-way)         |  |
|  |                  Coherency Line Size Everywhere: 64 Bytes                   |  |
|  +-----------------------------------------------------------------------------+  |
+===================================================================================+
```

### Mechanical Consequences for C Systems Engineering
1. **Cache-Line Granularity (`64 Bytes`)**: Memory moves between L1, L2, L3, and DRAM in **64-byte aligned blocks** (`addr & ~63ULL`).
   - Reading `arr[0]` (`int32_t`) pulls `arr[0..15]` (`64 B`) into L1d. Sequential array scans achieve `15 / 16 = 93.75%` spatial L1d hits even before hardware prefetching!
   - Pointer-chasing linked lists with scattered `malloc` nodes miss L1d/L2 repeatedly (~4 cycles L1d hit vs ~14 cycles L2 hit vs ~45 cycles L3 hit vs ~150–250 cycles DRAM miss). That is why [c-systems.md](file:///home/uni-kernel/.agents/rules/c-systems.md) mandates **contiguous Arena / Slab allocators** over fragmented `malloc`!
2. **Asymmetric L1d & L2 Working-Set Thresholds**:
   - On a P-core (`CPU 0`), a `40 KiB` hot lookup table fits entirely inside **L1d (`48 KiB`)**.
   - If the Linux scheduler migrates your process to an E-core (`CPU 8`), that exact same `40 KiB` table **spills out of L1d (`32 KiB`)** into the shared cluster L2!
   - **Rule**: Always pin CPU-bound microbenchmarks explicitly:
     ```bash
     taskset -c 0 ./benchmark   # Pin strictly to Golden Cove P-core 0
     taskset -c 8 ./benchmark   # Pin strictly to Gracemont E-core 8
     ```

---

## 2. Native ISA Extensions Present on Your i5-12450H

By default, `gcc -O2` compiles for generic baseline `x86-64` (2003 AMD64: SSE2 only, no `POPCNT`, no `BMI1`/`BMI2`, no `AVX2`). Compiling with **`-O2 -march=alderlake`** unlocks your CPU's hardware execution units:

| Extension | Flag in `lscpu` | Hardware Instructions Unlocked | C99 Idiom Automatically Recognized by GCC/Clang |
| :--- | :---: | :--- | :--- |
| **POPCNT** | `popcnt` | `popcntl` / `popcntq` (1-cycle throughput, 3-cycle latency) | Kernighan bit-count loop `for (; x; x &= x - 1) c++;` or SWAR popcount! |
| **LZCNT / TZCNT** | `abm`, `bmi1` | `lzcnt`, `tzcnt` (defined equals bit-width `32`/`64` on `0`, unlike legacy `bsr`/`bsf`!) | Leading/trailing zero count loops |
| **BMI1** | `bmi1` | `blsr` (`x & (x-1)`), `blsi` (`x & -x`), `blsmsk` (`x ^ (x-1)`), `andn` (`~a & b`), `bextr` | Bit-hack idioms compiled to single non-destructive 3-operand VEX instructions! |
| **BMI2** | `bmi2` | `bzhi` (zero high bits above idx), `shlx`/`shrx`/`sarx` (flagless 3-op shifts!), `rorx`, `pext`, `pdep` | `(x & ((1U << n) - 1U))` $\rightarrow$ `bzhi`; shifts without clobbering `%cl` or `RFLAGS`! |
| **MOVBE** | `movbe` | `movbe` (load/store with hardware byte-order swap!) | Big-endian network/file header deserialization (`load_u32_be` / `bswap32` from memory) |
| **AVX2 + FMA** | `avx2`, `fma` | 256-bit `ymm0..ymm15` SIMD integer/FP + fused `a*b + c` (`vfmadd213ps`) with single rounding | Contiguous C99 array loops (`restrict` pointers) at `-O3 -march=alderlake` |
| **Intel CET** | `ibt`, `user_shstk` | `endbr64` (`f3 0f 1e fa`) landing pad at function entry | Enabled by default in Ubuntu GCC 15.2 (`-fcf-protection=full`); prevents indirect call/jump ROP/JOP gadgets to non-entry offsets |

---

## 3. Virtual Memory Geometry (`39-bit Physical / 48-bit Virtual`)

`lscpu` reports `Address sizes: 39 bits physical, 48 bits virtual` and `PAGE_SIZE = 4096` (`2^12`):
- **Canonical 48-Bit Virtual Address**: Bits `[47:0]` are translated via 4-level page tables (`CR3` $\rightarrow$ `PML4 [47:39]` $\rightarrow$ `PDPT [38:30]` $\rightarrow$ `PD [29:21]` $\rightarrow$ `PT [20:12]` $\rightarrow$ `Page Offset [11:0]`). Each table has $2^9 = 512$ eight-byte entries (`512 * 8 = 4096 B` = 1 page!).
- Bits `[63:48]` must be copies of bit `47` (`0x0000...` for user space; `0xFFFF...` for kernel space). Dereferencing a non-canonical pointer triggers a General Protection Fault (`#GP` $\rightarrow$ `SIGSEGV`).

---

## 4. Static & Dynamic Performance Analysis on This Host

### 4.1 Static Pipeline Simulation (`llvm-mca-21` — Zero Kernel Privileges Needed)
`llvm-mca-21` simulates instruction decode, register renaming, uOp dispatch ports, and out-of-order retirement cycle-by-cycle for both of your core architectures:
```bash
# Compare Golden Cove P-core vs Gracemont E-core port pressure on any .s file:
llvm-mca-21 -mcpu=alderlake -timeline file.s
llvm-mca-21 -mcpu=gracemont -timeline file.s
```
Key metrics to read in `llvm-mca-21` output:
- **IPC (Instructions Per Cycle)**: Higher means wider superscalar utilization (Golden Cove retires up to 6 uOps/cycle; Gracemont retires up to 4–5).
- **Block RThroughput (Reciprocal Throughput)**: Minimum cycles per loop iteration in steady state.
- **Resource Pressure per Iteration**: Identifies whether execution ports (ALU ports vs Load/Store AGU ports vs Divider) bottleneck the loop.

### 4.2 Hardware PMUs (`perf`) & Kernel Policy Note
Your Ubuntu kernel sets `/proc/sys/kernel/perf_event_paranoid = 4`, restricting unprivileged hardware counter access (`cpu_core/cycles/`, `cpu_atom/cycles/`).
- **Unprivileged Userspace Method (Default in Day 05)**: Pin with `taskset -c 0` / `taskset -c 8`, run warm-up iterations to stabilize turbo clocks and L1i/L1d state, and measure nanoseconds per operation with `clock_gettime(CLOCK_MONOTONIC, &ts)`.
- **Privileged Hardware PMU Method (Optional when you run `sudo` interactively)**:
  ```bash
  sudo taskset -c 0 perf stat -e cpu_core/cycles/,cpu_core/instructions/,cpu_core/branches/,cpu_core/branch-misses/ ./build/bench_pe_cores
  sudo taskset -c 8 perf stat -e cpu_atom/cycles/,cpu_atom/instructions/,cpu_atom/branches/,cpu_atom/branch-misses/ ./build/bench_pe_cores
  ```
