# Day 05 Lab: Bitwise Algebra, Alder Lake `BMI1/2` + `POPCNT`, 4-ISA Asm & Hybrid P/E Bench

## 1. Mandatory Offline Readings Before Coding
1. **Starter-Pack Manuals**: [02_UNIVERSAL_ISA_ABI_MANUAL.md](../../docs/02_UNIVERSAL_ISA_ABI_MANUAL.md) (§2–§5) & [03_HOST_ALDERLAKE_SILICON.md](../../docs/03_HOST_ALDERLAKE_SILICON.md).
2. **Textbooks & C-Lab References**: K&R2 §2.9; ISO C99 §6.5.7; `../../../../modules/module_01.md` (§2 Snippet 2, §4 Trap 1.6, Ex 1.1, §6 Problem 1).
3. **Manpages**:
   ```bash
   man 1 llvm-mca-21
   man 1 taskset
   man 1 perf
   ```
4. **Paper Gauntlet**: Complete [day05_bitwise_isa_paper.md](../../worksheets/day05_bitwise_isa_paper.md) before compiling.

---

## 2. Multi-ISA & Native Alder Lake Silicon Experiments

```bash
make all && make isa && make mca && make test
```

### Experiment 5A: 5-Way Architecture Shootout (`isa_showcase.c`)
Run the cross-ISA comparison utility on `isa_showcase.c`:
```bash
../../scripts/isa_compare.sh isa_showcase.c
```
Compare how **identical C99 source code** lowers across five targets:
1. **`x86_64` Baseline**: `kernighan_popcount32` emits a multi-instruction loop; `load_be32_bytes` shifts/ORs or `bswap`s; `clear_lowest_one` copies a register then `leal -1(%rdi)` + `andl`.
2. **`x86_64 -march=alderlake` (Your Host CPU)**:
   - `clear_lowest_one` $\rightarrow$ **`blsrl %edi, %eax`** (`BMI1`)
   - `isolate_lowest_one` $\rightarrow$ **`blsil %edi, %eax`** (`BMI1`)
   - `and_not_mask` $\rightarrow$ **`andnl %esi, %edi, %eax`** (`BMI1` 3-operand!)
   - `load_be32_bytes` $\rightarrow$ **`movbel (%rdi), %eax`** (Hardware big-endian load!)
   - `kernighan_popcount32` $\rightarrow$ **Loop completely deleted and replaced by single `popcntl %edi, %eax`!**
3. **`aarch64` (ARM64 LE)**: `bfi` (Bitfield Insert), `bic` (Bit Clear = `andn`), `ror`, `rev` (Byte Reverse), `cnt` (SIMD vector popcount).
4. **`aarch64_be` (ARM64 BE)**: Notice `load_be32_bytes` needs **zero byte-reversal (`ldr w0, [x0]`)** on a Big-Endian target!
5. **`riscv64` (`RV64GC`)**: Pure orthogonal shifts (`slliw`, `slli`, `srli`, `or`), demonstrating how a minimal RISC synthesizes complex bit ops without dedicated CISC/ARM instructions.

### Experiment 5B: Golden Cove P-Core (`CPU 0`) vs. Gracemont E-Core (`CPU 8`) Benchmark
```bash
echo "=== Generic -O2 on P-Core (CPU 0) vs E-Core (CPU 8) ==="
taskset -c 0 ./build/bench_pe_generic
taskset -c 8 ./build/bench_pe_generic

echo "=== Alder Lake -march=alderlake (POPCNT/BMI) on P-Core vs E-Core ==="
taskset -c 0 ./build/bench_pe_alderlake
taskset -c 8 ./build/bench_pe_alderlake
```
Also inspect static uOp port pressure generated in `build/isa/isa_showcase_mca_pcore_alderlake.txt` vs `build/isa/isa_showcase_mca_ecore_gracemont.txt`.

### Experiment 5C: Live L1d / L2 / L3 / DRAM Cache-Latency Ladder (`ref_cache_ladder`)
Watch dependent pointer-chasing load latency jump across your actual silicon's SRAM & DRAM boundaries—especially the **`40 KiB` working set**, which fits inside Golden Cove's `48 KiB` L1d (`CPU 0`) while spilling out of Gracemont's `32 KiB` L1d (`CPU 8`)!
```bash
taskset -c 0 ./build/ref_cache_ladder
taskset -c 8 ./build/ref_cache_ladder
```

---

## 3. Hands-On Student Coding Drills (`ex05_bit_engine.c`)

Implement all five `TODO` drills in `ex05_bit_engine.c`:
1. **`ex05_getbits`**: UB-free K&R Ex 2-6 bitfield extractor (`0 < width <= 32`, handles `width == 32` without `1U << 32` UB!).
2. **`ex05_setbits`**: UB-free K&R Ex 2-6 bitfield splicer using `bit_slice_t` (note: passing a 2-`unsigned` struct by value packs both fields into a single 64-bit ABI register `%rsi`!).
3. **`ex05_rightrot32`**: Branchless, UB-free 32-bit right rotation for **any** `rot` (including `0`, `32`, `64`, `99`). Verify Clang/GCC lowers it to a single `rorl %cl, %eax`!
4. **`ex05_popcount_swar`**: Parallel SWAR (SIMD Within A Register) 32-bit Hamming weight (`0x55555555`, `0x33333333`, `0x0F0F0F0F`, `* 0x01010101 >> 24`) with zero loops!
5. **`ex05_is_power_of_two`**: Exact power-of-two predicate (`0` must return `0`).

Verify with:
```bash
make check-drills && make sanitize && make valgrind
```
