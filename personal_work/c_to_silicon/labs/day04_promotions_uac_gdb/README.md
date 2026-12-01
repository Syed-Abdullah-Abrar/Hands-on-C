# Day 04 Lab: Integer Promotions, Usual Arithmetic Conversions, Division Bias & GDB

## 1. Mandatory Offline Readings Before Coding
1. **Starter-Pack Manuals**: [04_TOOLCHAIN_FORENSICS.md](../../docs/04_TOOLCHAIN_FORENSICS.md) (§3 GDB) & [05_C99_STANDARD_TRAPS_GATE.md](../../docs/05_C99_STANDARD_TRAPS_GATE.md) (§3 Promotions & UAC).
2. **Textbooks & C-Lab References**: K&R2 §2.7; ISO C99 §6.3.1.1, §6.3.1.8, §6.5.5; CS:APP3e §3.4–§3.5; `../../../../modules/module_01.md` (§1.4, §3, §4 Traps 1.2 & 1.5).
3. **Manpages**:
   ```bash
   man 1 gdb
   ```
4. **Paper Gauntlet**: Complete [day04_uac_div_gdb_paper.md](../../worksheets/day04_uac_div_gdb_paper.md) before running GDB or GCC.

---

## 2. GDB & Assembly Dissection Experiments

```bash
make all && make test
```

### Experiment 4A: Automated Batch GDB Register & Opcode Inspection
Run the provided GDB script to inspect `eval_extend_shift` (`movswl`, `sarl`, `movzbl`) and `sdiv8_c99` vs `udiv8_c99`:
```bash
gdb -batch -x gdb_triage_commands.gdb ./build/ref_uac_mechanics_O2
```

### Experiment 4B: Interactive GDB TUI Walkthrough
Launch GDB interactively and step **one machine instruction at a time** (`stepi`):
```bash
gdb -q ./build/ref_uac_mechanics_debug
```
Inside `(gdb)`:
```gdb
set disassembly-flavor intel
break eval_extend_shift
run
layout split
info registers edi esi eax edx
stepi
stepi
x/8xb $rsp
quit
```

### Experiment 4C: Signed vs. Unsigned Division by $2^3 = 8$ Across 4 ISAs
```bash
../../scripts/isa_compare.sh ex04_gdb_target.c
objdump -d -M intel --disassemble=sdiv8_c99 ./build/ref_uac_mechanics_O2
objdump -d -M intel --disassemble=udiv8_c99 ./build/ref_uac_mechanics_O2
```
Observe `udiv8_c99` compiling to a single `shr eax, 3`, whereas `sdiv8_c99` adds bias `+7` (`lea eax, [rdi + 7]; test edi, edi; cmovns eax, edi; sar eax, 3`) so negative dividends truncate **toward zero** (`-7 / 8 == 0`, not `-1`)!

---

## 3. Hands-On Student Coding Drills (`ex04_gdb_target.c`)

Implement all four `TODO` drills in `ex04_gdb_target.c`:
1. **`ex04_safe_less_i32_u32`**: Mathematically true `s < u` comparison immune to C99 UAC wraparound (`-1 < 1U` returns `1`!).
2. **`ex04_u8_promoted_sum`**: Clean C99 promoted `uint8_t` addition satisfying `-Wconversion -Wsign-conversion`.
3. **`ex04_euclid_mod_i32`**: Non-negative Euclidean remainder $r \in [0, |b|-1]$ safe across all `int32_t` inputs including `INT32_MIN % -1` (`0`)!
4. **`ex04_reverse_weighted_sum`**: Backward array scan `i = n - 1 .. 0` without unsigned `size_t` underflow!

Verify with:
```bash
make check-drills && make sanitize && make valgrind && make isa
```
