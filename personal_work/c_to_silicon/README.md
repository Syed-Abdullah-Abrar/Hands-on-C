# C-to-Silicon: 7-Day Systems Engineering Lockdown Starter Pack

**Workspace Root:** `/home/uni-kernel/dev/Prog-Lang/C-lab/personal_work/c_to_silicon`  
**Language Contract:** Strict ISO/IEC 9899:1999 (`-std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes`)  
**Host Target:** Linux `7.0.0-43-generic` (`x86_64`, System V AMD64 ABI, `glibc 2.43`) on `12th Gen Intel Core i5-12450H` (4 Golden Cove P-Cores + 4 Gracemont E-Cores)  
**Cross-ISA Targets (Zero-Install via LLVM 21):** `x86_64-linux-gnu`, `aarch64-linux-gnu`, `aarch64_be-linux-gnu`, `riscv64-linux-gnu`

---

## 1. Mission & Architecture

This self-contained laboratory trains mechanical, first-principles mastery from **C99 source text down to CPU pipelines and the Linux kernel boundary** across one focused 7-day lockdown week.

Every topic is studied across **four distinct layers**:
1. **ISO C99 Abstract Machine**: Value representations, integer conversion ranks, sequence points, observable behavior ("as-if" rule), and the 4-way behavior taxonomy.
2. **Compiler Translation & IR**: Preprocessing token stream (`Phases 1–4`), `cc1` GIMPLE/SSA optimization (`-fdump-tree-optimized`), constant folding, dead-code elimination, and UB exploitation.
3. **Universal 5-Axis ISA & ABI Model**: Register organizations, status flags vs. flagless branching, stack frames, ELF relocations, and syscall traps compared across **x86-64**, **AArch64 (LE/BE)**, and **RISC-V RV64G**.
4. **Host Linux & Alder Lake Silicon**: Live inspection of `/proc`, `/sys`, `/usr/include/{elf.h,stdint.h}`, raw Ring-3 $\rightarrow$ Ring-0 `syscall` execution without `libc`, `BMI1`/`BMI2`/`POPCNT`/`MOVBE`, Intel CET `endbr64`, and Golden Cove P-core vs. Gracemont E-core pipeline throughput.

---

## 2. Directory Map

```text
c_to_silicon/
├── README.md                        # Entry point, daily protocol, and command reference
├── PROGRESS.md                      # Evidence-gated 7-day checklist & engineering log
├── Makefile                         # Master build, test, sanitizer, Valgrind, 4-ISA & MCA runner
├── compile_commands.json            # Generated per-TU database for Neovim clangd & CLion
├── mk/toolchain.mk                  # Shared strict C99 & LLVM-21 multi-ISA rules
├── include/c99_flightcheck.h        # Strict C99 static assertions, alignment, & drill harness
├── scripts/
│   ├── gen_compdb.py                # Regenerates compile_commands.json (make compdb)
│   ├── host_silicon_probe.sh        # Captures live CPU/cache/OS/ABI baseline (make probe)
│   └── isa_compare.sh               # Compiles & disassembles any .c file across 4 ISAs + MCA
├── docs/                            # Offline Reference Library (Read alongside manpages & K&R)
│   ├── 00_LOCKDOWN_ROADMAP.md       # 7-Day hour-by-hour plan + textbook/spec/C-lab index
│   ├── 01_MANPAGES_HEADERS_BIBLE.md # Offline man(1..8), /usr/include, /proc, & /sys guide
│   ├── 02_UNIVERSAL_ISA_ABI_MANUAL.md # x86-64 vs AArch64 vs RISC-V 64 complete 5-axis manual
│   ├── 03_HOST_ALDERLAKE_SILICON.md # Core i5-12450H caches, hybrid PMUs, BMI1/2, CET, VM
│   ├── 04_TOOLCHAIN_FORENSICS.md    # GCC/GIMPLE, GDB-17, ASan/UBSan, Valgrind, Binutils, strace
│   └── 05_C99_STANDARD_TRAPS_GATE.md # ISO C99 vs C17/C23, UAC, sequence points & GATE CSE traps
├── worksheets/                      # Closed-Compiler Paper Gauntlets (Solve BEFORE coding)
│   ├── TEMPLATE_TRACE.md
│   ├── day01_pipeline_elf_paper.md
│   ├── day02_types_twos_comp_paper.md
│   ├── day03_ieee754_ast_paper.md
│   ├── day04_uac_div_gdb_paper.md
│   ├── day05_bitwise_isa_paper.md
│   └── day06_capstone_rift_paper.md
├── labs/                            # 7 Progressive Hands-On Labs (Ref Demos + 24 Coding Drills)
│   ├── day01_translation_elf_startup/
│   ├── day02_data_model_twos_comp/
│   ├── day03_ieee754_and_ast/
│   ├── day04_promotions_uac_gdb/
│   ├── day05_bitwise_isa_silicon/
│   ├── day06_telemetry_capstone/
│   └── day07_rift_foundation/
└── reports/                         # Hardware baseline + your GDB, ELF, & benchmark logs
```

---

## 3. Quickstart Commands (Run Now)

```bash
cd /home/uni-kernel/dev/Prog-Lang/C-lab/personal_work/c_to_silicon

# 1. Probe your exact Linux kernel, Alder Lake caches, & ABI defaults into reports/
make probe

# 2. Regenerate compile_commands.json so Neovim (clangd) & CLion have zero false squiggles
make compdb

# 3. Build all 7 days of reference binaries & student drill harnesses under strict C99
make all

# 4. Run full infrastructure verification + view your current Lockdown Drill Scoreboard
make test

# 5. Run AddressSanitizer + UndefinedBehaviorSanitizer & Valgrind Memcheck across all labs
make sanitize
make valgrind

# 6. Emit 4-ISA assembly (x86_64, aarch64, aarch64_be, riscv64) + Alder Lake / Gracemont MCA
make isa
make mca

# 7. Check strict completion of your hands-on coding drills (starts PENDING; turns PASS as you code)
make check-drills
```

### Ad-Hoc Multi-ISA & Microarchitecture Inspector
Inspect any freestanding C99 source file across 4 architectures and both host core types in one command:
```bash
./scripts/isa_compare.sh labs/day05_bitwise_isa_silicon/isa_showcase.c bitfield_pack
```

---

## 4. Daily Lockdown Operating Protocol (`4–6 Hours / Day`)

Do **not** read passively and do **not** run the compiler to guess what an expression does. Execute every day in five strict blocks:

| Block | Duration | Action | Output Artifact |
| :--- | :---: | :--- | :--- |
| **1. Specs, Manpages & Headers** | `60–75 min` | Read the day's `docs/` manual, K&R sections, offline `man` pages, and `/usr/include` headers listed in `labs/day0N_*/README.md`. | Marginalia & authority boundary notes |
| **2. Closed-Compiler Paper Trace** | `45–60 min` | Solve every problem in `worksheets/day0N_*_paper.md` by hand (types, promotions, AST, sequence points, flags, hex bytes). | Completed `worksheets/day0N_*.md` |
| **3. Reference Dissection** | `45 min` | Build, run, and disassemble the day's `ref_*.c` / `.S` programs (`-O0` vs `-O2` vs `-march=alderlake`, `readelf`, `objdump`, `gdb`). | Annotated assembly & ELF notes |
| **4. Strict C99 Coding Drills** | `60–90 min` | Implement every `TODO(Day N, Drill K)` inside `ex0N_*.c` (or capstone `src/*.c`) until `make check-drills` passes under Debug, ASan/UBSan, Release, and Valgrind. | Passing `make check-day0N` |
| **5. Forensic Report & Oral Gate** | `20 min` | Record evidence in `reports/day0N_report.md` and answer the Oral Gate questions in `PROGRESS.md` aloud without looking at notes. | Updated `PROGRESS.md` |

---

## 5. Start Sequence

1. Read [docs/00_LOCKDOWN_ROADMAP.md](docs/00_LOCKDOWN_ROADMAP.md) for the complete 7-day curriculum and cross-reference map to all existing `C-lab` files.
2. Read [docs/01_MANPAGES_HEADERS_BIBLE.md](docs/01_MANPAGES_HEADERS_BIBLE.md) to set up your terminal manpage and `/usr/include` inspection workflow.
3. Open [PROGRESS.md](PROGRESS.md) and enter [labs/day01_translation_elf_startup/README.md](labs/day01_translation_elf_startup/README.md).
