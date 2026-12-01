# 00 — Master 7-Day Lockdown Syllabus, Reading Matrix & Reference Shelf

This document maps every day of your 7-day lockdown to:
1. **Local Starter-Pack Manuals & Labs** (`docs/`, `worksheets/`, `labs/day01..day07`)
2. **Existing C-Lab Repository Documents** (reconciling all 8 Module 01 / Phase I files)
3. **Authoritative Textbooks & Official Specifications** (exact chapters, clauses, and manpages)

---

## 1. Authoritative Textbook & Specification Shelf

Keep these primary sources open alongside your terminal. Never guess language, ABI, or kernel semantics when an authoritative specification defines the exact rule.

| Short ID | Primary Source | Role in Lockdown | Exact Chapters / Clauses Used |
| :--- | :--- | :--- | :--- |
| **K&R2** | Brian W. Kernighan & Dennis M. Ritchie, *The C Programming Language* (2nd Ed., 1988) | Canonical C idioms & concise algorithmic exercises | Ch. 1 (§1.1–§1.5), Ch. 2 (§2.1–§2.12), Ch. 3 (§3.5 `itob`), Ch. 4 (§4.11 Preprocessor) |
| **C99 (N1256)** | ISO/IEC 9899:1999 + TC1/TC2/TC3 (WG14 Draft N1256) | **Binding language contract** for `C-lab` (`-std=c99`) | §3.4 (Behavior taxonomy), §5.1.1.2 (Translation phases), §5.1.2 (Hosted/Freestanding & Abstract Machine), §6.2.5–6.2.6 (Types & representations), §6.3 (Promotions & UAC), §6.5 (Expressions, sequence points, aliasing), §6.10 (Preprocessor), §7.18 (`<stdint.h>`), Annex C & F |
| **CS:APP3e** | Randal E. Bryant & David R. O'Hallaron, *Computer Systems: A Programmer's Perspective* (3rd Ed.) | Mechanical bridge from C to two's complement, IEEE 754, x86-64 ISA, CPU pipelines, caches, & ELF linking | Ch. 1 (Tour), Ch. 2 (Representing & Manipulating Information: §2.1–§2.5), Ch. 3 (Machine-Level Representation of Programs: §3.1–§3.7), Ch. 6 (Memory Hierarchy: §6.1–§6.4), Ch. 7 (Linking: §7.1–§7.12) |
| **SysV-AMD64** | *System V Application Binary Interface — AMD64 Architecture Processor Supplement* (v1.0) | Host x86-64 calling convention, stack frame, red zone, `_start` stack, & ELF64 relocations | §3.1 (Fundamental types), §3.2 (Function calling sequence), §3.4 (Process initialization & `auxv`), §4.4 (Relocation types) |
| **AAPCS64** | ARM *Procedure Call Standard for the Arm 64-bit Architecture* | Cross-ISA comparison: Load/Store RISC with link register & condition flags | Registers `x0–x30`, `sp` 16B alignment, `wN` zero-extension, unsigned `char` default |
| **RV-psABI** | *RISC-V ELF psABI Specification* & *RISC-V Unprivileged ISA Manual* | Cross-ISA comparison: Minimal orthogonal flagless RISC | Registers `x0–x31` (`a0–a7`, `ra`, `sp`, `s0`), RV64 32-bit sign-extension invariant, `R_RISCV_*` relocations |
| **Linux-Man** | Local Ubuntu Linux Man-Pages (`man 1/2/3/5/7/8`) & `/usr/include/` | Offline ground truth for kernel syscalls, ELF structs, & glibc interfaces | `syscall(2)`, `syscalls(2)`, `write(2)`, `_exit(2)`, `elf(5)`, `proc(5)`, `operator(7)`, `ld.so(8)`, `/usr/include/elf.h` |

---

## 2. Complete Cross-Reference to Your Existing 8 C-Lab Resources

Every single topic from your previous notes and directories is preserved, de-duplicated, converted to strict ISO C99, and sequenced without forward-dependency violations:

| Lockdown Day | Starter-Pack Lab | Mapped Existing `C-lab` Files & Exact Sections |
| :---: | :--- | :--- |
| **Day 01** | `labs/day01_translation_elf_startup/` | • `../../01_compilation_pipeline/` (`pipeline.c`, `freestanding.c`, `Makefile`, `test.sh`)<br>• `../preprep/preprep_test1/` (`test.c`, `macro.s`, `gpt_explaination.md` §§1–10)<br>• `../module_01_week/phase_i_deep_dive_notes...md` (Modules 1 & 2, Labs 1A–2C, Mastery Check)<br>• `../../toolchain_references_matrix.md` (§§1–2, §4.1 Binutils, §5.4 ELF, §5.6 Syscall ABI) |
| **Day 02** | `labs/day02_data_model_twos_comp/` | • `../../modules/module_01.md` (§1.1 Two's Complement, §1.2 Endianness, Ex 1.2 `itob`, Ex 1.3 `bswap32`)<br>• `../module_01_week/day1_integer_types/types.c`<br>• `../module_01_week/gpt_module01_topics_expl.md` (Part 1 §§1–4, Part 6, Labs 1, 2, 6)<br>• `../module_01_week/phase_i_deep_dive_notes...md` (Example 2 `ub_opt.c`)<br>• `../module_01_week/week_plan.md` (Days 1 & 2) |
| **Day 03** | `labs/day03_ieee754_and_ast/` | • `../../modules/module_01.md` (§1.3 IEEE 754, §2 Snippet 1, §4 Traps 1.1, 1.3, 1.4, 1.7, §6 Probs 3 & 5)<br>• `../module_01_week/gpt_module01_topics_expl.md` (Parts 2, 3, 8, Labs 3 & 4)<br>• `../module_01_week/week_plan.md` (Days 3 & 4)<br>• `../module_01_week/Module_01_Progress_and_RIFT_Capstone.md` (§7.1–§7.2 Paper Gauntlet) |
| **Day 04** | `labs/day04_promotions_uac_gdb/` | • `../../modules/module_01.md` (§1.4 UAC, §3 Assembly `movswl`/`sarl`/`movzbl`, §4 Traps 1.2 & 1.5, §6 Probs 2 & 4)<br>• `../module_01_week/gpt_module01_topics_expl.md` (Parts 4 & 7, Lab 7)<br>• `../module_01_week/week_plan.md` (Day 5)<br>• `../../toolchain_references_matrix.md` (§3.1 GDB) |
| **Day 05** | `labs/day05_bitwise_isa_silicon/` | • `../../modules/module_01.md` (§2 Snippet 2 Kernighan `bitcount`, §4 Trap 1.6, Ex 1.1 `getbits`/`setbits`, §6 Prob 1)<br>• `../module_01_week/gpt_module01_topics_expl.md` (Parts 5, 9, 11–13, Lab 5)<br>• `../module_01_week/week_plan.md` (Day 6)<br>• `../../toolchain_references_matrix.md` (§1.4 Hybrid Alder Lake CPU, §4.3 `perf`) |
| **Day 06** | `labs/day06_telemetry_capstone/` | • `../module_01_week/week_plan.md` (Day 7: 32-Bit Binary Telemetry Header Engine) |
| **Day 07** | `labs/day07_rift_foundation/` | • `../module_01_week/Module_01_Progress_and_RIFT_Capstone.md` (§3 Completion Gate, §5.4–§5.5 Format & Checked Math, §6 Milestones 0–2, §7.3–§7.4 CRC32 & Header Paper Traces) |

---

## 3. Hour-by-Hour 7-Day Lockdown Schedule

### Day 01: Translation Pipeline, Preprocessor Token Engine & No-Libc Linux Startup
- **Block 1 (75m) — Study**: Read `docs/01_MANPAGES_HEADERS_BIBLE.md` + `phase_i_deep_dive_notes...md` + CS:APP3e §1.2 & §7.1–§7.9. Inspect `man 5 elf`, `man 2 syscall`, `/usr/include/elf.h`, and `/usr/include/x86_64-linux-gnu/asm/unistd_64.h`.
- **Block 2 (45m) — Paper**: Complete `worksheets/day01_pipeline_elf_paper.md` (token splicing, maximal munch, blue-painting, `R_X86_64_PC32` relocation formula $S + A - P$, initial `_start` stack diagram).
- **Block 3 (60m) — Dissect**: Run `make -C ../../01_compilation_pipeline test`, then build & trace `labs/day01_translation_elf_startup/ref_pp_phases` and `ref_nolibc_linux` (`start_x86_64.S` reading kernel `argc`, `argv`, and `auxv` `AT_PAGESZ` without `glibc`!).
- **Block 4 (75m) — Code**: Solve Drills `1.1–1.3` in `ex01_reloc_probe.c`; verify with `make check-day01`.
- **Block 5 (20m) — Audit**: Compare `syscall` (`x86-64`), `svc #0` (`aarch64`), and `ecall` (`riscv64`); log `reports/day01_report.md`.

### Day 02: Data Models, Object Representation, Endianness & $\mathbb{Z}/2^w\mathbb{Z}$ vs. Signed Overflow
- **Block 1 (60m) — Study**: Read `docs/02_UNIVERSAL_ISA_ABI_MANUAL.md` (§1–§2), K&R2 §1.1–1.4 & §2.1–2.2, CS:APP3e §2.1–§2.3, C99 §6.2.5–§6.2.6, `/usr/include/stdint.h`.
- **Block 2 (45m) — Paper**: Complete `worksheets/day02_types_twos_comp_paper.md` (LP64/ILP32/LLP64 widths, LE/BE memory maps, two's complement ring proofs, `CF` vs `OF` ALU flags, `INT_MIN` safe magnitude proof).
- **Block 3 (45m) — Dissect**: Run `ref_object_bytes` and `ref_ub_vrp_trap` (`-O0` hardware wrap vs `-O2` SSA VRP branch deletion vs UBSan runtime abort).
- **Block 4 (90m) — Code**: Solve Drills `2.1–2.4` in `ex02_twos_comp_codec.c` (`bswap32`, `safe_abs_i32`, `add_i32_checked`, K&R `itob`); verify `bswapl` / `rev` emission across ISAs via `isa_compare.sh`.
- **Block 5 (20m) — Audit**: Log `reports/day02_report.md` & pass Day 02 Oral Gate.

### Day 03: IEEE 754 Binary32/Binary64 Lattice, Expression AST & Sequence Points
- **Block 1 (60m) — Study**: Read `docs/05_C99_STANDARD_TRAPS_GATE.md` (§3–§5), K&R2 §2.3, §2.6, §2.8, §2.10–2.12, CS:APP3e §2.4, `man 7 operator`, `/usr/lib/gcc/x86_64-linux-gnu/15/include/float.h`.
- **Block 2 (60m) — Paper**: Complete `worksheets/day03_ieee754_ast_paper.md` (manual binary32/64 decodes, $0.1_{10}$ repeating fraction proof, ULP spacing at $2^{24}$, 20 AST parse trees + C99 sequence-point classifications).
- **Block 3 (45m) — Dissect**: Inspect `ref_ieee754_probe` and compare `NaN` comparison assembly (`ucomiss` + `setnp` on x86-64 vs `fcmp` on AArch64 vs `feq.s` on RISC-V).
- **Block 4 (75m) — Code**: Solve Drills `3.1–3.4` in `ex03_fp_and_ast.c` (`memcpy` bit-casting, raw IEEE 754 classifier, ULP distance calculator, mask-precedence fix).
- **Block 5 (20m) — Audit**: Log `reports/day03_report.md` & pass Day 03 Oral Gate.

### Day 04: Integer Promotions, Usual Arithmetic Conversions, Division Bias & GDB Triage
- **Block 1 (60m) — Study**: Read `docs/05_C99_STANDARD_TRAPS_GATE.md` (§2) & `docs/04_TOOLCHAIN_FORENSICS.md` (§3 GDB), K&R2 §2.7, C99 §6.3.1.1, §6.3.1.8, §6.5.5, CS:APP3e §3.4–§3.5, `man 1 gdb`.
- **Block 2 (60m) — Paper**: Complete `worksheets/day04_uac_div_gdb_paper.md` (20 mixed-type UAC traces on LP64 vs ILP32/LLP64 + signed division truncation-toward-zero bias proof).
- **Block 3 (45m) — Dissect**: Run `gdb -batch -x gdb_triage_commands.gdb` and interactive `gdb` (`stepi`, `info registers`, `x/16xb $rsp`, `disassemble /rm`) on `ref_uac_mechanics`.
- **Block 4 (75m) — Code**: Solve Drills `4.1–4.4` in `ex04_gdb_target.c` (UAC-safe `<`, promoted sum, Euclidean modulo, reverse-index underflow fix).
- **Block 5 (20m) — Audit**: Save GDB session transcript to `reports/day04_report.md`.

### Day 05: Bitwise Algebra, Host Alder Lake `BMI1/2` + `POPCNT`, 4-ISA Asm & Hybrid P/E Bench
- **Block 1 (60m) — Study**: Read `docs/02_UNIVERSAL_ISA_ABI_MANUAL.md` (§3–§5) & `docs/03_HOST_ALDERLAKE_SILICON.md`, K&R2 §2.9, C99 §6.5.7, `man 1 llvm-mca-21`, `man 1 taskset`.
- **Block 2 (45m) — Paper**: Complete `worksheets/day05_bitwise_isa_paper.md` (`blsr`/`blsi`/`blsmsk` identities, C99 shift UB traps, rotation without UB).
- **Block 3 (60m) — Dissect & Benchmark**: Run `isa_compare.sh labs/day05_bitwise_isa_silicon/isa_showcase.c` (`x86_64` vs `alderlake` `blsr`/`bextr`/`popcnt` vs `aarch64` `bfi`/`ubfx`/`cnt` vs `riscv64`) + run `bench_pe_cores` pinned to CPU `0` (P-core) vs CPU `8` (E-core).
- **Block 4 (90m) — Code**: Solve Drills `5.1–5.5` in `ex05_bit_engine.c` (`getbits`, `setbits`, UB-free `rightrot32`, SWAR `popcount`, `is_power_of_two`).
- **Block 5 (20m) — Audit**: Record P-core vs E-core `llvm-mca-21` & wall-clock tables in `reports/day05_report.md`.

### Day 06: Capstone A — 32-Bit Binary Telemetry Header Engine
- **Block 1 (45m) — Design & Paper**: Complete Part A of `worksheets/day06_capstone_rift_paper.md` (bitfield layout, exact masks, shift bounds).
- **Block 2 (90m) — Build**: Implement `telemetry_pack`, `telemetry_unpack`, and field extractors in `labs/day06_telemetry_capstone/src/telemetry.c`.
- **Block 3 (60m) — Torture Test**: Pass `make check-day06`, `make sanitize`, `make valgrind`, GDB breakpoint walk, and 4-ISA disassembly of `telemetry_pack`.
- **Block 4 (30m) — Dossier**: Complete `reports/day06_report.md`.

### Day 07: Capstone B — RIFT Storage Foundation (Milestones 0–2) & Final Lockdown Gate
- **Block 1 (60m) — Spec & Paper**: Read `labs/day07_rift_foundation/FORMAT.md`; complete Part B of `worksheets/day06_capstone_rift_paper.md` (32B File/Record headers + manual 8-step reflected CRC32 of `'A'` = `0x41`).
- **Block 2 (60m) — Audit Reference Core**: Study `rift_checked_math.c`, `rift_endian.c` (verify `aarch64` LE vs `aarch64_be` BE disassembly!), and `rift_crc32.c`.
- **Block 3 (90m) — Build**: Implement `rift_record_header_encode` and `rift_record_header_validate` in `src/ex07_record_header.c` against adversarial corruption/overflow unit tests.
- **Block 4 (45m) — Final Verification**: Run `make check-drills`, `make sanitize`, `make valgrind`, and the 5 GATE Mock Problems in `../../modules/module_01.md`.

---

## 4. Post-Lockdown Progression (`Modules 02–07` & `RIFT Milestones 3–10`)

Once all `24 / 24` drills pass at the end of Day 07, continue through the main repository in strict dependency order:
1. **`../../modules/module_02.md` + `../../03_gdb_mastery/`** $\rightarrow$ Control flow, jump tables, stack frames, crash triage.
2. **`../../modules/module_03.md` + `../../02_make_and_multifile/` + `../../05_binary_analysis/`** $\rightarrow$ Linkage, recursion, PLT/GOT, **RIFT Milestone 7 (`libriftcrc.so`)**.
3. **`../../modules/module_04.md` + `../../04_memory_sanitizers/`** $\rightarrow$ Pointers, array decay, `ptrdiff_t`, ASan/Valgrind heap mastery.
4. **`../../modules/module_05.md` + `../../06_gate_pointer_drills/`** $\rightarrow$ 2D row-major layout, Spiral Rule declarations, function pointers.
5. **`../../modules/module_06.md` + `../../07_capstone_projects/my_malloc/`** $\rightarrow$ Struct padding, arenas/free-lists, **RIFT Milestone 3 (Open-addressed Hash Index)**.
6. **`../../modules/module_07.md` + `../../07_capstone_projects/{minish,kv_store}/`** $\rightarrow$ POSIX file descriptors, `fsync`/`rename`, `strace`/`perf`, **RIFT Milestones 4–6 & 8–10**.
