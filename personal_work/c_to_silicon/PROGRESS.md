# 7-Day Lockdown Progress Ledger & Completion Gates

**Rule:** Never check a box merely because code compiled or a text was skimmed. Check a box **only** when the paper derivation, strict C99 code, sanitizer/Valgrind run, assembly trace, and closed-note oral explanation are verified.

---

## Summary Scoreboard

| Day | Focus Area | Paper Worksheet | Reference Lab | Coding Drills | 4-ISA / Silicon Audit | Report |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: |
| **01** | Translation Phases (1–8), ELF64 Relocations, Raw `_start` + `auxv` Syscalls | [ ] | [ ] | `0 / 3` | [ ] | [ ] |
| **02** | Data Models, Object Bytes, Endianness, $\mathbb{Z}/2^w\mathbb{Z}$ Ring & Signed Overflow VRP | [ ] | [ ] | `0 / 4` | [ ] | [ ] |
| **03** | IEEE 754 Binary32/64 Lattice, ULP Spacing, Expression AST & Sequence Points | [ ] | [ ] | `0 / 4` | [ ] | [ ] |
| **04** | Integer Promotions, Usual Arithmetic Conversions, Division Bias & GDB Triage | [ ] | [ ] | `0 / 4` | [ ] | [ ] |
| **05** | Bitwise Algebra, Alder Lake `BMI1/2` + `POPCNT`, 4-ISA Asm & P/E-Core Bench | [ ] | [ ] | `0 / 5` | [ ] | [ ] |
| **06** | Capstone A: 32-Bit Binary Telemetry Header Engine (`10,000` Vector Suite) | [ ] | [ ] | `0 / 2` | [ ] | [ ] |
| **07** | Capstone B: RIFT Storage Foundation (`FORMAT.md`, Checked Math, LE, CRC32) | [ ] | [ ] | `0 / 2` | [ ] | [ ] |

---

## Day-by-Day Verification Checklists

### Day 01 — Translation Pipeline, Preprocessor Token Engine & No-Libc Linux Startup
- [ ] **Readings & Manpages**: `docs/00_LOCKDOWN_ROADMAP.md`, `docs/01_MANPAGES_HEADERS_BIBLE.md`, `man 1 gcc`, `man 5 elf`, `man 2 syscall`, `man 2 write`, `man 2 _exit`, `/usr/include/elf.h` (`Elf64_Ehdr`, `Elf64_Shdr`, `Elf64_Rela`, `Elf64_auxv_t`), `/usr/include/x86_64-linux-gnu/asm/unistd_64.h`.
- [ ] **Paper Gauntlet**: Completed `worksheets/day01_pipeline_elf_paper.md` prior to running GCC.
- [ ] **Reference Dissection**: Verified `ref_pp_phases` (`-E -P`, `-dM -E`) and `ref_nolibc_linux` (`start_x86_64.S` + raw `auxv` `AT_PAGESZ` reader with `ldd` reporting `not a dynamic executable`).
- [ ] **Coding Drills (`ex01_reloc_probe.c`)**:
  - [ ] Drill 1.1: `ex01_eval_reloc_pc32(S, A, P)` — exact signed 32-bit PC-relative relocation math + range check.
  - [ ] Drill 1.2: `ex01_clamp_u32(val, lo, hi)` — single-evaluation `static inline`/function clamp replacing buggy macro.
  - [ ] Drill 1.3: `ex01_count_set_auxv_keys(...)` — scan mock `Elf64_auxv_t` array terminated by `AT_NULL`.
- [ ] **Oral Gate (Explain aloud without notes)**:
  - [ ] Why `gcc` is a driver rather than the compiler proper (`cc1`), and what `crt1.o`'s `_start` passes to `__libc_start_main`.
  - [ ] Why line splicing (Phase 2) runs before comment removal (Phase 3), and why `#`/`##` require two-level macro indirection.
  - [ ] Why Linux x86-64 `syscall` uses `%r10` instead of `%rcx` for Argument 4.

### Day 02 — Data Models, Endianness, $\mathbb{Z}/2^w\mathbb{Z}$ Ring & Signed Overflow UB
- [ ] **Readings & Manpages**: `docs/02_UNIVERSAL_ISA_ABI_MANUAL.md` (§1–§2), `man 7 ascii`, `/usr/include/stdint.h`, `/usr/lib/gcc/x86_64-linux-gnu/15/include/limits.h`, K&R §1.1–1.4 & §2.1–2.2.
- [ ] **Paper Gauntlet**: Completed `worksheets/day02_types_twos_comp_paper.md` (including `CF` vs `OF` flag traces).
- [ ] **Reference Dissection**: Inspected `ref_object_bytes` and `ref_ub_vrp_trap` (`-O0` hardware wrap vs `-O2` `xor %eax, %eax` branch deletion vs UBSan runtime trap).
- [ ] **Coding Drills (`ex02_twos_comp_codec.c`)**:
  - [ ] Drill 2.1: `ex02_bswap32(uint32_t x)` — pure bitwise byte-order reversal (verify `bswap` / `rev` codegen!).
  - [ ] Drill 2.2: `ex02_safe_abs_i32(int32_t x)` — returns `uint32_t` magnitude without signed overflow on `INT32_MIN`.
  - [ ] Drill 2.3: `ex02_add_i32_checked(int32_t a, int32_t b, int32_t *out)` — precondition overflow check without UB.
  - [ ] Drill 2.4: `ex02_itob(int n, char s[], size_t cap, int base)` — bounds-checked K&R base `2..36` converter safe on `INT_MIN`.
- [ ] **Oral Gate**:
  - [ ] Why plain `char` is signed on x86-64 Linux but unsigned on AArch64 and RISC-V Linux (`__CHAR_UNSIGNED__`), and how that breaks `char c = getchar()`.
  - [ ] Why the exact same hardware adder computes signed and unsigned addition while C99 makes signed overflow UB and unsigned wrap defined $\bmod\, 2^w$.

### Day 03 — IEEE 754 Floating-Point Lattice, Expression AST & Sequence Points
- [ ] **Readings & Manpages**: `docs/05_C99_STANDARD_TRAPS_GATE.md` (§3–§4), `man 7 operator`, `man 3 isnan`, `/usr/lib/gcc/x86_64-linux-gnu/15/include/float.h`, K&R §2.3, §2.6, §2.8, §2.10–2.12.
- [ ] **Paper Gauntlet**: Completed `worksheets/day03_ieee754_ast_paper.md` (binary32/64 decodes, $0.1_{10}$ repeating proof, 20 ASTs + sequence-point classifications).
- [ ] **Reference Dissection**: Verified `ref_ieee754_probe` (`memcpy` bit-punning, `16777216.0f + 1.0f`, `ucomiss` `PF=1` unordered `NaN` check vs AArch64 `fcmp` vs RISC-V `feq.s`).
- [ ] **Coding Drills (`ex03_fp_and_ast.c`)**:
  - [ ] Drill 3.1: `ex03_float_to_bits(float f)` & `ex03_bits_to_float(uint32_t u)` using strict-aliasing-safe `memcpy`.
  - [ ] Drill 3.2: `ex03_fp32_classify_bits(uint32_t bits)` — classify Zero, Subnormal, Normal, Inf, NaN purely from bitfields without `<math.h>`.
  - [ ] Drill 3.3: `ex03_fp32_ulp_distance(float a, float b, uint32_t *out_ulps)` — finite same-sign ULP distance (`NaN` rejected, `±0.0f` distance = `0`).
  - [ ] Drill 3.4: `ex03_eval_mask_eq_zero(uint32_t x, uint32_t mask)` — fix precedence trap `x & mask == 0`.
- [ ] **Oral Gate**:
  - [ ] Why `16777216.0f + 1.0f == 16777216.0f` while `+ 2.0f == 16777218.0f` under round-to-nearest-even.
  - [ ] Why operator precedence does **not** define operand evaluation order (`f() + g() * h()`), and why `i = i++` is UB rather than an exam puzzle.

### Day 04 — Integer Promotions, Usual Arithmetic Conversions, Division Bias & GDB
- [ ] **Readings & Manpages**: `docs/04_TOOLCHAIN_FORENSICS.md` (§3 GDB), `docs/05_C99_STANDARD_TRAPS_GATE.md` (§2 UAC), `man 1 gdb`, K&R §2.7, C99 §6.3.1.1 & §6.3.1.8.
- [ ] **Paper Gauntlet**: Completed `worksheets/day04_uac_div_gdb_paper.md` (20 mixed-type expressions across LP64 vs ILP32/LLP64).
- [ ] **Reference & GDB Dissection**: Ran `gdb -batch -x gdb_triage_commands.gdb ./build/ref_uac_mechanics_debug` AND stepped interactively through registers, stack bytes, and signed-division bias instructions (`sar` vs `shr`).
- [ ] **Coding Drills (`ex04_gdb_target.c`)**:
  - [ ] Drill 4.1: `ex04_safe_less_i32_u32(int32_t s, uint32_t u)` — mathematically true `<` comparison immune to UAC wraparound (`-1 < 1U` returns `true`!).
  - [ ] Drill 4.2: `ex04_u8_sum_no_overflow(uint8_t a, uint8_t b)` — exploit integer promotion cleanly without `-Wconversion` warnings.
  - [ ] Drill 4.3: `ex04_euclid_mod_i32(int32_t a, int32_t b, int32_t *out)` — non-negative Euclidean remainder $r \in [0, |b|-1]$ contrasting C99 truncating `%` (safe on `INT32_MIN % -1`).
  - [ ] Drill 4.4: Fix the mixed-signedness countdown/slice bug in `ex04_count_backward_sum(const int32_t *arr, size_t n)` discovered via GDB.
- [ ] **Oral Gate**:
  - [ ] Why `(long)-1 < (unsigned int)1` is `1` on Linux x86-64 (LP64) but `0` on 32-bit x86 (ILP32) and 64-bit Windows (LLP64).
  - [ ] Why a compiler cannot implement signed `x / 2` with a single arithmetic right shift `sar $1, %eax`.

### Day 05 — Bitwise Algebra, Alder Lake `BMI1/2` + `POPCNT`, 4-ISA Asm & P/E-Core Silicon
- [ ] **Readings & Manpages**: `docs/02_UNIVERSAL_ISA_ABI_MANUAL.md` (§3–§5), `docs/03_HOST_ALDERLAKE_SILICON.md`, `man 1 llvm-mca-21`, `man 1 taskset`, `man 1 perf`, K&R §2.9.
- [ ] **Paper Gauntlet**: Completed `worksheets/day05_bitwise_isa_paper.md` (`x & (x-1)`, `x & (~x+1U)`, C99 §6.5.7 shift UB conditions).
- [ ] **Multi-ISA & Silicon Dissection**: Ran `isa_compare.sh` on `isa_showcase.c` (`x86_64`, `alderlake` `blsr`/`bextr`/`popcnt`, `aarch64` `bfi`/`ubfx`/`cnt`, `riscv64`) and ran `bench_pe_cores` pinned to CPU `0` (Golden Cove P-core) vs CPU `8` (Gracemont E-core).
- [ ] **Coding Drills (`ex05_bit_engine.c`)**:
  - [ ] Drill 5.1: `ex05_getbits(uint32_t x, unsigned p, unsigned n, uint32_t *out)` — safe K&R Ex 2-6 bit extractor (validates `n` and `p`, handles `n == 32` without shift-by-32 UB!).
  - [ ] Drill 5.2: `ex05_setbits(uint32_t x, unsigned p, unsigned n, uint32_t y, uint32_t *out)` — safe K&R Ex 2-6 bitfield writer.
  - [ ] Drill 5.3: `ex05_rightrot32(uint32_t x, unsigned r)` — branchless/UB-free K&R Ex 2-8 rotation for **any** `r` (including `r == 0` and `r >= 32` — verify `rorl` / `ror` codegen!).
  - [ ] Drill 5.4: `ex05_popcount_swar(uint32_t x)` — parallel SWAR divide-and-conquer Hamming weight (zero loops, zero hardware intrinsics).
  - [ ] Drill 5.5: `ex05_is_power_of_two(uint32_t x)` — returns `true` iff $x = 2^k$ ($0$ rejected).
- [ ] **Oral Gate**:
  - [ ] Why `(x >> k) | (x << (32 - k))` invokes Undefined Behavior when `k == 0`, and how `(x >> k) | (x << ((-k) & 31U))` eliminates UB and compiles to a single `ror` instruction.
  - [ ] How your i5-12450H P-cores (`CPU 0–7`, `48 KiB` L1d) and E-cores (`CPU 8–11`, `32 KiB` L1d) differ in cache hierarchy and why unpinned microbenchmarks are invalid.

### Day 06 — Capstone A: 32-Bit Binary Telemetry Header Engine
- [ ] **Paper Gauntlet**: Completed Part A of `worksheets/day06_capstone_rift_paper.md` (mask & shift derivations).
- [ ] **Implementation (`labs/day06_telemetry_capstone/src/telemetry.c`)**:
  - [ ] Drill 6.1: `telemetry_pack(...)` — validates ranges + `NULL`, packs `[31:29] VERSION | [28:24] FLAGS | [23:12] LENGTH | [11:0] SEQUENCE`.
  - [ ] Drill 6.2: `telemetry_unpack(...)` + field extractors — recovers exact fields for $10,000+$ deterministic test vectors.
- [ ] **Verification**: Clean pass under Debug, ASan+UBSan, Valgrind (`0 errors, 0 leaks`), GDB step trace, and 4-ISA disassembly comparison (`telemetry_pack` on `x86_64` vs `aarch64` `bfi` vs `riscv64`).

### Day 07 — Capstone B: RIFT Binary Storage Foundation (Milestones 0–2)
- [ ] **Paper Gauntlet**: Completed Part B of `worksheets/day06_capstone_rift_paper.md` (`FORMAT.md` byte layout + manual 8-step reflected CRC32 trace of `'A'` = `0x41`).
- [ ] **Reference & Implementation (`labs/day07_rift_foundation/`)**:
  - [ ] Audited `rift_checked_math.c`, `rift_endian.c` (across LE `aarch64` and BE `aarch64_be`!), and `rift_crc32.c` (`"123456789"` $\rightarrow$ `0xCBF43926`).
  - [ ] Drill 7.1: `rift_record_header_encode(...)` — serializes the 32-byte RIFT Record Header with checked total size and both CRCs (`payload_crc32` and `record_crc32`).
  - [ ] Drill 7.2: `rift_record_header_validate(...)` — validates bounds, magic/type/reserved/DELETE invariants, and CRCs against corrupted adversarial buffers.
- [ ] **Final Lockdown Gate**: `make check-drills`, `make sanitize`, and `make valgrind` pass `24 / 24` drills with zero warnings and zero errors.

---

## Engineering Log Entries

Append one block below at the end of each day:

```text
Date: 2026-11-__
Day: 0_
Manpages & Headers Read:
Paper Worksheet Completed: worksheets/day0___.md
Drills Passed:
Assembly / ELF / GDB Insight Discovered:
Mistake or False Assumption Corrected:
Evidence Saved At: reports/day0__report.md
What I Still Need to Review Without Notes:
```
