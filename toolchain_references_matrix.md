<https://chatgpt.com/s/t_6affaa9a5f9481919b27624cb8c039fe>

# Your C Systems Programming: Complete Toolchain & Technology Reference

Your learning environment is not going to be limited to writing C programs and compiling them with GCC.

We're building a **Linux systems-programming laboratory** where you'll learn to write C, understand the compiler, inspect machine code, debug memory, investigate the kernel interface, and eventually understand how the processor executes your code.

I've based this reference on your uploaded `HANDMANUAL.md`, your actual toolchain diagnostic, and the topics we've discussed.

**Environment update:** revised after the follow-up hardware and toolchain diagnostics supplied on 2026-11-20. Clang 21.1.8 and Valgrind 3.26.0 are now confirmed installed; the earlier missing-tool status is superseded.

I'll divide everything into five categories:

1. System specifications and programming standards.
2. Development and compilation tools.
3. Debugging, memory analysis and testing tools.
4. Binary analysis and performance tools.
5. Programming interfaces, ABIs, formats and protocols.

For module mapping, I'll use our working seven-module curriculum:

| Module | Subject |
|---|---|
| 01 | Foundations, Types, Operators & Expressions |
| 02 | Control Flow & Execution Stack |
| 03 | Functions, Program Structure & Recursion |
| 04 | Pointers & Arrays |
| 05 | Advanced Pointers & Complex Declarations |
| 06 | Structures, Unions & Dynamic Memory |
| 07 | Standard I/O & UNIX System Interface |

Your handmanual organizes its theoretical curriculum into seven modules and provides separate practical laboratories for compilation, Make, debugging, sanitizers, ELF analysis, pointers and capstone projects.

---

# 1. System specifications and programming standards

These define the environment in which your C programs are compiled and executed.

Understanding them is important because C is portable, but your programs ultimately execute on a particular machine with a particular ABI, operating system and compiler.

## 1.1 Your system specification

| Component | Your verified configuration | What it means | Importance |
|---|---|---|---|
| OS kernel | Linux `7.0.0-38-generic` (`#38-Ubuntu`, `PREEMPT_DYNAMIC`) | The kernel currently running your programs. | Process scheduling, virtual memory, filesystems and system calls. |
| Distribution family | Ubuntu (confirmed by kernel/tool package strings) | Your userspace distribution and package environment. | Package versions, libc and development tools. Exact release name was not included in the output. |
| Machine | Lenovo IdeaPad Slim 3 (hostname: `uni-kernel-IdeaPad-Slim-3`) | Host identified by `uname`. | Reproducibility notes; not a hardware model identifier by itself. |
| CPU | 12th Gen Intel Core i5-12450H, Alder Lake | Hybrid x86-64 mobile CPU. | ISA, P/E-core scheduling, profiling and cache studies. |
| CPU topology | 8 physical cores, 12 logical CPUs, one socket, one NUMA node | Four P-cores with SMT plus four E-cores, according to Intel's SKU specification. | Benchmarking must account for different core types. |
| CPU frequency report | 400 MHz minimum and 4.40 GHz maximum shown by `lscpu` | Frequency limits/capabilities reported by the system, not a promise of fixed operating frequency. | Performance results vary with boost, power and temperature. |
| CPU address sizes | 48-bit virtual, 39-bit physical (reported) | Architectural address widths exposed by the CPU. | Virtual-memory and page-table studies. These are not the amount of installed RAM. |
| CPU byte order | Little-endian | Least-significant byte is stored at the lowest address on this machine. | Binary formats, memory inspection and serialization. |
| Cache summary | L1d 320 KiB / 8 instances; L1i 384 KiB / 8; L2 7 MiB / 5; L3 12 MiB / 1 | Aggregate cache summary reported by `lscpu`. | Cache locality, working sets and `perf` experiments. Do not interpret aggregate totals as per-core sizes. |
| Logical CPUs | 12 online, IDs `0–11` | Twelve schedulable logical CPUs are online. | CPU affinity, concurrency and performance experiments. |
| Compiler target | `x86_64-linux-gnu` | GCC's target triple. | Confirms the default compilation target. |
| C data model width | `getconf LONG_BIT` = 64 | The userspace environment is 64-bit. | Pointer, `long`, `size_t` and ABI investigations. Still inspect actual `sizeof` values in C. |
| Page size | 4096 bytes (4 KiB) | Base page size reported by `getconf PAGE_SIZE`. | `mmap`, page faults, memory layout and allocator design. Huge pages are a separate topic. |
| C library | glibc 2.43 (`2.43-2ubuntu2.7`) | Your C runtime and standard/POSIX library implementation. | Startup, `printf`, allocation, wrappers and dynamic linking. |
| Compiler | GCC 15.2.0 (`Ubuntu 15.2.0-16ubuntu1`) | Primary C compiler. | Compilation, optimization, warnings and sanitizers. |
| Alternative compiler | Clang 21.1.8 (`6ubuntu1`) | An additional compiler frontend/toolchain. | Cross-checking diagnostics and generated code against GCC. |
| Debugger | GNU GDB 17.1 (`Ubuntu 17.1-2ubuntu1`) | Inspects program execution. | Breakpoints, stack frames, registers and memory. |
| Build system | GNU Make 4.4.1 | Automates compilation of multiple files. | Dependencies, incremental builds and project organization. |
| Binary utilities | GNU Binutils 2.46 | Provides `nm`, `objdump`, `readelf`, `ar`, `as` and `ld`. | ELF, symbols, relocations and assembly. |
| System-call tracer | strace 6.19 | Observes system calls and signals. | Understanding the Linux kernel boundary. |
| Performance tools | `perf` installed; version not captured | Exposes software and hardware performance events. | CPU cycles, instructions, hybrid PMUs and profiling. |
| Memory checker | Valgrind 3.26.0 | Memcheck tracks addressability, definedness and leaks. | Uninitialized reads, invalid accesses and heap diagnostics. |
| Editor | Neovim + LazyVim | Your primary editing environment. | Editing, navigation and terminal workflow. |
| Language server | clangd installed; version not captured | Provides C language intelligence. | Diagnostics, code navigation and semantic information. |
| Debug adapter | codelldb installed; version not captured | LLDB-based Debug Adapter Protocol server. | Visual debugging in Neovim when DAP is configured. |
| IDE | JetBrains CLion launcher available | Additional C/C++ development environment. | Project-wide navigation and graphical debugging. |
| Quality analysis | CodeScene CLI (`cs`) available | Analyzes code health and complexity. | Maintainability and code-quality enforcement. |
| Compilation database | `compile_commands.json` exists | Records per-translation-unit compiler commands. | Keeps clangd and IDE analysis aligned with the build. |
| Virtualization capability | Intel VT-x (`vmx`) flag reported | CPU advertises hardware virtualization support. | Optional virtualization experiments; not required for C modules. |

**Diagnostic status: PASS.** The latest `setup_check.sh` run reports all core mandatory tools installed and operational. It also now finds both optional tools that were absent in the earlier run: Clang 21.1.8 and Valgrind 3.26.0. The earlier “missing tools” status is superseded.

### Verified command availability

The latest `command -v` checks confirmed these paths:

| Command | Resolved path / status |
|---|---|
| `gcc` | `/usr/bin/gcc` |
| `clang` | Found by `setup_check.sh`; exact path not captured by the loop |
| `gdb` | `/usr/bin/gdb` |
| `make` | `/usr/bin/make` |
| `readelf` | `/usr/bin/readelf` |
| `objdump` | `/usr/bin/objdump` |
| `nm` | `/usr/bin/nm` |
| `clangd` | `/home/uni-kernel/.local/share/nvim/mason/bin/clangd` |
| `nvim` | `/usr/bin/nvim` |
| `strace` | `/usr/bin/strace` |
| `perf` | `/usr/bin/perf` |
| `codelldb` | `/home/uni-kernel/.local/share/nvim/mason/bin/codelldb` |
| `clion` | `/home/uni-kernel/.local/bin/clion` |
| `valgrind` | `/usr/bin/valgrind` |
| `cs` | `/home/uni-kernel/.local/bin/cs` |

The compilation database check also confirmed `compile_commands.json` exists in the repository root.

### Tool versions still worth recording exactly

The diagnostic did not print the versions of `clangd`, `codelldb` or `perf`, nor the exact path for `clang`. These are installed; only their exact version/path metadata remains uncollected. Use:

```bash
clang --version
clangd --version
codelldb --version 2>&1 | head -n 5
perf --version
command -v clang
```

## 1.2 Programming language and platform standards

These standards define different layers of your programming environment.

| Standard/specification | Scope | Why we'll use it | Relevant modules |
|---|---|---|---|
| ISO C99 | C programming language | Defines your language syntax, types, expressions, conversions and standard library. | 01–07 |
| IEEE 754 | Floating-point arithmetic | Explains floating-point representation, precision, rounding, NaN and infinity. | 01 |
| System V AMD64 ABI | x86-64 application binary interface | Defines function calling conventions, register usage, stack alignment and related binary conventions. | 02, 03, 05 |
| ELF | Executable and Linkable Format | Defines object files, executables, shared libraries, symbols and relocations. | 03, 05, 07 |
| POSIX | Operating-system programming interface | Defines portable interfaces for processes, files, pipes, signals and other facilities. | 07 |
| Linux syscall ABI | Linux kernel interface on your architecture | Explains how userspace requests kernel services using the x86-64 syscall convention. | 07 |
| GNU C extensions | GCC-specific language/compiler features | Helps distinguish standard C from compiler-specific features. | 01–07 |

### Important: ISO C99 versus C17/C23

Your handmanual explicitly establishes:

```bash
-std=c99 -Wall -Wextra -Werror -pedantic
```

as the repository's baseline.

So going forward:

**C99 is our default programming standard for the C-lab repository.**

We can study C17 and C23 when comparing language standards, but we shouldn't randomly change the standard between exercises.

There is an important example:

- C99 permits multiple signed integer representations.
- Your x86-64 Linux GCC implementation uses two's complement.
- C23 requires two's-complement signed integer representation.

Therefore, when studying two's complement, we must distinguish your machine's behavior from what C99 universally guarantees.

### 1.3 What does ABI mean?

ABI stands for Application Binary Interface.

A C function might look like:

```c
int add(int a, int b)
{
    return a + b;
}
```

But how does another compiled function call it?

They need to agree on things such as:

- Where arguments are passed.
- Where return values appear.
- Which registers a function must preserve.
- How the stack is organized.
- How data types are represented across binary interfaces.

On your System V AMD64 environment, the first six integer/pointer arguments to an ordinary function are passed in:

```text
RDI
RSI
RDX
RCX
R8
R9
```

The integer return value is normally placed in `RAX`.

We'll study this in detail when we reach functions, assembly and ELF.

**Important correction to the syscall register table in your handmanual:** these are function-call registers, not exactly the same as raw Linux syscall argument registers. For Linux x86-64 syscalls, the fourth argument is passed in `R10`, not `RCX`. The syscall number is in `RAX`, and `RCX` and `R11` are clobbered by the `syscall` instruction. [RefSpecs](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf)

## 1.4 Your CPU: Intel hybrid architecture

Your CPU is an **Intel Core i5-12450H (12th Gen, Alder Lake)**. Intel's specification lists 8 total cores: 4 Performance-cores (P-cores) and 4 Efficient-cores (E-cores), with 12 total threads. The P-cores support two threads each; the E-cores contribute one thread each. Intel lists maximum turbo frequencies of up to 4.40 GHz for P-cores and 3.30 GHz for E-cores. These are maximum turbo specifications, not guaranteed sustained clocks. [Intel product specification](https://www.intel.com/content/www/us/en/products/sku/132222/intel-core-i512450h-processor-12m-cache-up-to-4-40-ghz/specifications.html)

This matters greatly for `perf` work. Your `perf list` output includes both:

```text
cpu_core/...
cpu_atom/...
```

Linux perf exposes separate PMUs/event namespaces for the two core types on supported Intel hybrid processors. In perf's terminology, `cpu_core` corresponds to the larger P-core type and `cpu_atom` to the E-core/Atom type. Some events exist on only one PMU; others exist on both. [Linux perf hybrid support](https://man7.org/linux/man-pages/man1/perf-stat.1.html)

Before doing controlled measurements, map logical CPU IDs to the two PMUs:

```bash
cat /sys/bus/event_source/devices/cpu_core/cpus
cat /sys/bus/event_source/devices/cpu_atom/cpus
lscpu -e=CPU,CORE,SOCKET,NODE,ONLINE
```

Then check which events your installation exposes:

```bash
perf list | grep -E 'cpu_core/(cycles|instructions)|cpu_atom/(cycles|instructions)'
```

A hybrid-aware measurement can explicitly select a PMU, for example:

```bash
perf stat -e cpu_core/cycles/,cpu_core/instructions/ -- ./benchmark
perf stat -e cpu_atom/cycles/,cpu_atom/instructions/ -- ./benchmark
```

Use the events actually listed by your system. For reproducible comparisons, pin the benchmark to a logical CPU belonging to the intended core type (after reading the CPU lists), warm up the workload, repeat measurements, and record whether the run used a P-core or E-core. A task that migrates between core types can make comparisons misleading. Do not assume `-march=native` is an appropriate default for portable builds; use it only for explicitly machine-specific experiments.

## 1.5 What is confirmed and what is not

Confirmed by the supplied output:

- Kernel release and architecture: `7.0.0-38-generic`, x86-64.
- 12 logical CPUs online, 8 cores, one socket and one NUMA node.
- Little-endian byte order.
- 48-bit virtual and 39-bit physical address sizes as reported by `lscpu`.
- 4 KiB base page size.
- glibc 2.43.
- Aggregate cache summary shown in the system table.
- Presence of `cpu_core` and `cpu_atom` performance-event groups.

Not established by this output:

- Installed RAM capacity and memory type.
- Exact logical-CPU-to-P/E-core mapping (query the sysfs CPU lists above).
- Sustained CPU frequency under load.
- Whether every listed performance event is permitted to run for an unprivileged user.
- Exact versions of `perf`, `clangd` and `codelldb`.

---

# 2. Development and compilation tools

These are the tools you'll use to create and build C programs.

## 2.1 Editor and IDE tools

| Tool | Use case | What you'll use it for | Modules | Benefits |
|---|---|---|---|---|
| Neovim | Primary code editing | Write C programs, headers, Makefiles and tests. | 01–07 | Lightweight, keyboard-driven workflow. |
| LazyVim | Neovim configuration | Plugin management, language support and editing workflow. | 01–07 | Consistent development environment. |
| clangd | Language Server Protocol | Diagnostics, declarations, references, types and code navigation. | 01–07 | Understands code semantically, not merely textually. |
| CLion | Full C/C++ IDE | Project-wide inspection, debugging, code navigation and graphical tools. | 02–07 | Excellent for larger multifile projects. |
| IdeaVim | Vim-style JetBrains navigation | Use familiar navigation patterns inside CLion. | 02–07 | Consistency between your editors. |
| PyCharm Pro | Python development | Useful later for Python testing, data visualization or ML-related C extensions. | Optional | Supports mixed-language workflows. |

### My recommended editor workflow

Use:

```text
Neovim + LazyVim:
    Primary coding environment.

clangd:
    Code intelligence.

Terminal:
    Build, test and inspect.

GDB:
    Actual debugging.

CLion:
    Larger-project inspection and graphical debugging.
```

Your handmanual already provides an IdeaVim configuration with navigation, refactoring, diagnostics and debugger mappings.

### 2.2 What is clangd?

You mentioned:

```text
lazyvim.plugins.extras.lang.clangd
```

clangd is a language server.

It analyzes your C source code and provides information such as:

- Where a function is declared.
- Where it is implemented.
- Which files use a particular variable.
- Whether a type is correct.
- Whether an expression generates diagnostics.
- What a macro expands into.

For example, in Neovim:

```text
gd -> Go to declaration
gr -> Find references
K  -> Documentation/hover information
```

Your `compile_commands.json` is particularly important.

It tells clangd how individual source files are compiled, including:

- Include directories.
- Compiler definitions.
- Language standard.
- Compiler flags.

Your manual records a compilation database containing commands for 34 translation units.

Useful checks:

```bash
test -f compile_commands.json
```

Inside Neovim:

```vim
:LspInfo
```

### 2.3 GCC — your primary compiler

GCC is one of the most important tools in this curriculum.

It does considerably more than translate C into machine code.

Its compilation pipeline can be examined in stages:

```text
                test.c
                   |
                   v
              PREPROCESSOR
                  cpp
                   |
                   v
               test.i
                   |
                   v
           COMPILER FRONTEND
                  cc1
                   |
                   v
               test.s
                   |
                   v
                ASSEMBLER
                   as
                   |
                   v
               test.o
                   |
                   v
                 LINKER
                   ld
                   |
                   v
                 app
```

| GCC operation | Command | Output | Purpose |
|---|---|---|---|
| Preprocess | `gcc -E test.c -o test.i` | `.i` | Examine macro expansion and included headers. |
| Compile to assembly | `gcc -S test.c -o test.s` | `.s` | Inspect generated assembly. |
| Assemble without linking | `gcc -c test.c -o test.o` | `.o` | Generate a relocatable object file. |
| Compile and link | `gcc test.c -o app` | Executable | Produce a runnable program. |
| Show commands | `gcc -v test.c -o app` | Terminal output | Investigate what GCC invokes internally. |

**Modules:** Particularly 01, 03 and 05, but used throughout the curriculum.

Useful references: your manual's compilation pipeline lab explicitly studies `cpp → cc1 → as → ld`, constant folding, dead-code elimination and optimization differences. HANDMANUAL

#### Clang 21.1.8 as a secondary compiler

Your latest diagnostic now confirms that the Clang compiler is installed (`Ubuntu clang version 21.1.8 (6ubuntu1)`). Keep GCC as the repository's primary compiler because the handmanual's build rules target GCC, but periodically compile selected ISO C99 exercises with Clang as an independent cross-check:

```bash
clang -std=c99 -Wall -Wextra -Werror -pedantic \
    -g3 -O0 program.c -o program_clang

clang --version
```

GCC and Clang may issue different diagnostics or generate different assembly while both accepting a conforming program. A difference is a reason to investigate the language rule, implementation behavior or compiler option; it is not automatically evidence that one compiler is wrong. Keep compiler-specific extensions out of the portable C99 baseline unless an exercise explicitly studies them.

### 2.4 Compiler flags

You'll use different compiler configurations depending on what you're investigating.

| Flag | Purpose | When to use |
|---|---|---|
| `-std=c99` | Select ISO C99 | Every repository build. |
| `-Wall` | Enable a useful set of warnings | Every build. |
| `-Wextra` | Enable additional warnings | Every build. |
| `-Werror` | Treat warnings as errors | Strict production-style builds. |
| `-pedantic` | Report non-ISO language extensions | Strict ISO C work. |
| `-Wstrict-prototypes` | Warn about non-prototype function declarations | C interface quality. |
| `-Wmissing-prototypes` | Warn about global functions lacking previous prototypes | Multifile programming. |
| `-Wconversion` | Warn about potentially problematic conversions | Type conversion investigations. |
| `-Wsign-conversion` | Warn about signedness conversions | Integer safety. |
| `-O0` | Disable normal optimization | Debugging and observing straightforward generated code. |
| `-Og` | Optimize while supporting debugging | Interactive debugging experiments. |
| `-O1`, `-O2` | Enable optimization | Assembly and performance comparisons. |
| `-g3` | Include detailed debug information | GDB and debugging. |
| `-fno-omit-frame-pointer` | Retain frame pointers where applicable | Easier stack inspection and stack traces. |
| `-S` | Stop after compilation to assembly | Assembly investigation. |
| `-c` | Stop before linking | Object-file investigation. |

A useful baseline:

```bash
gcc -std=c99 \
    -Wall -Wextra -Werror -pedantic \
    -Wstrict-prototypes -Wmissing-prototypes \
    -g3 -O0 -fno-omit-frame-pointer \
    program.c -o program
```

One distinction: sanitizer builds and strict warning builds should be treated as separate configurations when necessary. GCC specifically cautions that sanitizers can produce additional warnings, particularly around uninitialized-value analysis. [GCC](https://gcc.gnu.org/onlinedocs/gcc-15.2.0/gcc/Instrumentation-Options.html?utm_source=chatgpt.com)

### 2.5 GNU Make

When you move beyond one C file, manually compiling every source file becomes inefficient.

Imagine:

```text
project/
├── include/
│   ├── vector.h
│   └── matrix.h
├── src/
│   ├── vector.c
│   ├── matrix.c
│   └── main.c
└── Makefile
```

Make automates the compilation process.

| Feature | What it does | Benefit |
|---|---|---|
| Targets | Describes output files | Reproducible builds. |
| Prerequisites | Defines dependencies | Correct rebuild decisions. |
| Recipes | Defines commands | Automates compilation. |
| Pattern rules | Compiles groups of files | Reduces repeated commands. |
| Incremental builds | Rebuilds changed components | Saves time. |
| Dependency generation | Tracks included headers | Avoids stale object files. |

Your manual specifically includes automatic dependency generation with `-MMD -MP`.

Example:

```makefile
CC = gcc

CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic
CFLAGS += -MMD -MP

SRC = src/main.c src/vector.c src/matrix.c
OBJ = $(SRC:.c=.o)
DEP = $(OBJ:.o=.d)

TARGET = app

all: $(TARGET)

$(TARGET): $(OBJ)
 $(CC) $(OBJ) -o $@

clean:
 rm -f $(OBJ) $(DEP) $(TARGET)

-include $(DEP)

.PHONY: all clean
```

GNU Make supports automatically generated header dependencies, so changes in included headers can trigger the correct recompilation. [GNU](https://www.gnu.org/software/make/manual/html_node/Automatic-Prerequisites.html?utm_source=chatgpt.com)

---

# 3. Debugging, memory safety and testing tools

These tools help answer a much more important question than whether a program runs:

**Is the program behaving correctly, and can we determine exactly why when it doesn't?**

## 3.1 GNU GDB — debugger

GDB is your primary debugger.

It lets you stop a running program, inspect its state, execute one instruction or line at a time, and investigate errors.

| Feature | Command | Use case | Modules |
|---|---|---|---|
| Breakpoint | `break main` | Stop at a function. | 02–07 |
| Run | `run` | Start execution. | 02–07 |
| Step over | `next` | Execute the current line without entering functions. | 02–07 |
| Step into | `step` | Enter a function call. | 03–07 |
| Continue | `continue` | Resume execution. | 02–07 |
| Backtrace | `bt` | Inspect the function-call stack. | 02–07 |
| Full backtrace | `bt full` | Include local variables. | 03–07 |
| Print | `print variable` | Evaluate expressions. | 01–07 |
| Registers | `info registers` | Inspect CPU registers. | 02–07 |
| Disassembly | `disassemble main` | Inspect machine instructions. | 03–07 |
| Memory examination | `x/16xb ptr` | Inspect raw memory bytes. | 04–07 |
| Watchpoint | `watch variable` | Stop when a variable changes. | 04–07 |
| Finish | `finish` | Execute until the current function returns. | 03–07 |

Example:

```bash
gcc -std=c99 -g3 -O0 \
    -fno-omit-frame-pointer \
    program.c -o program

gdb ./program
```

Inside GDB:

```gdb
break main
run
next
print variable
info registers
bt full
disassemble /m main
```

### What you should eventually be capable of

Imagine a segmentation fault:

```text
Program received signal SIGSEGV
```

You should be able to investigate:

1. Which instruction caused the fault?
2. What address was accessed?
3. What pointer was being used?
4. Which function called the faulty function?
5. What did the stack look like?
6. Which register contained the relevant address?
7. Where was that pointer originally assigned?

Your handmanual already defines a crash-triage procedure involving stack traces, register examination, memory examination and watchpoints.

## 3.2 codelldb — visual debugging in Neovim

You have:

```text
/home/uni-kernel/.local/share/nvim/mason/bin/codelldb
```

This is an important distinction:

- GDB is a debugger.
- LLDB is another debugger.
- codelldb is an LLDB-based Debug Adapter Protocol server.
- Neovim's DAP interface communicates with the debugger through that adapter.

| Feature | Purpose |
|---|---|
| Breakpoints | Pause at selected lines. |
| Step over | Execute one line. |
| Step into | Enter a function. |
| Variables | Inspect local variables. |
| Watch expressions | Track selected expressions. |
| Call stack | Inspect active functions. |
| Memory inspection | Inspect memory during execution. |

**Modules:** 03–07, particularly pointer and memory debugging.

Your existing LazyVim clangd extra does not automatically establish DAP configuration. We will verify the actual DAP plugin, adapter configuration and keymaps separately.

## 3.3 AddressSanitizer (ASan)

ASan is a memory-error detector provided through compiler instrumentation.

It is designed to catch errors such as:

- Heap-buffer overflow.
- Stack-buffer overflow.
- Use-after-free.
- Some use-after-scope errors.
- Certain invalid memory accesses.

Example:

```c
int a[5];

a[10] = 100;
```

The program writes beyond the array boundary.

Compile:

```bash
gcc -std=c99 -g3 -O1 \
    -fno-omit-frame-pointer \
    -fsanitize=address \
    program.c -o program_asan
```

Run:

```bash
./program_asan
```

ASan instruments memory accesses to detect out-of-bounds and use-after-free errors. [GCC](https://gcc.gnu.org/onlinedocs/gcc-15.2.0/gcc/Instrumentation-Options.html?utm_source=chatgpt.com)

**Modules:** 04, 05, 06 and 07.

## 3.4 UndefinedBehaviorSanitizer (UBSan)

UBSan checks selected operations that violate C's language rules.

Examples:

| Problem | Example |
|---|---|
| Signed integer overflow | `INT_MAX + 1` |
| Invalid shift | `x << 32` for a 32-bit promoted type |
| Division by zero | `x / 0` |
| Invalid alignment | Accessing an object using an incorrectly aligned pointer |
| Certain invalid conversions | Floating-point to integer when outside the representable range |

Compile:

```bash
gcc -std=c99 -g3 -O1 \
    -fsanitize=undefined \
    -fno-sanitize-recover=all \
    program.c -o program_ubsan
```

Or combine ASan and UBSan:

```bash
gcc -std=c99 -g3 -O1 \
    -fno-omit-frame-pointer \
    -fsanitize=address,undefined \
    -fno-sanitize-recover=all \
    program.c -o program_sanitized
```

**Modules:** 01, 04, 05, 06 and 07.

An important limitation: UBSan doesn't turn every undefined behavior into a guaranteed runtime diagnostic. It checks the categories that GCC instruments. Also, unsigned wrapping is defined C behavior, so ordinary UBSan does not report it as signed overflow. [GCC](https://gcc.gnu.org/onlinedocs/gcc-15.1.0/gcc/Instrumentation-Options.html?utm_source=chatgpt.com)

## 3.5 Valgrind — Memcheck

**Installed and verified:** Valgrind 3.26.0 at `/usr/bin/valgrind` (latest `setup_check.sh` run).

You can use it now; the most productive modules for Memcheck are 04, 05, 06 and 07. It is complementary to ASan and UBSan, not a replacement for them.

Valgrind Memcheck tracks memory accessibility and initializedness.

It can detect:

- Invalid memory reads and writes.
- Use-after-free.
- Double-free.
- Memory leaks.
- Uninitialized values being used.
- Incorrect freeing.
- Overlapping `memcpy` operations.

Example:

```bash
valgrind \
    --tool=memcheck \
    --leak-check=full \
    --show-leak-kinds=all \
    --track-origins=yes \
    ./program
```

One particularly useful difference:

**Memcheck can identify the use of uninitialized values, which ordinary AddressSanitizer does not generally detect.**

For example:

```c
int x;

if (x == 10) {
    puts("Ten");
}
```

Memcheck can report that the conditional depends on an uninitialized value. [valgrind.org](https://valgrind.org/docs/manual/mc-manual.html?utm_source=chatgpt.com)

| Tool | Primary responsibility |
|---|---|
| ASan | Invalid memory accesses and use-after-free |
| UBSan | Selected undefined operations |
| Valgrind Memcheck | Invalid memory accesses, uninitialized values and leaks |

**Modules:** 04, 05, 06 and 07.

## 3.6 Testing infrastructure

Your repository already contains a four-tier testing structure:

```text
tests/
├── run_e2e_tests.sh
├── test_tier1_*.sh
├── test_tier2_*.sh
├── test_tier3_*.sh
└── test_tier4_*.sh
```

You will use:

```bash
cd tests
bash run_e2e_tests.sh
```

For individual laboratories:

```bash
make clean
make all
./test.sh
```

Why this matters:

A program passing a simple demonstration test doesn't establish correctness.

A rigorous test strategy includes:

- Normal inputs.
- Boundary inputs.
- Invalid inputs.
- Failure conditions.
- Regression tests.
- Memory-error tests.
- Integration tests.

The four-tier test harness and its execution commands are documented in your handmanual.

---

# 4. Binary analysis and performance tools

This is where we move from examining C source code to investigating what the compiler and operating system actually produce and execute.

## 4.1 GNU Binutils

Your version:

```text
GNU Binutils 2.46
```

Binutils is a collection of tools for inspecting and manipulating object files and executables.

| Tool | What it investigates | Example | Modules |
|---|---|---|---|
| `nm` | Symbols | `nm app` | 03, 05 |
| `readelf` | ELF structures | `readelf -h app` | 03, 05 |
| `objdump` | Disassembly and object-file contents | `objdump -d -M intel app` | 02, 03, 05 |
| `ar` | Static library archives | `ar t libmath.a` | 03, 05 |
| `strip` | Removes symbol/debug information | `strip app` | 05 |
| `as` | Assembler | Used through GCC or directly | 03, 05 |
| `ld` | Linker | Used through GCC or directly | 03, 05 |

### `nm` — symbol inspection

Example:

```bash
nm app
```

You may see:

```text
0000000000001149 T main
0000000000004010 D global_counter
0000000000004018 B uninitialized_counter
                 U printf
```

This helps answer:

- Which functions are defined?
- Which global variables exist?
- Which symbols are undefined?
- Is a symbol local or global?

### `readelf` — ELF examination

Commands you'll use:

```bash
readelf -h app       # ELF header
readelf -S app       # Sections
readelf -l app       # Program headers
readelf -Ws app      # Symbol table
readelf -r app       # Relocations
readelf -d app       # Dynamic section
```

This is how you'll investigate:

- `.text`
- `.data`
- `.bss`
- `.rodata`
- `.symtab`
- `.dynsym`
- `.rela.text`
- `.got`
- `.plt`
- Loadable segments.
- Dynamic dependencies.

### `objdump` — disassembly

Example:

```bash
objdump -d -M intel app
```

It translates machine-code bytes into human-readable assembly.

You'll use it to connect:

```text
C expression
     |
     v
Compiler optimization
     |
     v
Assembly
     |
     v
Machine instructions
```

Your manual specifically includes symbol inspection, ELF sections and Intel-syntax disassembly in its binary-analysis laboratory.

## 4.2 strace — system-call tracing

This is one of the most interesting tools in your environment.

Your installed version is 6.19.

Suppose you write:

```c
#include <stdio.h>

int main(void)
{
    printf("Hello\n");
    return 0;
}
```

What happens when you call `printf`?

A simplified path:

```text
Your C program
      |
      v
printf()
      |
      v
C library formatting
      |
      v
stdio buffering
      |
      v
write()
      |
      v
Linux kernel
```

You can investigate the kernel-facing part using:

```bash
strace ./app
```

To focus on writes:

```bash
strace -e trace=write ./app
```

To save the trace:

```bash
strace -o trace.log ./app
```

To follow child processes:

```bash
strace -f ./app
```

| Investigation | Why it's useful |
|---|---|
| `write()` | See how output reaches the kernel. |
| `read()` | Investigate file/input operations. |
| `openat()` | Observe file opening. |
| `close()` | Observe file-descriptor cleanup. |
| `mmap()` | Observe virtual-memory mapping. |
| `fork()`/`clone()` | Observe process or thread creation. |
| `execve()` | Observe program execution. |
| `wait4()` | Observe process waiting. |

**Modules:** Primarily 07.

A subtle but important point: one `printf()` does not necessarily create one `write()` syscall. The C library may buffer output and combine multiple operations.

`strace` intercepts and records system calls and signals, including their arguments and return values. [Arch Manual Pages](https://man.archlinux.org/man/strace.1?utm_source=chatgpt.com)

## 4.3 perf — performance profiling

Your `perf` executable is installed.

It gives you access to Linux performance-monitoring infrastructure and, where available, hardware performance counters.

Consider:

```c
for (unsigned long i = 0; i < 100000000; ++i) {
    sum += i;
}
```

You might want to investigate:

- How many CPU cycles were consumed?
- How many instructions executed?
- How many branch mispredictions occurred?
- How many cache references or misses were recorded?
- Which function consumed the most time?

Start with:

```bash
perf list
```

Then:

```bash
perf stat ./app
```

Or:

```bash
perf stat -e cycles,instructions,branches,branch-misses ./app
```

For more detailed statistics:

```bash
perf stat -d ./app
```

| Measurement | Meaning |
|---|---|
| Cycles | Processor cycles attributed to the workload. |
| Instructions | Instructions retired or counted by the selected event. |
| IPC | Instructions per cycle, when derived from compatible counts. |
| Branches | Branch instructions/events. |
| Branch misses | Mispredicted branches. |
| Cache events | Cache-related performance measurements, when supported. |
| Page faults | Memory-management events. |

**Modules:** Primarily after Modules 03–07, especially CPU and memory-hierarchy studies.

The available hardware events depend on your actual processor, kernel and permissions. Use `perf list` to discover them rather than assuming every cache event exists. [GitHub](https://github.com/torvalds/linux/blob/master/tools/perf/Documentation/perf-stat.txt?utm_source=chatgpt.com)

## 4.4 CodeScene CLI

Your executable:

```text
/home/uni-kernel/.local/bin/cs
```

CodeScene helps assess code health and identify maintainability problems.

Your manual defines these local thresholds:

| Metric | Threshold |
|---|---:|
| Function length warning | 70 lines |
| Cyclomatic complexity warning | 9 |
| Nesting depth warning | 3 |
| Maximum function arguments | 4 |
| Bumpy Road nesting depth | 2 |

It detects patterns such as:

- Brain Methods.
- Bumpy Road.
- Deep Nesting.

Useful commands:

```bash
cs rules-config validate
cs check-rules path/to/file.c
cs check path/to/file.c
cs delta --staged
```

Full CodeScene analysis may require your personal access token:

```bash
export CS_ACCESS_TOKEN="<your-token>"
```

Never commit or share this token.

**Modules:** 03–07, especially larger multifile systems projects.

Your handmanual records the local code-health thresholds and CLI workflow.

---

# 5. Programming interfaces, binary formats and protocols

This is an especially important category.

A tool tells you *how to investigate something*. A standard or protocol tells you *how different components are expected to communicate or interpret information*.

For systems programming, these specifications are often more important than the editor or IDE.

## 5.1 ISO C99 — the language contract

ISO C99 defines the behavior of your C program at the language level.

| Area | What it defines | Example | Modules |
|---|---|---|---|
| Types | Integer, floating-point, character and derived types | `int`, `double`, `struct` | 01, 04–06 |
| Expressions | Arithmetic, logical and bitwise behavior | `a + b`, `x << 2` | 01 |
| Conversions | Integer promotions and usual arithmetic conversions | `int + unsigned int` | 01 |
| Functions | Declarations, definitions and calls | `int add(int, int)` | 03 |
| Pointers | Pointer arithmetic, indirection and object access | `p + 1`, `*p` | 04, 05 |
| Arrays | Array types and indexing | `int a[10]` | 04, 05 |
| Structures | Aggregate object layout rules | `struct node` | 06 |
| Memory allocation | Standard allocation interfaces | `malloc`, `calloc`, `realloc`, `free` | 06 |
| Standard I/O | Stream-based input and output | `fopen`, `fread`, `fprintf` | 07 |
| Translation | Preprocessing, compilation and linking requirements | Translation units | 03 |

Why study the standard?

Because you must distinguish:

```text
What ISO C guarantees
          |
          v
What GCC happens to implement
          |
          v
What x86-64 hardware happens to do
```

For example, ISO C99 does not universally guarantee that a signed integer uses two's complement, even though your current machine does.

## 5.2 IEEE 754 — floating-point representation

This is the standard we'll use to understand the floating-point format implemented by your typical x86-64 GCC environment.

| Concept | Meaning | Where it matters |
|---|---|---|
| Binary32 | Common 32-bit floating-point representation | `float` |
| Binary64 | Common 64-bit representation | `double` |
| Sign | Positive/negative sign field | Floating-point decoding |
| Exponent | Controls scale | Numerical range |
| Significand | Holds significant precision bits | Accuracy |
| Rounding | Determines how operations approximate results | Numerical calculations |
| Subnormal values | Represent very small values below the normal range | Underflow |
| NaN | Not-a-Number value | Invalid numerical results |
| Infinity | Non-finite value | Overflow and special arithmetic |

**Module:** 01.

## 5.3 System V AMD64 ABI

This is the binary interface we'll use when studying x86-64 functions.

It specifies things such as:

- Register assignments for function arguments.
- Return-value conventions.
- Caller-saved and callee-saved registers.
- Stack alignment.
- Stack frame expectations.
- Structure and data passing conventions.

For example, the ordinary integer argument registers are:

| Argument | Register |
|---|---|
| 1 | `RDI` |
| 2 | `RSI` |
| 3 | `RDX` |
| 4 | `RCX` |
| 5 | `R8` |
| 6 | `R9` |

A function's integer return value is normally in `RAX`.

**Modules:** 02, 03 and 05.

Your manual includes the corresponding register cheat sheet.

Reference: [System V AMD64 ABI](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf).

## 5.4 ELF — Executable and Linkable Format

ELF describes the layout of Linux object files, executables and shared libraries.

| ELF component | Purpose | Investigation |
|---|---|---|
| ELF header | Identifies the file type and architecture | `readelf -h` |
| Section headers | Describe file sections | `readelf -S` |
| Program headers | Describe loadable segments | `readelf -l` |
| `.text` | Instructions | `objdump -d` |
| `.rodata` | Read-only data | `readelf -S` |
| `.data` | Initialized writable data | `readelf -S` |
| `.bss` | Zero-initialized storage | `readelf -S` |
| `.symtab` | General symbol information | `readelf -Ws` |
| `.dynsym` | Dynamic symbol information | `readelf --dyn-syms` |
| Relocation sections | Describe address-dependent references | `readelf -r` |
| GOT | Address indirection table | `readelf -S`, `objdump` |
| PLT | Dynamic function-call machinery | `objdump -d` |

**Modules:** 03 and 05 primarily, with further use in 07.

Reference: [ELF specification](https://refspecs.linuxfoundation.org/elf/elfspec.pdf).

## 5.5 POSIX — Portable Operating System Interface

POSIX defines interfaces that C programs can use to interact with an operating system.

This becomes essential when you stop writing only standalone C programs and start writing actual UNIX-style systems software.

| Interface | Purpose | Example project | Module |
|---|---|---|---|
| `open()` | Open a file and obtain a file descriptor | Database storage | 07 |
| `close()` | Close a file descriptor | Database and shell | 07 |
| `read()` | Read from a file descriptor | Input processing | 07 |
| `write()` | Write to a file descriptor | Output and logging | 07 |
| `lseek()` | Change file offset | Log-file handling | 07 |
| `fork()` | Create a child process | UNIX shell | 07 |
| `execvp()` | Replace process image with another program | Shell command execution | 07 |
| `waitpid()` | Wait for child processes | Shell process management | 07 |
| `pipe()` | Create a unidirectional data channel | Shell pipelines | 07 |
| `dup2()` | Duplicate file descriptors | I/O redirection | 07 |
| `mmap()` | Map file or anonymous memory | Custom allocator | 06, 07 |
| `munmap()` | Remove a mapping | Allocator cleanup | 06, 07 |
| `sigaction()` | Configure signal handling | Shell | 07 |
| `fsync()` | Request synchronization of file data | Durable storage extension | 07 |

Your manual explicitly includes `pipe()`, `fork()`, `execvp()`, `dup2()`, `waitpid()` and signal handling in its shell project.

Reference: [POSIX.1 — The Open Group Base Specifications](https://pubs.opengroup.org/onlinepubs/9699919799/).

### Important distinction: POSIX APIs versus Linux system calls

Consider:

```c
printf("Hello\n");
```

This is a C standard-library operation.

Consider:

```c
write(1, "Hello\n", 6);
```

This is a POSIX file-descriptor interface.

Under Linux, these operations eventually interact with the kernel through system-call machinery, but they are not identical interfaces.

Similarly:

```c
FILE *fp = fopen("data.txt", "r");
```

and:

```c
int fd = open("data.txt", O_RDONLY);
```

belong to different abstraction levels.

We'll study both.

## 5.6 Linux syscall ABI

A system call requests a service from the Linux kernel.

On your x86-64 system, the raw syscall convention differs from ordinary function calling.

| Purpose | Register |
|---|---|
| Syscall number | `RAX` |
| Argument 1 | `RDI` |
| Argument 2 | `RSI` |
| Argument 3 | `RDX` |
| Argument 4 | `R10` |
| Argument 5 | `R8` |
| Argument 6 | `R9` |
| Return value | `RAX` |

The instruction used is:

```asm
syscall
```

This will be particularly important when investigating:

- `write`
- `read`
- `exit`
- `mmap`
- `execve`
- `openat`

**Module:** 07, then revisited in deeper Linux systems studies.

## 5.7 File descriptors and I/O

A file descriptor is a small integer associated with an open file or another I/O resource in a process.

The standard descriptors are:

| Descriptor | Name |
|---:|---|
| 0 | Standard input (`stdin`) |
| 1 | Standard output (`stdout`) |
| 2 | Standard error (`stderr`) |

This model is central to pipes and redirection.

For example:

```bash
./program > output.txt
```

Redirects standard output to a file.

And:

```bash
./program 2> errors.txt
```

Redirects standard error.

In your shell project, you'll implement this behavior yourself using file descriptors and `dup2()`.

## 5.8 Application-level binary formats

This is something you'll begin designing yourself in the capstone projects.

For example, your telemetry-header project and key-value database need a defined binary representation.

| Concept | Meaning | Why it matters |
|---|---|---|
| Endianness | Byte order used to represent multibyte values | Portability |
| Serialization | Converting logical data into bytes | File/network representation |
| Deserialization | Reconstructing data from bytes | Reading stored records |
| Field widths | Exact number of bits or bytes allocated to fields | Preventing ambiguous layouts |
| Alignment | Memory-address constraints | Memory correctness and performance |
| Padding | Extra bytes inserted into structures | ABI and layout differences |
| Checksums | Detecting accidental corruption | Data integrity |

### CRC32

Your key-value store design uses CRC32 for data-integrity checking.

A CRC helps detect accidental changes in stored records.

However, CRC32 isn't cryptographic authentication. It does not protect against a malicious attacker deliberately constructing modified records with matching CRC values.

Also, CRC32 alone is ambiguous: an implementation must specify the exact variant, including polynomial, initial value, reflection behavior and final XOR.

Your manual specifies CRC32 data validation, but does not specify the exact CRC32 variant. That must be established in the implementation specification.

## 5.9 Memory alignment and allocation conventions

Your allocator capstone has a particularly interesting constraint:

```text
16-byte aligned payload addresses
32-byte block header
Circular doubly linked free list
Boundary-tag coalescing
mmap(MAP_ANONYMOUS) backend expansion
```

These are project-specific design constraints, not universal C rules.

| Concept | Purpose | Where you'll investigate |
|---|---|---|
| Alignment | Ensure addresses satisfy required boundaries | Structures and allocator |
| Padding | Account for layout requirements | Module 06 |
| Free list | Track reusable blocks | Allocator |
| Boundary tags | Support neighboring-block coalescing | Allocator |
| `mmap()` | Obtain memory mappings from the OS | Allocator |
| Fragmentation | Understand wasted or unusable memory | Allocator |

**Modules:** 06 and 07.

The allocator specification is documented in your manual.

---

# 6. Which tools and standards belong to which module?

This is the consolidated module-to-tool mapping.

| Module | Main subjects | Tools you should use | Standards / interfaces |
|---|---|---|---|
| **01 — Foundations** | Types, arithmetic, IEEE 754, conversions, bitwise operations | GCC, clangd, GDB, UBSan, `objdump` | ISO C99, IEEE 754, x86-64 integer model |
| **02 — Control flow & stack** | Branching, loops, stack behavior, execution flow | GCC, GDB, `objdump`, CLion | ISO C99, System V AMD64 ABI |
| **03 — Functions & program structure** | Functions, declarations, recursion, compilation units, linking | GCC, Make, `nm`, `readelf`, GDB, clangd | ISO C99, System V AMD64 ABI, ELF |
| **04 — Pointers & arrays** | Pointer arithmetic, arrays, bounds and object access | GCC, ASan, UBSan, GDB, Valgrind | ISO C99 object and pointer rules |
| **05 — Advanced pointers** | Pointer-to-array, array-of-pointers, function pointers, declarations | GCC, clangd, GDB, ASan, `objdump` | ISO C99, System V AMD64 ABI |
| **06 — Structures & dynamic memory** | Struct layout, padding, alignment, unions, allocation | GDB, ASan, UBSan, Valgrind, CodeScene | ISO C99, ABI layout conventions, allocator design |
| **07 — UNIX interfaces** | Files, processes, I/O, pipes, signals, system calls | GDB, strace, Make, GCC, Binutils, perf | POSIX, Linux syscall ABI, ELF |
| **Advanced systems studies** | Loader, CPU, caches, TLB, memory hierarchy, hardware | GDB, `readelf`, `objdump`, strace, perf | ELF, System V ABI, Linux interfaces, processor architecture |

The first six modules won't require every tool. For example, `strace` becomes most valuable once you begin studying file descriptors and system calls, while Valgrind becomes especially valuable once you start managing heap allocations.

# 7. Your laboratory projects and what they teach

Your manual already has seven practical laboratory directories. These are not random exercises; they build toward the systems capstones.

| Lab | Directory | Main concepts | Tools | What you gain |
|---|---|---|---|---|
| 01. Compilation pipeline | `01_compilation_pipeline/` | Preprocessing, compilation, assembly, linking, optimization | GCC, `objdump`, `strace`, Make | Understand how source becomes an executable. |
| 02. Make and multifile | `02_make_and_multifile/` | Translation units, header guards, dependencies, modular programming | GCC, Make, clangd | Build maintainable mult-file programs. |
| 03. GDB mastery | `03_gdb_mastery/` | Segmentation faults, recursion overflow, corruption, alignment | GDB, CLion | Diagnose actual execution failures. |
| 04. Memory sanitizers | `04_memory_sanitizers/` | Use-after-free, double-free, leaks, out-of-bounds access | ASan, UBSan, Valgrind | Develop memory-safe C programs. |
| 05. Binary analysis | `05_binary_analysis/` | ELF, symbols, sections, disassembly | `nm`, `readelf`, `objdump` | Understand compiled binaries. |
| 06. Pointer gauntlet | `06_gate_pointer_drills/` | Pointer scaling, endianness, padding, function pointers, arrays | GCC, GDB, sanitizers | Develop deep pointer and memory reasoning. |
| 07. Capstone projects | `07_capstone_projects/` | Allocators, shell implementation, persistent database | All relevant tools | Integrate C and systems-programming knowledge. |

The manual gives the specific objectives and commands for these laboratories.

## The three major systems projects

These deserve special attention.

### A. Custom memory allocator — `my_malloc`

| Specification | Description |
|---|---|
| Data structure | Circular doubly linked free list |
| Payload alignment | 16 bytes |
| Block header | 32 bytes |
| Memory acquisition | `mmap(MAP_ANONYMOUS)` |
| Allocation strategy | Custom free-list management |
| Memory recovery | Boundary-tag coalescing |

You will learn how memory allocators manage blocks, fragmentation, alignment and reuse.

### B. UNIX shell — `minish`

| Interface | Use |
|---|---|
| `fork()` | Create child processes |
| `execvp()` | Execute commands |
| `pipe()` | Connect process input/output |
| `dup2()` | Redirect file descriptors |
| `waitpid()` | Reap child processes |
| Signals | Handle interactive interruption |

You will effectively build a small UNIX shell.

### C. Durable key-value store — `kv_store`

| Component | Purpose |
|---|---|
| Append-only log | Persistent record storage |
| CRC32 | Record-integrity checking |
| Hash index | Fast in-memory lookup |
| Log compaction | Reclaim space |
| Crash recovery | Recover state after restart |

These project specifications are already part of your handmanual.

---

# 8. How all the tools fit together in an actual project

This is the workflow I recommend establishing for substantial C programs.

| Stage | Activity | Tools |
|---|---|---|
| 1. Write | Implement source code | Neovim, LazyVim |
| 2. Analyze | Check declarations, types and diagnostics | clangd |
| 3. Compile | Enforce C99 and warning policies | GCC |
| 4. Build | Resolve multifile dependencies | GNU Make |
| 5. Test | Execute normal and boundary tests | Test harness |
| 6. Sanitize | Check memory errors and selected undefined behavior | ASan, UBSan |
| 7. Inspect memory | Find invalid and uninitialized memory usage | Valgrind |
| 8. Debug | Investigate failures step by step | GDB, codelldb, CLion |
| 9. Inspect binary | Examine symbols, sections and assembly | Binutils |
| 10. Trace OS interaction | Observe system calls and signals | strace |
| 11. Profile | Measure execution and performance events | perf |
| 12. Assess quality | Check complexity and maintainability | CodeScene |
| 13. Verify integration | Execute complete regression tests | GNU Make and test harness |

This is a **verification workflow**, not a requirement to run all 13 stages after every tiny source-code change.

For example, an arithmetic exercise in Module 01 does not need a full `perf` analysis. A memory allocator in Module 06 absolutely deserves sanitizer, debugger and allocator-specific stress testing.

## 8.1 Three build profiles you should maintain

Don't use one compilation command for every possible task.

Maintain three separate configurations.

| Profile | Compiler settings | Main purpose |
|---|---|---|
| Strict build | `-std=c99 -Wall -Wextra -Werror -pedantic` | Enforce language and warning discipline. |
| Debug build | `-g3 -O0 -fno-omit-frame-pointer` | Make execution easier to inspect with GDB. |
| Sanitizer build | `-g3 -O1 -fsanitize=address,undefined -fno-omit-frame-pointer` | Detect instrumented memory errors and undefined behavior. |

For the sanitizer profile:

```bash
gcc -std=c99 \
    -Wall -Wextra -Wpedantic \
    -g3 -O1 \
    -fno-omit-frame-pointer \
    -fsanitize=address,undefined \
    -fno-sanitize-recover=all \
    program.c -o program_san
```

For your debug profile:

```bash
gcc -std=c99 \
    -Wall -Wextra -Werror -pedantic \
    -g3 -O0 \
    -fno-omit-frame-pointer \
    program.c -o program_debug
```

For your optimized profile:

```bash
gcc -std=c99 \
    -Wall -Wextra -Wpedantic \
    -O2 \
    program.c -o program_release
```

Compare the generated machine code:

```bash
objdump -d -M intel program_debug > debug.asm
objdump -d -M intel program_release > release.asm
diff -u debug.asm release.asm
```

You'll eventually become comfortable explaining why the two outputs differ.

---

# 9. A few important distinctions and corrections

There are some things I don't want you to misunderstand as you progress.

| Item | Correct understanding |
|---|---|
| clangd vs Clang | clangd is a language server, not the `clang` compiler executable. |
| GDB vs codelldb | GDB and LLDB are separate debuggers. codelldb connects LLDB to a DAP client. |
| POSIX vs Linux syscall ABI | POSIX defines programming interfaces; the Linux syscall ABI defines how raw system calls are invoked on your architecture. |
| ISO C99 vs System V ABI | C99 defines language behavior; the ABI defines binary interoperability conventions. |
| ASan vs Valgrind | They detect overlapping but different categories of problems. |
| `strace` vs `perf` | `strace` investigates kernel interactions; `perf` investigates performance events. |
| ELF sections vs segments | Sections organize file content; segments describe information used for loading. |
| `printf` vs `write` | `printf` is formatted stdio; `write` is a file-descriptor interface. |
| CRC32 vs cryptography | CRC32 detects accidental corruption; it is not cryptographic authentication. |
| Linux freestanding executable vs bare metal | A no-libc program using Linux syscalls still runs under the Linux kernel. It is not literally bare-metal hardware software. |

One correction to the terminology in your handmanual: the `freestanding.c` exercise uses a custom `_start` and direct Linux syscalls without the normal C runtime. That's an excellent exercise in startup and syscall mechanics, but it is better described as a **freestanding/no-libc Linux userspace program**, rather than a true bare-metal program. Your manual describes the experiment and its syscall numbers in the compilation laboratory. HANDMANUAL

## 9.1 Protocols we have not specified yet

Your current curriculum establishes POSIX process and file interfaces, ELF, ABI conventions and CRC32-based storage integrity.

It does not yet prescribe a networking stack or network protocol.

For example, TCP, UDP, sockets, HTTP and network byte-order protocols are not currently requirements of the documented capstone projects.

We can add networking later, but I would not introduce it before you understand file descriptors, processes, memory management and serialization.

---

# 10. Verified hardware and operating-system baseline

You supplied the following diagnostics on 2026-11-20. This section records the observed environment so later ABI, memory, CPU and performance experiments can refer to a fixed baseline. Re-run the commands after major OS, kernel, firmware or toolchain updates.

## 10.1 Operating system and runtime

| Property | Observed value | How we will use it |
|---|---|---|
| Kernel | `7.0.0-38-generic` (`#38-Ubuntu`, `PREEMPT_DYNAMIC`) | Kernel/userspace boundary, scheduling and syscall studies. |
| Architecture | `x86_64` | x86-64 instructions and ABI. |
| GCC target | `x86_64-linux-gnu` | Default compilation target. |
| Userspace word size | 64 bits (`getconf LONG_BIT`) | LP64 and pointer-width experiments; still verify C types with `sizeof`. |
| C library | glibc 2.43 (`2.43-2ubuntu2.7`) | C runtime, startup, stdio and allocation behavior. |
| Base page size | 4096 bytes | Virtual memory, page faults and `mmap` experiments. |
| Endianness | Little-endian | Object representation and binary serialization. |

## 10.2 CPU and cache profile

| Property | Observed value | Interpretation |
|---|---|---|
| CPU | Intel Core i5-12450H, 12th Gen Alder Lake | Hybrid Intel mobile processor. |
| Physical cores | 8 | Intel specifies 4 P-cores + 4 E-cores. |
| Logical CPUs | 12 online (`0–11`) | P-core SMT plus E-core threads. |
| Sockets / NUMA | 1 socket / 1 NUMA node | Single-socket learning environment. |
| Advertised max frequency | 4.40 GHz shown by `lscpu` | P-core max turbo; not a fixed frequency. E-core max turbo is 3.30 GHz per Intel's specification. |
| Address sizes | 48-bit virtual / 39-bit physical | CPU-reported address widths, not installed memory size. |
| L1 data cache | 320 KiB across 8 instances | Aggregate `lscpu` report. |
| L1 instruction cache | 384 KiB across 8 instances | Aggregate `lscpu` report. |
| L2 cache | 7 MiB across 5 instances | Aggregate `lscpu` report; the five instances reflect the hybrid cache topology. |
| L3 cache | 12 MiB across 1 instance | Shared last-level cache reported by `lscpu`; Intel lists 12 MB Smart Cache. |

The model's official specifications list 4 P-cores, 4 E-cores, 12 threads, up to 4.40 GHz P-core turbo, up to 3.30 GHz E-core turbo and 12 MB Intel Smart Cache: [Intel Core i5-12450H specifications](https://www.intel.com/content/www/us/en/products/sku/132222/intel-core-i512450h-processor-12m-cache-up-to-4-40-ghz/specifications.html).

`lscpu` reports cache totals and instance counts. Do not infer every cache's exact per-core capacity or sharing arrangement from the aggregate table alone; use sysfs for the detailed topology.

## 10.3 CPU features relevant to later modules

Your `lscpu` flags include, among others:

- SSE through SSE4.2.
- AVX, AVX2 and FMA.
- BMI1 and BMI2.
- AES-NI and SHA extensions.
- AVX-VNNI.
- GFNI, VAES and VPCLMULQDQ.
- Intel VT-x (`vmx`).

These flags indicate CPU/OS-exposed capabilities. They do not mean every C build automatically uses those instructions. Compiler target options and runtime dispatch determine which instructions a binary may use. Keep generic builds as the default; experiment with `-march=native` only when explicitly studying machine-specific code generation and performance.

## 10.4 Hybrid-aware performance-counter workflow

Your `perf list` output contains both `cpu_core` and `cpu_atom` PMU event groups. This is consistent with Linux perf's Intel hybrid support: separate event sources are exposed for P-core and E-core types. Event availability can differ between the PMUs. [Linux `perf-stat` documentation](https://man7.org/linux/man-pages/man1/perf-stat.1.html).

Map logical CPUs before pinning a benchmark:

```bash
printf 'P-core CPU IDs: '
cat /sys/bus/event_source/devices/cpu_core/cpus

printf 'E-core CPU IDs: '
cat /sys/bus/event_source/devices/cpu_atom/cpus

lscpu -e=CPU,CORE,SOCKET,NODE,ONLINE
```

Inspect relevant event names:

```bash
perf list | grep -E 'cpu_core/(cycles|instructions)|cpu_atom/(cycles|instructions)'
```

Example PMU-specific measurements (only if those events appear in your `perf list`):

```bash
perf stat -e cpu_core/cycles/,cpu_core/instructions/ -- ./benchmark
perf stat -e cpu_atom/cycles/,cpu_atom/instructions/ -- ./benchmark
```

For controlled comparisons, pin the workload to a CPU ID belonging to the intended core class, repeat runs, include warm-up, and record power/thermal conditions. Check permissions if perf reports `Permission denied`:

```bash
cat /proc/sys/kernel/perf_event_paranoid
perf stat -- sleep 1
```

Do not change system-wide perf security settings just to make a first experiment work; inspect the error and current policy first.

## 10.5 Remaining optional diagnostics

The supplied output does not establish installed RAM capacity/type, exact P-core/E-core logical CPU mapping, or whether all performance counters are permitted. These are the only useful environment details still worth collecting for later hardware labs:

```bash
printf "\n===== MEMORY =====\n"
free -h
lsmem

printf "\n===== HYBRID CPU MAP =====\n"
cat /sys/bus/event_source/devices/cpu_core/cpus
cat /sys/bus/event_source/devices/cpu_atom/cpus
lscpu -e=CPU,CORE,SOCKET,NODE,ONLINE

printf "\n===== REMAINING TOOL VERSIONS =====\n"
clang --version
clangd --version
perf --version
codelldb --version 2>&1 | head -n 5

printf "\n===== PERF PERMISSION =====\n"
cat /proc/sys/kernel/perf_event_paranoid
perf stat -- sleep 1
```

No need to collect these before continuing Module 01. The core development toolchain has already passed its diagnostic.

---

# 11. Your complete technology stack at a glance

This is the final condensed reference.

| Layer | Technology | What you're learning |
|---|---|---|
| Programming language | ISO C99 | Language semantics and correctness |
| Floating-point arithmetic | IEEE 754 | Numerical representation |
| Compiler | GCC 15.2 | Translation and optimization |
| Editor | Neovim + LazyVim | Development workflow |
| Language intelligence | clangd | AST-based code analysis |
| IDE | CLion | Project-wide development and debugging |
| Build automation | GNU Make | Dependency management |
| Compilation database | `compile_commands.json` | Consistent compiler configuration |
| Debugger | GDB | Execution-state inspection |
| Visual debugger | codelldb | DAP-based debugging through LLDB |
| Memory checking | ASan | Memory-access errors |
| Undefined behavior checking | UBSan | Instrumented undefined operations |
| Additional memory checking | Valgrind Memcheck | Initializedness, leaks and invalid memory access |
| Test infrastructure | Shell test harness | Automated verification |
| Code quality | CodeScene | Maintainability and complexity |
| Binary format | ELF | Executable and object-file structures |
| Binary tools | Binutils | Symbols, relocation and machine code |
| Binary interface | System V AMD64 ABI | Function calls and register conventions |
| Operating-system interface | POSIX | Files, processes, signals and pipes |
| Kernel interface | Linux syscall ABI | System-call mechanics |
| System-call tracing | strace | Kernel interaction |
| Performance analysis | perf | CPU performance measurement |
| Memory allocation | `malloc`, custom allocator, `mmap` | Heap management and virtual memory |
| Persistent storage | Append-only log, CRC32 | Data integrity and crash recovery |
| Process management | `fork`, `exec`, `waitpid` | UNIX process architecture |

## 12. The learning progression

Everything above fits into this progression:

```text
                  C LANGUAGE
                      |
          +-----------+-----------+
          |                       |
          v                       v
     TYPE SYSTEM              CONTROL FLOW
          |                       |
          +-----------+-----------+
                      |
                      v
                 C PROGRAMS
                      |
                      v
              COMPILER TOOLCHAIN
                      |
              +-------+-------+
              |               |
              v               v
          ASSEMBLY           LINKER
              |               |
              +-------+-------+
                      |
                      v
                  ELF / ABI
                      |
                      v
               PROCESS MEMORY
                      |
                      v
                POSIX / LINUX
                      |
                      v
                SYSTEM CALLS
                      |
                      v
              CPU ARCHITECTURE
                      |
                      v
             MEMORY HIERARCHY
                      |
                      v
              DIGITAL HARDWARE
```

Your capstone projects will connect several of these layers at once.

---

## 13. Primary references to keep bookmarked

These are the reference documents I recommend keeping beside your C-lab repository.

| Reference | What to use it for |
|---|---|
| [ISO C99 draft N1256](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1256.pdf) | Language rules and standard-library behavior |
| [ISO C11 draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) | Later language rules and comparison with C99 |
| [GNU GCC documentation](https://gcc.gnu.org/onlinedocs/) | Compiler flags, optimization and instrumentation |
| [GNU Make manual](https://www.gnu.org/software/make/manual/) | Build automation |
| [GDB documentation](https://sourceware.org/gdb/current/onlinedocs/gdb/) | Debugging |
| [Valgrind manual](https://valgrind.org/docs/manual/manual.html) | Memory analysis |
| [System V AMD64 ABI](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf) | Calling convention and binary interfaces |
| [ELF specification](https://refspecs.linuxfoundation.org/elf/elfspec.pdf) | ELF structure |
| [POSIX specifications](https://pubs.opengroup.org/onlinepubs/9699919799/) | UNIX interfaces |
| [Linux man-pages](https://man7.org/linux/man-pages/) | Linux system calls and interfaces |
| [Linux perf documentation](https://perf.wiki.kernel.org/) | Performance investigation |
| [GNU Binutils documentation](https://sourceware.org/binutils/docs/) | Binary inspection |

My suggestion is to maintain a local `references/` directory and record which document applies to each module.

---

### My final recommendation

There are three things I particularly want you to develop throughout this journey:

**1. Language-level reasoning:** Be able to explain what ISO C guarantees without relying on what happened to work on your machine.

**2. Machine-level reasoning:** Be able to inspect assembly, registers, memory, ELF and system calls to verify how your implementation behaves.

**3. Engineering-level reasoning:** Be able to write programs that are testable, maintainable, memory-safe and robust against failure.

When you eventually implement your allocator, shell and persistent database, these three skills should come together.

Your environment is already well equipped for this. We don't need to keep installing random tools. We need to learn to use the existing ones deliberately and understand the systems they expose.
