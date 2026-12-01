# C Systems Learning Ledger and Capstone Specification

**Scope:** the seven-module GATE CSE / K&R roadmap shown in the study roadmap, the C and ELF/linker work completed in this conversation, and the Linux toolchain described in `HANDMANUAL.md`.

**Target environment recorded in the handmanual:** Linux x86-64, GCC 15.2, GNU GDB 17.1, GNU Make 4.4, GNU Binutils 2.46, CLion / PyCharm Pro, CodeScene CLI, and a `compile_commands.json` used by clangd and CLion. The manual's repository location is `/home/uni-kernel/dev/Prog-Lang/C-lab`. Keep your actual local paths authoritative if they differ.

**Important:** percentages in this document measure *topic coverage in the teaching plan*, not proven skill or exam readiness. Reading a section is not the same as passing its paper exercises, implementing it, and debugging it.

---

# 1. Coverage dashboard

## 1.1 Expected roadmap coverage after completing the material already assigned in this conversation

The following projection assumes you complete the Module 01 guide, every lab in it, the paper exercises, and the RIFT capstone milestones that reinforce those topics. It does **not** assume that you have studied future modules merely because the capstone uses some of their prerequisite concepts.

| Module | Roadmap title | Projected coverage after completing this package | Why |
|---|---|---:|---|
| Module 01 | Foundations, Types, Operators & Expressions | **100%** | All five listed GATE focus areas are addressed: two's complement, IEEE 754, precedence/associativity, usual arithmetic conversions, and bitwise operations. K&R sections still need to be read and checked against the guide; the completion gate below enforces that. |
| Module 02 | Control Flow & The Execution Stack | **10%** | Short-circuit evaluation and some stack/assembly observations have appeared. Multiway branching, switch tables, fall-through, loop invariants, stack-frame layout, and branch prediction have not been taught systematically. |
| Module 03 | Functions, Program Structure & Recursion | **30%** | Function calls, `main`, macros, some stack frames, and System V AMD64 argument registers have been discussed. Activation records, recursion trees, storage duration/linkage, and macro hazards need full treatment. |
| Module 04 | Pointers & Arrays — The Core of C | **5%** | We have used pointers in examples, but pointer arithmetic, array decay, scaling, bounds, and string/array semantics have not been taught as a module. |
| Module 05 | Advanced Pointers & Complex Declarations | **0%** | Multidimensional layout, pointer-to-array versus array-of-pointers, function pointers, and complex declarations remain open. |
| Module 06 | Structures, Unions & Dynamic Memory Management | **5%** | ELF structures and memory terminology have appeared, but C structure layout, padding, unions, bit-fields, allocation, ownership, and allocator design remain open. |
| Module 07 | Standard I/O & The UNIX System Interface | **15%** | `printf`, `puts`, dynamic linking, and the idea of system calls have appeared. Stream buffering, file descriptors, robust I/O, syscall boundaries, and POSIX interfaces remain to be studied and practiced. |

### Text progress bars

```text
Module 01  Foundations / Types / Operators     [██████████] 100%  (conditional)
Module 02  Control Flow / Execution Stack      [█░░░░░░░░░]  10%
Module 03  Functions / Structure / Recursion   [███░░░░░░░]  30%
Module 04  Pointers / Arrays                   [█░░░░░░░░░]   5%
Module 05  Advanced Pointers                   [░░░░░░░░░░]   0%
Module 06  Structures / Unions / Memory        [█░░░░░░░░░]   5%
Module 07  Standard I/O / UNIX Interface       [██░░░░░░░░]  15%
```

**Why Module 01 is marked conditional:** the topic coverage is present in the guide, but the 100% becomes earned only after (1) reading the specified K&R sections, (2) completing the labs, (3) solving the exercises on paper before running code, and (4) passing the completion gate in Section 3. If you only read the guide, record it as *covered*, not *mastered*.

## 1.2 Current exposure versus verified ability

At the time this file was created:

- **Discussed:** Module 01's five GATE focus areas, introductory C types and conversions, macro preprocessing, a GCC compilation pipeline, some x86-64 assembly, and ELF/linker internals.
- **Demonstrated earlier in conversation:** a macro example was compiled and run; `gcc -E` output was mistakenly executed as if it were a binary, then the distinction between preprocessed C text and an executable was examined; the user inspected `.i`, `.s`, `.o`, ELF headers, and disassembly.
- **Not yet evidenced:** completion of the Module 01 hands-on exercises, a formal paper exam, sanitizer-driven debugging, a GDB session, a `strace` investigation, a `perf` profile, or an end-to-end capstone.

Do not mark a tool as mastered until you have produced a small evidence artifact: a command transcript, a debugger note, a test report, or a diagram with your own explanation.

## 1.3 Cross-cutting toolchain coverage

| Toolchain skill | Current status | Evidence required to call it complete |
|---|---|---|
| Preprocessor / macros | Discussed and previously exercised | Save `.i`; explain object-like, function-like, stringification, token pasting, conditional compilation, and macro side-effect hazards. |
| GCC stage control | Partially explored | Reproduce `.i`, `.s`, `.o`, executable; explain the driver versus `cpp`, `cc1`, assembler, and linker. |
| Assembly reading | Partially explored | Annotate a function at `-O0` and `-O2`; map instructions to C expressions and ABI registers. |
| ELF sections / headers | Inspected and explained | Produce your own `readelf -h -S -l` report and distinguish section headers from program headers. |
| Symbols / relocations / GOT / PLT | Explained; lab proposed but not yet demonstrated by you | Inspect a relocatable object and a PIE/shared-library executable; correlate symbols, relocations, PLT entries, and GOT slots. |
| `nm`, `readelf`, `objdump` | Used in earlier exploration | Include a repeatable binary-forensics transcript in the project report. |
| GDB | Not yet practically evidenced | Breakpoint, step, backtrace, register and memory inspection, watchpoint, and crash triage. |
| ASan / UBSan | Not yet practically evidenced | Demonstrate a controlled memory error and a separate undefined arithmetic/shift error; then fix both. |
| `strace` | Not yet practically evidenced | Explain the syscall sequence for a database operation and distinguish libc calls from kernel syscalls. |
| `perf` | Not yet practically evidenced | Produce a baseline and optimized profile; discuss event availability and measurement noise. |
| Neovim / LazyVim / clangd | Environment stated; integration not verified in this conversation | Confirm clangd reads `compile_commands.json`, diagnostics match the build flags, and DAP configuration actually launches a debugger. |
| CLion | Available according to handmanual; not yet verified in this conversation | Open the project as a Compilation Database project, set a debug configuration, hit a breakpoint, inspect memory and disassembly. |
| GNU Make / multi-file builds | Environment and intended labs recorded; not yet demonstrated in this conversation | Build multiple translation units with generated dependency files (`-MMD -MP`) and prove header edits trigger correct recompilation. |
| CodeScene | CLI and local rules recorded in handmanual; not yet demonstrated in this conversation | Validate rules, run analysis, and address the reported code-health issues without gaming the metrics. |

---

# 2. What we have studied in this conversation

This section records the actual subject matter discussed. It is not a claim that every listed practical experiment has been completed.

## 2.1 C entry point and compilation diagnostics

We examined a minimal program of the form:

```c
#include <stdio.h>
main() { printf("Hello, world"); }
```

The compiler warning/error about an implicit `int` return type led to the correct modern form:

```c
#include <stdio.h>

int main(void)
{
    printf("Hello, world\n");
    return 0;
}
```

Key points:

- Declare the return type explicitly.
- Use `int main(void)` when `main` takes no arguments.
- In hosted C, reaching the closing brace of `main` is equivalent to returning zero in C99 and later; explicitly writing `return 0;` is still clear and conventional.
- A function declaration with an empty parameter list, such as `int f();`, is not the same as a prototype that says no parameters. Use `int f(void);` when no arguments are accepted.

## 2.2 Preprocessing and macros

We discussed:

- `#define` object-like macros.
- Function-like macros and textual substitution.
- Stringification with `#`.
- Token pasting with `##`.
- Conditional compilation such as `#if DEBUG`.
- Why macro expansion happens before ordinary compilation.
- Why parentheses matter in macro definitions and why arguments with side effects are hazardous.

A macro demonstration was compiled and run. The preprocessor was then invoked with:

```bash
gcc -E test.c -o macro
```

The resulting file was preprocessed C text, not an executable. Attempting `./macro` caused the shell to interpret C declarations as shell commands. The correct workflow is to use a clear suffix and compile separately:

```bash
gcc -E test.c -o macro.i
gcc -S test.c -o macro.s
gcc -c test.c -o macro.o
gcc test.c -o macro
./macro
```

## 2.3 Compilation pipeline

We explored the conceptual chain:

```text
source.c
   |
   v
preprocessor  -> source.i
   |
   v
compiler      -> assembly.s
   |
   v
assembler     -> object.o
   |
   v
linker        -> executable
   |
   v
loader / runtime startup / main
```

We also discussed GCC as a compiler *driver*: GCC invokes the relevant stages and supplies startup objects and library/linker arguments. It is not itself synonymous with the linker.

## 2.4 Assembly observations

We inspected x86-64 disassembly and discussed:

- `push`, `pop`, `mov`, `lea`, `sub`, `call`, `ret`, `leave`.
- Stack-frame setup and teardown at `-O0`.
- RIP-relative addressing and position independence.
- The distinction between computing an address with `lea` and loading from memory with a memory-source `mov`.
- The common System V AMD64 integer/pointer argument registers: `rdi`, `rsi`, `rdx`, `rcx`, `r8`, `r9`.
- Variadic-call metadata in `%al` for vector-register arguments under the System V AMD64 ABI.
- Constant folding: for example, a macro expression like `SQUARE(5)` can be expanded and folded by the compiler so no run-time multiplication remains.
- Why `printf` may be optimized into `puts` for a simple newline-terminated string.

Do not memorize the exact helper functions emitted by one GCC build. Functions such as `register_tm_clones`, `deregister_tm_clones`, `__do_global_dtors_aux`, and `frame_dummy` are toolchain/runtime implementation details. Learn how to identify their sections and symbols, but treat their exact code as compiler-version-dependent.

## 2.5 ELF and linker internals

We covered the conceptual role of:

- ELF headers and file types (`ET_REL`, `ET_EXEC`, `ET_DYN`).
- Sections such as `.text`, `.rodata`, `.data`, `.bss`, `.symtab`, `.strtab`, `.dynsym`, `.dynamic`, `.rela.text`, `.rela.plt`, `.got`, `.got.plt`, `.plt`, and `.eh_frame`.
- The difference between sections (linker/tooling organization) and segments (loader mapping view).
- Symbol entries, undefined symbols, definitions, binding, visibility, and symbol tables.
- `nm` letters such as `U`, `T`, `D`, `B`, `R`, and weak/local variants.
- Static symbol resolution and archive extraction order.
- Relocation entries and the ideas behind `S`, `A`, `P`, `B`, `G`, `GOT`, and `L`.
- Common x86-64 relocation families including `R_X86_64_64`, `PC32`, `PLT32`, `GOTPCREL`, `RELATIVE`, `GLOB_DAT`, and `JUMP_SLOT`.
- GOT indirection, PLT dispatch, lazy/eager binding, dynamic symbol resolution, and RELRO.
- The dynamic loader and `DT_NEEDED` dependencies.

Practical commands introduced:

```bash
file ./program
readelf -h ./program
readelf -S -W ./program
readelf -l ./program
readelf -Ws ./program
readelf --dyn-syms -W ./program
readelf -r ./program
readelf -d ./program
nm ./program
objdump -d -Mintel ./program
objdump -dr -Mintel object.o
objdump -R ./program
ldd ./program
LD_DEBUG=libs,bindings ./program
```

The earlier ELF/linker explanation included a proposed two-file/static-library/shared-library lab. It remains an assignment until you have run it and saved your own output.

## 2.6 Module 01 topic set

The Module 01 teaching guide covered these GATE focus areas:

1. Integer types, ranges, integer promotions, and object representation.
2. Two's complement: decode, encode, range, asymmetry, and the relation to binary addition.
3. Signed overflow versus defined unsigned modulo arithmetic.
4. IEEE 754 binary32/binary64 fields, exponent bias, significand, normal/subnormal values, signed zero, infinity, NaN, precision and rounding.
5. Operator precedence and associativity.
6. The crucial distinction between parsing/grouping and evaluation sequencing.
7. Undefined behavior involving unsequenced modifications.
8. Integer promotions and usual arithmetic conversions.
9. Signed/unsigned comparison traps and integer-division conversions.
10. Bitwise AND, OR, XOR, NOT, shifts, masks, packing and field extraction.
11. Constants, suffixes, character constants and string-literal mutability.
12. Practical GCC experiments, warnings, sanitizers, assembly comparison, and paper questions.

The previous guide used C17 in example commands for general teaching. Your handmanual specifies strict ISO C99 for the lab repository. For future repository work, use the repository's declared standard unless a lab explicitly compares standards. In particular, never silently import a C23 guarantee into a C99 exercise: C99 and the x86-64 target's actual representation must be discussed separately.

---

# 3. Module 01 completion gate

You may mark Module 01 as **100% complete** only when all of the following are true.

## 3.1 Reading gate

- [ ] Read K&R 2nd Edition Chapter 1, §§1.1–1.4.
- [ ] Read K&R 2nd Edition Chapter 2, §§2.1–2.12.
- [ ] For every section, write a one-paragraph summary in your own words.
- [ ] List every statement in K&R that depends on a machine/implementation assumption and compare it with modern C and your Linux x86-64 target.

## 3.2 Paper gate

Without running code, solve:

- [ ] At least 10 two's-complement conversions, including boundary values.
- [ ] At least 10 signed/unsigned conversion and comparison problems.
- [ ] At least 10 usual-arithmetic-conversion problems where you state each operand's type after promotion.
- [ ] At least 10 precedence/associativity parses, including relational/bitwise combinations.
- [ ] At least 5 sequencing/undefined-behavior classifications with a standards-based explanation.
- [ ] At least 5 IEEE 754 decode/encode and precision problems.
- [ ] At least 10 bit-mask/shift problems, checking the validity of every shift count.

For every expression question, write:

1. Original operand types.
2. Promotions/conversions.
3. Parse tree / grouping.
4. Sequencing facts.
5. Result type.
6. Whether the behavior is defined, implementation-defined, unspecified, or undefined.
7. Numeric result only after the above steps.

## 3.3 Coding gate

- [ ] Complete the Module 01 integer, representation, floating-point, operator, bitwise, and UB labs.
- [ ] Compile with strict warnings.
- [ ] Compile a debug/sanitized build.
- [ ] Compile an optimized `-O2` build and compare assembly for selected expressions.
- [ ] Explain why sanitizer silence does not prove correctness.

## 3.4 Oral-explanation gate

You should be able to explain these without notes:

- [ ] Why two's complement has one more negative value than positive values.
- [ ] Why unsigned wraparound is defined but signed overflow is not.
- [ ] Why `-1 < 1U` can be false.
- [ ] Why `double x = 5 / 2;` yields `2.0`.
- [ ] Why `0.1` is not exactly representable in binary floating point.
- [ ] Why precedence does not define evaluation order.
- [ ] Why `i++ + i++` is not a puzzle with one answer but undefined behavior.
- [ ] How masks set, clear, toggle and test bits.

---

# 4. Your local toolchain: operating contract

The handmanual records this environment and a repository organized into compilation, multi-file builds, GDB, sanitizers, binary analysis, pointer drills, and capstones. Use the handmanual as the local operational source of truth; this section turns those tools into mandatory evidence for the capstone.

## 4.1 First diagnostic

Run this before changing anything:

```bash
bash /home/uni-kernel/dev/Prog-Lang/C-lab/setup_check.sh
```

Then capture versions and availability:

```bash
uname -a
gcc --version
gdb --version
make --version
readelf --version
objdump --version
nm --version
clangd --version
nvim --version

for tool in strace perf codelldb clion cs; do
    printf '%-12s' "$tool"
    command -v "$tool" || true
done
```

Do not publish access tokens or credentials in your report. If a tool is absent, record `NOT INSTALLED`; do not quietly substitute another tool and claim the named tool was tested.

## 4.2 Compiler profiles

The handmanual's strict baseline is:

```bash
gcc -std=c99 -Wall -Wextra -Werror -pedantic \
    -Wstrict-prototypes -Wmissing-prototypes \
    -g3 -fno-omit-frame-pointer
```

Use distinct build profiles rather than one giant command that mixes goals:

**Debug:**

```bash
gcc -std=c99 -Wall -Wextra -Werror -pedantic \
    -Wstrict-prototypes -Wmissing-prototypes \
    -O0 -g3 -fno-omit-frame-pointer \
    source.c -o program-debug
```

**Sanitized:**

```bash
gcc -std=c99 -Wall -Wextra -Werror -pedantic \
    -O1 -g3 -fno-omit-frame-pointer \
    -fsanitize=address,undefined \
    -fno-sanitize-recover=all \
    source.c -o program-sanitize
```

**Optimized:**

```bash
gcc -std=c99 -Wall -Wextra -Werror -pedantic \
    -O2 -DNDEBUG \
    source.c -o program-release
```

Use the same sanitizer flags at both compilation and final link steps. If the project is multi-file, every translation unit must receive the relevant instrumentation flags and the final link must include the sanitizer runtime.

### Sanitizer accuracy notes

- AddressSanitizer is useful for many heap/stack/global out-of-bounds accesses and use-after-free errors; it can also detect double-free and related allocator errors.
- Leak detection is available through LeakSanitizer on supported Linux/GCC configurations, but confirm that it is active in your actual run. `-fsanitize=address` is not a universal guarantee of leak reporting on every platform/runtime.
- UndefinedBehaviorSanitizer detects a defined set of instrumentable undefined behaviors, including signed integer overflow and many invalid shifts. It does **not** detect every possible undefined behavior.
- Ordinary unsigned integer wraparound is defined by C, so `-fsanitize=undefined` does not treat all unsigned wraparound as a bug. If the design forbids unsigned wraparound, add explicit checked arithmetic and tests; do not expect UBSan to infer your policy.
- ASan/UBSan are not a complete replacement for Valgrind/Memcheck. In particular, do not claim that they detect every uninitialized read or every memory-lifetime error.
- Sanitizers only inspect executed paths. A clean test run is evidence, not a proof.

Optional controlled run:

```bash
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
./program-sanitize
```

If leak detection is unavailable in the installed runtime, record that fact and keep explicit allocation/free accounting in the tests.

## 4.3 GDB protocol

Build with `-g3 -O0 -fno-omit-frame-pointer`, then:

```bash
gdb -q ./program-debug
```

Useful GDB commands:

```gdb
break main
run
next
step
finish
bt full
info locals
info args
info registers
x/16xb $rsp
x/8gx $rsp
disassemble /m main
watch some_struct.field
continue
```

For a crash, the handmanual's triage pattern is:

```bash
gdb -q -ex run -ex 'bt full' -ex quit ./buggy_binary
```

Inside GDB, inspect `info registers`, disassemble around `$rip`, inspect `$rsp`, and use a hardware watchpoint when you need to find the instruction that corrupts a field.

## 4.4 Neovim / LazyVim / clangd / codelldb

- Keep `compile_commands.json` at the project root and make sure clangd sees the same `-std=c99` and include paths as GCC.
- In Neovim, inspect the LSP status with the commands available in your installed LazyVim version (for example, `:LspInfo` where provided, or `:checkhealth vim.lsp`). Check `:Lazy` and `:Mason` to see which plugins and language tools are actually installed.
- Verify executables with `command -v clangd` and `command -v codelldb`.
- codelldb is an LLDB Debug Adapter Protocol server; it is not GDB. Do not assume that installing clangd automatically installs codelldb or that the LazyVim clangd extra installs a DAP configuration.
- Your handmanual's `<leader>db`, `<leader>dd`, `<leader>dn`, etc. are documented under the **JetBrains IdeaVim** configuration. They are not proof that the same mappings exist in your Neovim configuration. Verify your own LazyVim keymaps before relying on them.
- Terminal GDB remains the required baseline. Neovim DAP/codelldb and CLion debugging are additional interfaces to practice, not substitutes for understanding breakpoints, frames, registers and memory.

## 4.5 CLion

The handmanual specifies:

```bash
clion /home/uni-kernel/dev/Prog-Lang/C-lab
```

Open the directory as a Compilation Database project. If CLion does not index the commands automatically, load `compile_commands.json` as the manual describes. Use CLion for source navigation, breakpoints, variable inspection, memory view, and assembly view. Continue to preserve terminal commands and logs so the work is reproducible outside the IDE.

## 4.6 `strace`: system-call tracing

Start with:

```bash
strace -f -o trace.log ./program-debug
less trace.log
strace -c ./program-debug
```

For a file-backed database project, narrow the event set:

```bash
strace -f -yy -e trace=openat,close,read,write,pread64,pwrite64,lseek,fsync,fdatasync,ftruncate,rename,renameat,fcntl ./rift ...
```

Important distinction: `printf` is a C library function, not a Linux syscall. It typically formats data into a `FILE` stream buffer; a syscall such as `write` happens when that buffer is flushed (for example, due to line buffering on a terminal, `fflush`, or process exit). Do not expect one `printf` call to correspond to exactly one `write` syscall.

## 4.7 `perf`: performance and hardware counters

First inspect the events your machine exposes:

```bash
perf list
```

Then measure a release build:

```bash
perf stat -e cycles,instructions,cache-references,cache-misses \
    ./rift benchmark --records 100000
```

If an event is unsupported or permissions prevent access, record the exact error. Event availability depends on CPU PMU support, kernel configuration, and `perf_event_paranoid` policy. Do not invent cache-miss measurements when the event could not be collected. Compare repeated runs and discuss noise, warm/cold cache effects, and whether the program is CPU-bound or I/O-bound.

## 4.8 Binutils / ELF evidence

For every important executable and shared object, save:

```bash
file ./rift
readelf -h ./rift
readelf -S -W ./rift
readelf -l ./rift
readelf -d ./rift
readelf -Ws ./rift
readelf -r ./rift
nm -n ./rift
objdump -d -M intel ./rift
objdump -dr -M intel build/object.o
```

The report must connect at least one C-level function to its symbol, section, machine instructions, and (where relevant) relocation / PLT / GOT mechanism.

## 4.9 GNU Make and compilation database

The handmanual's modular-build lab uses header guards and generated dependency tracking with `-MMD -MP`. The capstone must use separate `.c` and `.h` files and a Makefile. Touch a header and prove that only the dependent translation units rebuild.

`compile_commands.json` is the shared source of exact per-translation-unit compiler arguments for clangd and CLion. If the file is generated or edited, verify that its paths and flags match the actual build.

## 4.10 CodeScene

The handmanual records these local warning thresholds:

- Function length: 70 LOC.
- Cyclomatic complexity: 9.
- Nesting depth: 3.
- Maximum arguments: 4.
- Bumpy-road nesting depth: 2.

It also documents:

```bash
cs rules-config validate
cs check-rules path/to/file.c
cs delta --staged
cs check path/to/file.c
```

These are local project quality gates, not ISO C rules and not substitutes for tests. Keep any CodeScene personal access token in the environment; never commit it to the repository or include it in a public log.

---

# 5. Capstone: RIFT — Reliable Indexed File Transactions

**Difficulty:** very high. This is a staged systems-engineering project, not a short exercise.

**Mission:** build a crash-recoverable, append-only binary key-value database in strict C99. It must survive deliberately truncated/corrupted log tails, recover its in-memory index, compact safely, and provide evidence from sanitizers, GDB, `strace`, `perf`, and ELF/binutils that explains how the implementation behaves all the way from C source to kernel interface and machine code.

The handmanual already identifies an append-only key-value store with CRC32, an in-memory hash index, compaction, and crash recovery as one of the capstone directions. RIFT raises the difficulty by requiring a documented binary format, checked arithmetic, torn-write recovery, adversarial tests, durability reasoning, and a full toolchain dossier.

## 5.1 What you are building

A command-line program named `rift` with commands such as:

```text
rift init DB
rift put DB KEY VALUE
rift get DB KEY
rift del DB KEY
rift list DB
rift verify DB
rift stats DB
rift compact DB
rift benchmark DB
```

The program maintains:

1. A durable append-only log on disk.
2. A rebuilt in-memory index mapping keys to the latest live value and its record location.
3. A CRC32 integrity check for each record.
4. Recovery logic that distinguishes an incomplete final record from corruption in the middle of the file.
5. A compaction operation that rewrites only the latest live records and replaces the old database safely.
6. A deterministic test harness that creates valid, truncated, corrupted, and adversarial database files.

**Non-goal:** this is not a distributed database and does not promise multi-process transactions in the base version. Start with a single-writer process and document that contract. File locking is an advanced extension.

## 5.2 Required language and platform contract

- Language: ISO C99 (`-std=c99`).
- Target: Linux x86-64 POSIX environment.
- Use fixed-width integer types from `<stdint.h>` where available, and check the required types exist on the target.
- Use explicit byte serialization. Do **not** write a native C `struct` directly to disk and assume its padding, alignment, or endianness is a stable file format.
- Use checked arithmetic before every file-offset, allocation-size, and record-size calculation.
- Use clear ownership rules for every heap allocation.
- No `gets`, no unbounded string copies, no silent truncation, and no unchecked `strcpy`/`sprintf`.
- No reliance on signed overflow, invalid shifts, misaligned pointer casts, or undefined behavior.
- All public functions have prototypes in headers; internal functions are `static` where appropriate.
- Keep functions focused and within the CodeScene local thresholds where practical.

## 5.3 Required architecture

Suggested directory layout:

```text
rift/
├── README.md
├── DESIGN.md
├── FORMAT.md
├── Makefile
├── compile_commands.json
├── include/
│   ├── rift.h
│   ├── rift_format.h
│   ├── rift_index.h
│   ├── rift_crc32.h
│   └── rift_io.h
├── src/
│   ├── main.c
│   ├── cli.c
│   ├── format.c
│   ├── crc32.c
│   ├── index.c
│   ├── log.c
│   ├── recovery.c
│   ├── compact.c
│   ├── io.c
│   └── checked_math.c
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── corruption/
│   ├── crash/
│   └── fuzz/
├── fixtures/
└── reports/
    ├── paper-traces/
    ├── gdb/
    ├── sanitizers/
    ├── strace/
    ├── perf/
    └── elf/
```

You may change filenames, but keep the responsibilities separated. `main.c` must not become a giant function that implements the database.

## 5.4 Binary format specification

You must write `FORMAT.md` before implementing the storage engine. The following is the required starting format; you may improve it only if you document the change and regenerate all hand calculations.

### File header: 32 bytes

All multi-byte integers are little-endian **on disk**, independent of the host CPU's byte order.

| Byte offset | Width | Field | Rule |
|---:|---:|---|---|
| 0 | 8 | Magic | Eight fixed bytes: `R I F T D B 0 1` |
| 8 | 2 | Format version | Unsigned 16-bit LE; version 1 |
| 10 | 2 | Header size | Unsigned 16-bit LE; must equal 32 |
| 12 | 4 | Flags | Unsigned 32-bit LE; unknown mandatory flags are rejected |
| 16 | 8 | Creation timestamp | Unsigned 64-bit LE; document units and clock source |
| 24 | 4 | Reserved | Must be zero in version 1 |
| 28 | 4 | Header CRC32 | CRC of bytes 0 through 27 |

### Record header: 32 bytes

A record is followed by `key_len` bytes and then `value_len` bytes.

| Byte offset | Width | Field | Rule |
|---:|---:|---|---|
| 0 | 4 | `total_size` | Total record bytes, including 32-byte header and payload |
| 4 | 1 | `type` | `1 = PUT`, `2 = DELETE` |
| 5 | 3 | Reserved | Must be zero in version 1 |
| 8 | 8 | `sequence` | Monotonically increasing unsigned sequence number |
| 16 | 4 | `key_len` | Unsigned 32-bit key length; zero is rejected in version 1 |
| 20 | 4 | `value_len` | Unsigned 32-bit value length; DELETE requires zero |
| 24 | 4 | `payload_crc32` | CRC32 over `key_bytes || value_bytes` |
| 28 | 4 | `record_crc32` | CRC32 over header bytes 0..27 followed by payload bytes |
| 32 | variable | Payload | Key bytes followed by value bytes; no implicit NUL terminators |

Required validation:

- `total_size >= 32`.
- `total_size == 32 + key_len + value_len`, computed with checked arithmetic.
- `key_len` and `value_len` must respect documented configured limits.
- `DELETE` must have `value_len == 0`.
- Unknown record types and nonzero reserved bytes are rejected.
- Sequence numbers must be monotonic according to the policy you document.
- Both CRC fields must match.
- A record must fit entirely inside the file before the parser reads its payload.

Use a published CRC-32/ISO-HDLC-compatible parameter set and document it exactly: reflected polynomial `0xEDB88320`, initial value `0xFFFFFFFF`, reflected input/output, final XOR `0xFFFFFFFF`. Your CRC implementation must be tested against known test vectors, including the ASCII byte sequence `123456789` whose standard CRC-32 result is `0xCBF43926`.

### Serialization rules

Implement functions like:

```c
void store_u16_le(unsigned char out[2], uint16_t value);
void store_u32_le(unsigned char out[4], uint32_t value);
void store_u64_le(unsigned char out[8], uint64_t value);
uint16_t load_u16_le(const unsigned char in[2]);
uint32_t load_u32_le(const unsigned char in[4]);
uint64_t load_u64_le(const unsigned char in[8]);
```

You may change the API to return status where necessary. The important requirement is that encoding and decoding operate on byte arrays explicitly. Do not cast an arbitrary `unsigned char *` to `uint32_t *` and dereference it: that can violate alignment and aliasing rules and assumes host byte order.

## 5.5 Required checked-arithmetic primitives

Before writing the parser, implement and test checked helpers for:

- `size_t` addition.
- `size_t` multiplication.
- Converting a file length / offset to an addressable `size_t` only after range validation.
- `offset + length <= file_size` without allowing the addition itself to overflow.
- `32 + key_len + value_len` without overflow.
- Hash-table capacity growth without overflow.
- Sequence increment without wraparound.

A robust range check uses the pattern:

```c
if (offset > file_size || length > file_size - offset) {
    /* out of range */
}
```

Do not use `offset + length <= file_size` until you have proved the addition cannot overflow.

Define maximum key size, maximum value size, and maximum record size. Reject unreasonable inputs cleanly rather than attempting unbounded allocations.

## 5.6 Required index

Implement an in-memory hash index with:

- A documented hash function.
- Collision handling by open addressing.
- Explicit empty / occupied / tombstone states.
- A maximum load factor and a tested resize policy.
- Correct deletion semantics.
- Replacement semantics for repeated PUT operations on the same key.
- No dangling pointers after value replacement or table resize.
- A memory ownership table in `DESIGN.md` describing who allocates and frees every key/value/table allocation.

The index is rebuilt by scanning the log on startup. The durable log is the source of truth; the index is disposable derived state.

## 5.7 Required I/O discipline

Use POSIX file operations and handle their real behavior:

- `open` / `close`.
- `read` or `pread` for scanning.
- `write` or `pwrite` for appending.
- `fstat` for file size and type checks.
- `ftruncate` for repairing a torn final tail.
- `fsync` for durability barriers.
- `rename` for compaction replacement.

Required robust-I/O behavior:

- Retry on `EINTR` where appropriate.
- Handle short reads and short writes.
- Distinguish EOF from an I/O error.
- Check every syscall result.
- Preserve and report useful `errno` context.
- Never assume one `write` writes the entire record.
- Document when the program uses file offsets and how it avoids mixing shared descriptor offsets between operations.

## 5.8 Recovery contract

On startup:

1. Open and validate the database header.
2. Determine the file length.
3. Scan records sequentially from byte offset 32.
4. Validate record header fields before allocating payload buffers.
5. Check bounds and checked arithmetic before reading the payload.
6. Validate both CRCs.
7. Apply valid PUT/DELETE records to the in-memory index.
8. Track the byte offset of the last fully valid record.

Distinguish two cases:

**Incomplete or invalid final tail:** if the final record is truncated or fails validation exactly at the end of the file, report the condition and, in repair mode, truncate to the last fully valid record boundary and `fsync` the file.

**Corruption before later bytes:** if a bad record is followed by additional bytes, do not silently truncate the rest. Report corruption with the failing offset and require an explicit recovery policy. Silent data loss is a failure.

You must document how the implementation distinguishes these cases and test the boundary conditions.

## 5.9 Durability and compaction contract

Base append protocol:

1. Serialize the complete record in memory.
2. Calculate CRCs.
3. Append the record with a short-write/EINTR-safe loop.
4. Call `fsync` before reporting the mutation as durable.
5. Update the in-memory index only after the append has reached the documented success point.

Compaction protocol:

1. Create a temporary file in the same directory as the database.
2. Write a valid header and one latest-live PUT record per current key.
3. Validate the temporary database by reopening/scanning it.
4. `fsync` the temporary file.
5. Close it and atomically `rename` it over the old database.
6. Open and `fsync` the containing directory so the rename's directory entry is durably recorded where the filesystem supports the expected semantics.
7. Reopen / retain the correct database descriptor and rebuild or swap the in-memory index safely.

`fsync` and `rename` are not magic words. Explain the ordering and the failure modes. State what guarantees you are making on the target Linux filesystem and what you are **not** claiming about every filesystem, storage controller, or power-loss scenario.

## 5.10 CLI behavior

Required command behavior:

- `init`: create a new database without overwriting an existing one unless an explicit force option is passed.
- `put`: create or replace a key.
- `get`: print the exact value or return a documented not-found status.
- `del`: delete a key; define behavior for a nonexistent key.
- `list`: enumerate live keys in a deterministic order or clearly document that order is unspecified.
- `verify`: scan the full log and report record count, last valid offset, invalid tail, checksum failures, and sequence range.
- `stats`: report file bytes, live key count, record count, tombstones/deletes, and index capacity/load.
- `compact`: execute the safe compaction protocol.
- `benchmark`: run deterministic workloads and emit machine-readable summary metrics.

Use documented exit codes. Do not mix diagnostic errors with database values on stdout; use stderr for diagnostics.

---

# 6. Capstone milestones and gates

Do not jump directly to the final database. Each milestone must produce an artifact and pass its own gate.

## Milestone 0 — Toolchain proof

Deliver:

- `reports/environment.txt` containing OS, GCC, GDB, Make, Binutils, clangd, Neovim, `strace`, `perf`, `codelldb`, CLion and CodeScene availability.
- A successful strict C99 hello-world build.
- A successful debug build and an optimized build.
- A minimal Makefile with `all`, `debug`, `release`, `sanitize`, `test`, and `clean` targets.
- `compile_commands.json` verified by clangd and, if using CLion, loaded as a Compilation Database project.

Gate: no hand-waving. Include commands and outputs.

## Milestone 1 — Paper design before code

Deliver `FORMAT.md` and `DESIGN.md` with:

- Every byte offset and field width.
- A worked encoding of a sample header.
- A worked encoding of one PUT record and one DELETE record.
- A CRC32 hand trace for at least one byte.
- An overflow proof for `32 + key_len + value_len`.
- A complete recovery trace for a valid record followed by a partial record.
- A crash-state diagram for compaction.

Gate: another person should be able to implement a compatible parser from your format document without reading your source code.

## Milestone 2 — Format and checked math library

Implement byte encoders/decoders, CRC32, checked addition/multiplication, range checking, record validation, and unit tests.

Gate:

- Standard CRC32 test vector passes.
- Boundary values pass.
- Invalid sizes fail before allocation or read.
- Sanitizers report no issue on the unit test suite.

## Milestone 3 — Index engine

Implement the hash table separately from file I/O.

Gate:

- Insert / replace / lookup / delete / tombstone / resize tests pass.
- Collision tests are deterministic.
- Randomized operation sequences match a simple reference model.
- No use-after-free, leak, or stale-pointer failures under ASan.

## Milestone 4 — Append-only log

Implement `init`, `put`, `get`, and `del` with robust POSIX I/O.

Gate:

- Reopen the process after each operation and confirm state is persistent.
- Test EINTR/short-I/O handling through a test seam or controlled wrapper where practical.
- Verify the bytes on disk independently with `xxd` or a small dump command.
- `strace` output is annotated and matches the I/O design.

## Milestone 5 — Recovery and adversarial corruption

Build a fixture generator that can:

- Truncate a valid database at every byte offset in the final record.
- Flip each byte in selected header and payload positions.
- Change lengths to zero, maximum, maximum-plus-one, and values that would overflow naïve arithmetic.
- Insert unknown record types and nonzero reserved fields.
- Duplicate or regress sequence numbers.
- Append random garbage.

Gate:

- The program never reads outside the file or allocates from an unchecked size.
- A torn final tail is handled according to the recovery contract.
- Mid-file corruption is reported, not silently discarded.
- Every failure has a stable diagnostic and exit status.

## Milestone 6 — Compaction and crash injection

Add test-only failpoints around:

- Temporary-file creation.
- Header write.
- Each record write.
- File `fsync`.
- Rename.
- Directory `fsync`.
- In-memory index swap / reopen.

A failpoint should terminate the process at a reproducible boundary. Restart the program and verify the database is either the old valid version or the new valid version according to the documented protocol—never a silently mixed state.

Gate:

- Run every failpoint repeatedly.
- Record the resulting database and directory state.
- Explain what `SIGKILL` tests and what it does **not** prove about actual power loss.

## Milestone 7 — ELF and dynamic-linking dossier

Split CRC32 into a separate shared library, for example `libriftcrc.so`, and link the main executable against it. Use `-fPIC`, `-shared`, `-Wl,-soname,...`, and a deliberate runtime search path for the lab.

Inspect both files:

```bash
file ./rift
readelf -h ./rift
readelf -S -W ./rift
readelf -l ./rift
readelf -d ./rift
readelf --dyn-syms -W ./rift
readelf -r ./rift
nm -D ./rift
objdump -d -M intel ./rift
```

Then:

```bash
LD_DEBUG=libs,bindings ./rift verify sample.rift
```

Gate: document at least one imported symbol, its dynamic symbol-table entry, its relocation, its PLT/GOT path where the linker emits one, and the shared library that supplies the definition. Explain any differences caused by `-fno-plt`, eager binding, linker relaxation, or toolchain layout if you experiment with those options.

## Milestone 8 — Debugger and sanitizer dossier

Run a separate debug build and sanitized build.

Required GDB exercises:

- Break in record decoding.
- Step through one record's header validation.
- Inspect the raw bytes and decoded integer fields.
- Inspect the hash-index entry before and after replacement.
- Trigger a controlled error and capture `bt full`.
- Set a watchpoint on a field that is intentionally corrupted in a test build.
- Inspect `$rip`, `$rsp`, general registers, and the relevant disassembly.

Required sanitizer exercises:

- Create one controlled out-of-bounds test and show ASan reporting it.
- Create one controlled use-after-free test and show ASan reporting it.
- Create one controlled signed-overflow or invalid-shift test and show UBSan reporting it.
- Fix the defects and rerun the suite.
- Explicitly document one class of defect that these sanitizers do not guarantee to detect.

## Milestone 9 — Syscall and performance dossier

`strace` requirements:

- Trace `init`, one `put`, one `get`, `verify`, and `compact`.
- Annotate `openat`, `read`/`pread64`, `write`/`pwrite64`, `fsync`, `ftruncate`, `rename`, `close`, and relevant locking calls.
- Explain why the number of `printf` calls is not necessarily the number of `write` syscalls.

`perf` requirements:

- Benchmark a small and a large database.
- Compare lookup with and without the in-memory index (use a benchmark-only baseline implementation).
- Compare repeated warm-cache and cold-ish runs, documenting how you produced each condition.
- Collect cycles/instructions and cache references/misses where supported.
- Explain whether the workload is CPU-bound, memory-bound, or I/O-bound; do not infer a cache bottleneck from one noisy run.

## Milestone 10 — Code quality and final release

- `make clean && make all && make test` passes.
- Sanitized test suite passes.
- Release build passes all functional tests.
- CodeScene rules validate and the project is analyzed.
- Every public function has a documented contract.
- Every allocation has a documented owner and release point.
- Every file-format field and recovery rule is in `FORMAT.md`.
- `README.md` contains build, test, run, recovery, and limitation instructions.
- No test depends on an old generated database or the developer's current working directory.

---

# 7. Mandatory pen-and-paper gauntlet

These are not optional. Do them before running the corresponding code. Include scans or typed copies in `reports/paper-traces/`.

## 7.1 Integer and expression traces

1. Decode 32-bit two's-complement values `0x00000000`, `0x00000001`, `0x7fffffff`, `0x80000000`, `0xffffffff`, and `0xfffffffe`.
2. For every mixed signed/unsigned expression in your test corpus, write the promoted operand types before evaluating it.
3. Derive the type and value of expressions involving `unsigned char`, `int`, `unsigned int`, `long`, and `size_t` on the documented LP64 target.
4. Parse at least 20 intentionally nasty expressions into syntax trees. Include `&` versus `==`, shifts versus addition, conditional operator nesting, assignment chains, and comma operators.
5. Identify which expressions have unspecified operand evaluation order and which have undefined behavior due to unsequenced conflicting side effects.

## 7.2 Floating-point trace

1. Decode binary32 `0x3fc00000` by hand.
2. Decode binary64 `0x3ff8000000000000` by hand.
3. Explain why `0.1` repeats in binary.
4. Compute the spacing between adjacent binary32 values around `2^24`.
5. Explain why a floating-point approximate-equality tolerance must be chosen from the problem's error budget rather than copied blindly.

## 7.3 CRC32 trace

For the ASCII byte `'A'` (`0x41`), show:

- Initial CRC state.
- XOR with the input byte.
- All eight reflected bit steps using polynomial `0xEDB88320`.
- Final XOR.
- The exact bit-level intermediate states.

Then manually verify the published `123456789` test vector against your implementation's output.

## 7.4 File-format and overflow trace

For a PUT with key `"cat"` and value `"blue"`:

- Draw the 32-byte file header.
- Draw the 32-byte record header.
- Mark every byte offset.
- Encode every multi-byte integer in little-endian order.
- Show the concatenated payload bytes.
- Calculate `total_size`.
- Mark which bytes feed each CRC.
- Calculate the record's start and end offsets in the file.

Then prove that your checked-size helper rejects values that would overflow a naïve `32 + key_len + value_len` calculation.

## 7.5 Recovery trace

Given a log with three valid records and a fourth partial record:

- Show the offset at which each record begins and ends.
- Show the last valid offset.
- State whether it is a recoverable final tail or corruption in the middle.
- Show the exact `ftruncate` target in repair mode.
- State when `fsync` occurs.

Repeat for a bad record followed by additional bytes. The correct result is not automatically “truncate at the first bad record.”

## 7.6 Hash-index trace

Choose a documented hash function and a small table size. Manually trace:

- Three keys that collide.
- A replacement.
- A delete that creates a tombstone.
- A lookup that must pass the tombstone.
- A resize and rehash.

Explain why turning a deleted slot directly into EMPTY can make later colliding keys unreachable in open addressing.

## 7.7 Compaction crash trace

Draw the old database, temporary database, file descriptors, and directory entries at every failpoint. For each point, state which version should be selected after restart and why. Separate process termination from a real power-loss claim.

## 7.8 ABI and machine-code trace

For one `rift_put` call:

- Draw the call tree.
- Mark arguments in System V AMD64 registers for the first six integer/pointer parameters.
- Track stack alignment at the call boundary.
- Identify caller-saved and callee-saved registers used in the disassembly.
- Annotate the function prologue and epilogue at `-O0`.
- Compare with `-O2` and explain which locals moved to registers or disappeared.

## 7.9 Syscall trace

Predict the syscall sequence for `rift put DB KEY VALUE`, then compare it to `strace`. Explain every discrepancy, including startup loader activity and buffered stdio output.

## 7.10 ELF/linker trace

For the shared CRC library:

- Identify the undefined imported symbol in the executable.
- Identify its definition in the shared object.
- Find the corresponding dynamic relocation.
- Explain the x86-64 relocation calculation using `S`, `A`, `P`, `B`, and the relevant GOT/PLT concepts.
- Explain what changes under eager binding / full RELRO.

---

# 8. Test strategy: the project must try to break itself

## 8.1 Unit tests

Test every pure function independently:

- Little-endian encode/decode round trips.
- CRC32 known vectors and empty input.
- Checked addition/multiplication at boundaries.
- Range validation at zero, exact end, one byte past end, and huge offsets.
- Record validation for every type and invalid field combination.
- Hash table collisions, replacement, deletion, resize and tombstones.

## 8.2 Integration tests

- Initialize, PUT, GET, DELETE, LIST, VERIFY, STATS, COMPACT.
- Close the process after every operation and reopen.
- Compare the visible key/value state with a reference model.
- Run the same logical workload before and after compaction.

## 8.3 Corruption tests

- Truncated header.
- Wrong magic/version/header size.
- Nonzero reserved bytes.
- Invalid lengths.
- Arithmetic-overflow lengths.
- Invalid record type.
- Wrong payload CRC.
- Wrong record CRC.
- Truncated final record.
- Corruption in the middle followed by more records.
- Duplicate/regressing sequence numbers.
- Randomly generated byte streams.

The parser must return a controlled error, not crash, read out of bounds, or allocate an attacker-controlled absurd amount of memory.

## 8.4 Crash tests

Use deterministic failpoints and restart after each forced termination. Verify the database invariants after every restart. A process kill is not the same as removing power from a physical machine; document that limitation.

## 8.5 Reproducibility

Every test must:

- Create its own temporary directory.
- Clean up after itself.
- Avoid depending on current time unless the time is injected.
- Use deterministic seeds for random tests.
- Print the failing seed and test case.
- Return nonzero on failure.

---

# 9. Final submission package

Submit the following in the repository:

```text
README.md
DESIGN.md
FORMAT.md
Makefile
compile_commands.json
include/...
src/...
tests/...
fixtures/...
reports/
  environment.txt
  paper-traces/
  sanitizers/
  gdb/
  strace/
  perf/
  elf/
  test-summary.txt
```

The final `README.md` must explain:

1. What RIFT guarantees.
2. What it does not guarantee.
3. The exact file format and version.
4. Build profiles and compiler flags.
5. How to run every command.
6. How recovery and compaction work.
7. How to run all tests.
8. How to reproduce the GDB, sanitizer, `strace`, `perf`, and ELF investigations.
9. Known limitations and future work.

## 9.1 Scoring rubric

| Area | Points | Failure condition |
|---|---:|---|
| C99 correctness and type discipline | 10 | Relies on signed overflow, invalid shifts, or undocumented conversions |
| Binary format and serialization | 10 | Writes native structs directly or assumes host endianness |
| Checked arithmetic and parser safety | 15 | Offset/length overflow or unchecked allocation from file data |
| CRC32 and record validation | 10 | Incorrect CRC parameters or incomplete validation |
| Hash index and ownership | 10 | Broken tombstones, leaks, stale pointers, or incorrect replacements |
| Append/recovery correctness | 15 | Silently discards mid-file corruption or accepts invalid records |
| Compaction/durability reasoning | 10 | Unsafe rename/fsync order or unjustified power-loss claims |
| Tests and adversarial cases | 10 | Only happy-path tests; no crash/corruption suite |
| Toolchain forensic dossier | 5 | Commands included without interpreting their evidence |
| Design/code quality/reproducibility | 5 | Monolithic functions, unrepeatable tests, missing docs |
| **Total** | **100** | |

**Automatic cap:** if the program has an exploitable out-of-bounds read/write, uses undefined behavior in the core parser, silently loses valid records, or cannot recover a valid database after a documented crash point, the project cannot receive a passing grade regardless of feature count.

---

# 10. How this capstone maps back to the curriculum

| Curriculum area | RIFT exercise that reinforces it |
|---|---|
| Module 01: types and integer representation | Fixed-width types, signed/unsigned conversions, checked arithmetic, little-endian encoding, CRC32 masks/shifts, floating-point paper exercises |
| Module 02: control flow and execution stack | Parser state machine, recovery control flow, error paths, call stack and GDB trace |
| Module 03: functions / program structure | Modular API, headers, translation units, function contracts, call tree, ABI register mapping |
| Module 04: pointers and arrays | Byte buffers, pointer bounds, payload scanning, array indexing, `size_t` and `ptrdiff_t` discipline |
| Module 05: advanced pointers | Index storage, pointer-to-record relationships, function-pointer-based test/failpoint dispatch as an optional extension |
| Module 06: structures and dynamic memory | In-memory record/index structures, alignment awareness, allocation ownership, resize and lifetime discipline |
| Module 07: standard I/O and UNIX interface | POSIX file descriptors, robust read/write loops, `fsync`, `ftruncate`, `rename`, `fcntl`, `strace` |
| Cross-cutting toolchains | GCC profiles, Make, compile database, clangd, GDB/codelldb, ASan/UBSan, binutils, `strace`, `perf`, CodeScene |

RIFT gives practical reinforcement across modules; it does **not** replace the module lessons. Learn pointers, structures, allocation, and POSIX I/O before attempting their capstone portions.

---

# 11. Future extensions — only after the base project is correct

These are deliberately postponed so that the base durability and parser guarantees are not diluted.

1. **Read/write concurrency:** implement inter-process advisory locking and define reader/writer consistency.
2. **Batch transactions:** add BEGIN / COMMIT records and define all-or-nothing recovery semantics.
3. **Crash-safe snapshots:** maintain a compacted snapshot plus a new append log, with a generation number and recovery protocol.
4. **Memory-mapped read path:** compare `mmap` with `pread`; inspect page faults and cache behavior.
5. **Custom allocator:** use a segregated or free-list allocator for index nodes; compare it to libc allocation under `perf`.
6. **ELF parser extension:** build a separate read-only ELF64 inspector for the RIFT executable and shared library, with bounds-checked parsing of headers, sections, symbols, and relocations. Do not execute or load untrusted ELF files.
7. **Fuzzing:** add a coverage-guided fuzzer if you install a suitable compiler/toolchain; keep deterministic regression cases for every discovered crash.
8. **Portability:** add a big-endian or non-Linux test environment and prove that the on-disk format is host-endian independent.

---

# 12. Reference shelf

Use the exact C edition and target ABI relevant to the question. K&R is the learning text; the C standard and ABI define the rules.

- K&R, *The C Programming Language*, 2nd Edition: Chapter 1 §§1.1–1.4 and Chapter 2 §§2.1–2.12 for Module 01.
- WG14 C99 draft N1256: <https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1256.pdf>
- WG14 C11 draft N1570 (useful later consolidated draft; not a replacement for checking C99-specific wording): <https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf>
- System V ABI, AMD64 supplement: <https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf>
- ELF generic ABI: <https://refspecs.linuxfoundation.org/elf/elfspec.pdf>
- Linux ELF manual: <https://man7.org/linux/man-pages/man5/elf.5.html>
- GCC 15.2 instrumentation options: <https://gcc.gnu.org/onlinedocs/gcc-15.2.0/gcc/Instrumentation-Options.html>
- `open(2)`, `read(2)`, `write(2)`, `pread(2)`, `fsync(2)`, `rename(2)`, `fcntl(2)`, and `strace(1)` man pages on your Linux system.
- Linux `perf` documentation: <https://www.kernel.org/doc/html/latest/tools/perf/index.html>

---

# 13. Personal progress log template

Append one entry whenever you complete a milestone:

```text
Date:
Milestone / Module:
What I implemented or proved:
Commands executed:
Tests passed / failed:
Bug I found:
Root cause:
How I verified the fix:
Paper trace completed:
Tool evidence saved at:
What I still cannot explain without notes:
```

Do not mark a milestone complete because the code compiled. Mark it complete when you can explain the design, demonstrate the behavior, reproduce the evidence, and identify the limits of your claims.
