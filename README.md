# Linux C Systems & Toolchain Lab Manual

This document is the master laboratory manual and reference guide for systems programming, compilation pipelines, debugging workflows, and binary analysis under ISO C99 on Linux `x86_64` (System V AMD64 ABI).

---

## 1. Laboratory Overview and Architecture

The laboratory provides a systematic progression from source code translation to kernel interfaces and bare-metal systems projects.

```
                      +-----------------------------+
                      |   01_compilation_pipeline   |
                      |   Preprocessing -> Linking  |
                      +--------------+--------------+
                                     |
                                     v
                      +-----------------------------+
                      |    02_make_and_multifile    |
                      |   Modular C & Build Systems |
                      +--------------+--------------+
                                     |
                                     v
                      +-----------------------------+
                      |       03_gdb_mastery        |
                      |   Stack, Memory & Registers |
                      +--------------+--------------+
                                     |
                                     v
                      +-----------------------------+
                      |    04_memory_sanitizers     |
                      |    ASan, UBSan, Valgrind    |
                      +--------------+--------------+
                                     |
                                     v
                      +-----------------------------+
                      |     05_binary_analysis      |
                      |   ELF, Symbols & Syscalls   |
                      +--------------+--------------+
                                     |
                                     v
                      +-----------------------------+
                      |   06_gate_pointer_drills    |
                      |  10-Drill Pointer Gauntlet  |
                      +--------------+--------------+
                                     |
                                     v
                      +-----------------------------+
                      |    07_capstone_projects     |
                      | my_malloc | minish | kv_store|
                      +-----------------------------+
```

### Directory Structure

| Directory | Core Focus | Reference Standards |
|---|---|---|
| `01_compilation_pipeline/` | Preprocessor (`-E`), Compiler (`-S`), Assembler (`-c`), Linker (`ld`) | K&R Ch 1, 4.11; C99 5.1.1.2 |
| `02_make_and_multifile/` | Translation units, header guards, `-MMD -MP`, build profiles | K&R Ch 4.3–4.5; GNU Make |
| `03_gdb_mastery/` | Triage of segfaults, stack overflow, pointer corruption, alignment | K&R Ch 5; System V ABI |
| `04_memory_sanitizers/` | Heap corruption, use-after-free, double-free, leaks via ASan/Valgrind | K&R Ch 5.4, 6.5 |
| `05_binary_analysis/` | Symbol tables (`nm`), ELF sections (`readelf`), disassembly (`objdump`), syscalls (`strace`) | System V ABI; Linux ELF |
| `06_gate_pointer_drills/` | 10 unit-tested drills: arithmetic, endianness, padding, `void**`, dispatch | K&R Ch 5.1–5.12; GATE CSE |
| `07_capstone_projects/` | Systems implementations: custom allocator, Unix shell, durable KV store | Linux Kernel Syscalls; POSIX.1 |

---

## 2. Compilation Flags Reference

All laboratory code adheres to strict ISO C99 standards with zero compiler warnings permitted.

```
gcc -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes
```

### Flag Specifications

| Flag | Category | Technical Description |
|---|---|---|
| `-std=c99` | Dialect | Enforces the ISO/IEC 9899:1999 standard. Disables GNU non-standard extensions. |
| `-Wall` | Diagnostics | Enables standard compiler warning diagnostics (uninitialized variables, unused variables, format mismatches). |
| `-Wextra` | Diagnostics | Enables supplementary warning diagnostics (sign comparisons, empty bodies, missing field initializers). |
| `-Werror` | Enforcement | Converts every warning diagnostic into a fatal compilation error. |
| `-pedantic` | Conformity | Strictly issues warnings demanded by ISO C standard rules for non-conforming code. |
| `-Wstrict-prototypes` | Signatures | Demands complete function prototypes with parameter types; forbids legacy empty `()` parameter lists. |
| `-Wmissing-prototypes`| Linkage | Demands that all global functions have prior declarations in header files. |
| `-g3` | Debugging | Generates DWARF debug symbols including preprocessor macro expansions. |
| `-fno-omit-frame-pointer` | Debugging | Preserves base pointer register `%rbp` in stack frames to enable accurate stack unwinding. |
| `-O0` | Optimization | Disables optimization. Generates literal translation of AST into stack memory operations. |
| `-O2` | Optimization | Enables moderate optimizations: register allocation, instruction scheduling, dead code elimination. |
| `-O3` | Optimization | Enables aggressive optimizations: loop unrolling, SIMD auto-vectorization, function inlining. |
| `-fsanitize=address` | Instrumentation | Compiles AddressSanitizer (ASan) runtime to detect out-of-bounds access, use-after-free, double-free. |
| `-fsanitize=undefined` | Instrumentation | Compiles UndefinedBehaviorSanitizer (UBSan) to trap signed overflow, misaligned pointers, null dereferences. |
| `-MMD -MP` | Build System | Generates Makefile dependency tracking rules (`.d` files) while ignoring system headers. |

---

## 3. Toolchain Cheat Sheet

### 3.1 GNU Debugger (`gdb`)

Launch:
```bash
gdb ./binary
gdb --batch -x script.gdb ./binary  # Non-interactive batch execution
```

Key Execution and Control Commands:
```gdb
run [args]             # Start program execution with optional arguments
break <location>       # Set breakpoint at function name or file:line (e.g., break main, break vector.c:42)
break <loc> if <cond>  # Set conditional breakpoint (e.g., break vector_push if v->size > 100)
watch <expression>     # Hardware write watchpoint; breaks when variable memory changes
rwatch <expression>    # Hardware read watchpoint; breaks when variable memory is read
continue (c)           # Resume execution until next breakpoint or termination
next (n)               # Execute next instruction/line without entering function calls (step over)
step (s)               # Execute next instruction/line, entering into function calls (step into)
finish                 # Execute until current stack frame returns
```

Stack Inspection:
```gdb
backtrace (bt)         # Print call stack trace of all frames
bt full                # Print stack frames including all local variables
frame <n>              # Select stack frame number <n>
info frame             # Display detailed metadata of current stack frame
info locals            # Print all local variables within current stack frame
info args              # Print arguments supplied to current function
```

Memory and Register Inspection:
```gdb
print <expr> (p)       # Evaluate and print expression (e.g., p *v, p /x ptr)
x/Nuf <address>        # Examine memory at <address>:
                       #   N = count of units to display
                       #   u = unit size: b (byte), h (halfword/2B), w (word/4B), g (giant/8B)
                       #   f = format: x (hex), d (decimal), u (unsigned), s (string), i (instruction)
x/16xb $rsp            # Examine 16 bytes in hexadecimal at stack pointer %rsp
x/4xw ptr              # Examine 4 32-bit words in hexadecimal at address ptr
info registers         # Print contents of all general-purpose integer registers
print $rax             # Print value of register %rax
```

TUI Mode (Terminal User Interface):
```gdb
layout src             # Split window: source code display on top, command prompt below
layout asm             # Split window: assembly code display
layout regs            # Split window: CPU register values on top of source/assembly
focus cmd              # Set keyboard input focus to command prompt window
tui disable            # Return to standard text CLI mode
```

---

### 3.2 Binary Utilities (`binutils`)

#### `nm` (Symbol Table Extraction)
```bash
nm ./binary            # Print all symbols in symbol table
nm -C ./binary         # Demangle symbol names
nm -p ./binary         # Do not sort symbols; display in symbol table order
nm -v ./binary         # Sort symbols by address
```

Symbol Classification Letters:
- `T` / `t`: Text section symbol (code). Uppercase = global/external; Lowercase = static/internal.
- `D` / `d`: Initialized data section symbol (`.data`).
- `B` / `b`: Uninitialized data section symbol (`.bss`).
- `R` / `r`: Read-only data section symbol (`.rodata`).
- `U`: Undefined symbol (symbol referenced by this object, to be resolved by dynamic/static linker).

#### `readelf` (ELF Header & Structure Inspection)
```bash
readelf -h ./binary    # Display ELF file header (Architecture, ABI, Entry point)
readelf -S ./binary    # Display section header table (.text, .rodata, .data, .bss)
readelf -l ./binary    # Display program header table (Segment mappings: LOAD, DYNAMIC, GNU_STACK)
readelf -r ./binary    # Display relocation entries (unresolved symbol offsets)
readelf -s ./binary    # Display complete symbol table with sizes and scopes
```

#### `objdump` (Disassembly & Object Inspection)
```bash
objdump -d -M intel ./binary    # Disassemble executable sections using Intel syntax
objdump -S -M intel ./binary    # Interleave C source code with disassembled assembly
objdump -t ./binary             # Display symbol table entries
objdump -T ./binary             # Display dynamic symbol table entries
```

---

### 3.3 System Call Tracer (`strace`)

```bash
strace ./binary                          # Trace all system calls executed by process
strace -c ./binary                       # Aggregate syscall execution count, error count, and time
strace -e trace=openat,read,write,close ./binary # Filter specific syscalls
strace -e trace=memory ./binary          # Filter memory-related syscalls (brk, mmap, munmap)
strace -f ./binary                       # Follow child processes spawned via fork/clone
strace -o trace_output.txt ./binary      # Write trace output directly to file
```

---

## 4. System V AMD64 ABI Reference (`x86_64`)

The System V AMD64 ABI defines register usage, calling conventions, and stack layout for Linux on `x86_64`.

### 4.1 Register Usage and Classification

| Register | Bit 63..0 | Bit 31..0 | Role in Function Calls | Preserved Across Calls? |
|---|---|---|---|---|
| `%rax` | Full 64-bit | `%eax` | 1st Return Register / Syscall Number | **No** (Caller-Saved / Scratch) |
| `%rdi` | Full 64-bit | `%edi` | 1st Function Argument | **No** (Caller-Saved / Scratch) |
| `%rsi` | Full 64-bit | `%esi` | 2nd Function Argument | **No** (Caller-Saved / Scratch) |
| `%rdx` | Full 64-bit | `%edx` | 3rd Function Argument / 2nd Return Register | **No** (Caller-Saved / Scratch) |
| `%rcx` | Full 64-bit | `%ecx` | 4th Function Argument | **No** (Caller-Saved / Scratch) |
| `%r8`  | Full 64-bit | `%r8d` | 5th Function Argument | **No** (Caller-Saved / Scratch) |
| `%r9`  | Full 64-bit | `%r9d` | 6th Function Argument | **No** (Caller-Saved / Scratch) |
| `%r10` | Full 64-bit | `%r10d`| Static Chain Pointer / Syscall 4th Arg | **No** (Caller-Saved / Scratch) |
| `%r11` | Full 64-bit | `%r11d`| Temporary Register / Flags Storage in Syscall | **No** (Caller-Saved / Scratch) |
| `%rbx` | Full 64-bit | `%ebx` | Callee-Saved Register | **Yes** (Callee-Saved) |
| `%rsp` | Full 64-bit | `%esp` | Stack Pointer (top of active stack frame) | **Yes** (Callee-Saved) |
| `%rbp` | Full 64-bit | `%ebp` | Frame/Base Pointer (base of current frame) | **Yes** (Callee-Saved) |
| `%r12` | Full 64-bit | `%r12d`| Callee-Saved Register | **Yes** (Callee-Saved) |
| `%r13` | Full 64-bit | `%r13d`| Callee-Saved Register | **Yes** (Callee-Saved) |
| `%r14` | Full 64-bit | `%r14d`| Callee-Saved Register | **Yes** (Callee-Saved) |
| `%r15` | Full 64-bit | `%r15d`| Callee-Saved Register | **Yes** (Callee-Saved) |
| `%xmm0`–`%xmm7` | 128-bit vector | — | Floating-Point Arguments 1–8 / Return | **No** (Caller-Saved) |

### 4.2 Calling Convention Mechanics

1. **Integer/Pointer Arguments**:
   - The first 6 integer or pointer arguments are passed in registers:
     $$\text{Arg 1} \to \%rdi, \quad \text{Arg 2} \to \%rsi, \quad \text{Arg 3} \to \%rdx$$
     $$\text{Arg 4} \to \%rcx, \quad \text{Arg 5} \to \%r8, \quad \text{Arg 6} \to \%r9$$
   - Arguments beyond the 6th argument are pushed onto the stack in reverse order (right-to-left).
2. **Return Values**:
   - Up to 64-bit integer/pointer return values are returned in `%rax`.
   - 128-bit values or paired integers are returned across `%rax` (low 64 bits) and `%rdx` (high 64 bits).
   - Floating-point return values are returned in `%xmm0`.
3. **Stack Alignment Rule**:
   - The stack pointer `%rsp` must be **16-byte aligned** immediately before executing a `call` instruction.
   - When a `call` executes, the CPU pushes the 8-byte return address onto the stack. Therefore, upon entry to a function target (`callee`), `%rsp` satisfies:
     $$(\%rsp + 8) \equiv 0 \pmod{16} \implies \%rsp \equiv 8 \pmod{16}$$
   - Function prologues allocate space or push `%rbp` to restore 16-byte alignment before making nested function calls.
4. **The Red Zone**:
   - A 128-byte region below `%rsp` (the address range `[%rsp - 128, %rsp - 1]`) is designated as the **Red Zone**.
   - Leaf functions (functions that do not call any other functions) can use this 128-byte space for local scratch variables without adjusting `%rsp`.
   - The OS kernel guarantees that hardware interrupts and signal handlers will not overwrite data within the Red Zone of a user-space thread.

---

## 5. Linux Process Virtual Address Space

On Linux `x86_64`, every user process executes within a canonical 48-bit virtual address space ($256 \text{ TB}$).

```
+-------------------------------------------------------------+ 0x7FFFFFFFFFFF
|                        STACK SEGMENT                        |
| - Grows DOWNWARD toward lower memory addresses              |
| - Local variables, stack frames, saved registers, ret addrs |
+-------------------------------------------------------------+
|                              |                              |
|                              v                              |
|                                                             |
|                       (Unmapped Space)                      |
|                                                             |
|                              ^                              |
|                              |                              |
+-------------------------------------------------------------+
|                   MEMORY MAPPING SEGMENT                    |
| - Shared libraries (libc.so), mmap() allocations            |
+-------------------------------------------------------------+
|                        HEAP SEGMENT                         |
| - Grows UPWARD toward higher memory addresses               |
| - Dynamically managed via brk() and sbrk()                  |
+-------------------------------------------------------------+
|                        .bss SECTION                         |
| - Uninitialized global and static variables                 |
| - Allocated at load time; zero-filled by the OS kernel       |
+-------------------------------------------------------------+
|                        .data SECTION                        |
| - Initialized global and static variables                   |
| - Read-Write memory loaded directly from ELF binary file    |
+-------------------------------------------------------------+
|                       .rodata SECTION                       |
| - Read-only constants and string literals                   |
| - Write protection: attempts to write trigger SIGSEGV       |
+-------------------------------------------------------------+
|                        .text SECTION                        |
| - Executable machine instructions                           |
| - Read-only and Executable permissions (RX)                 |
+-------------------------------------------------------------+ 0x000000400000
|                        RESERVED PAGE                        |
| - Unmapped guard space (Null pointer trap zone)             |
+-------------------------------------------------------------+ 0x000000000000
```

### Stack Frame Structure (with Frame Pointer Enabled)

```
High Addresses
    +-----------------------------------------------+
    | Argument 7 (if function has > 6 arguments)    |
    +-----------------------------------------------+
    | Return Address (pushed by 'call' instruction) |
    +-----------------------------------------------+ <- %rsp before call + 8
    | Saved %rbp (pushed by 'push %rbp')            |
    +-----------------------------------------------+ <- %rbp points here
    | Saved Callee-Saved Registers (%rbx, %r12-r15) |
    +-----------------------------------------------+
    | Local Automatic Variables                     |
    | (allocated via 'sub %rsp, <size>')            |
    +-----------------------------------------------+ <- %rsp points here
    | Red Zone (128 bytes scratch space below %rsp) |
    | Leaf functions may write here without 'sub'   |
    +-----------------------------------------------+ <- %rsp - 128
Low Addresses
```

---

## 6. Systems Verification Protocol

Before submitting or reviewing code in this laboratory:

1. **Verify Toolchain Availability**:
   ```bash
   bash setup_check.sh
   ```
2. **Execute Lab 01 (Pipeline)**:
   ```bash
   cd 01_compilation_pipeline && make clean && make && make test
   ```
3. **Execute Lab 02 (Modular Library & Dependencies)**:
   ```bash
   cd 02_make_and_multifile && make clean && make test
   ```
4. **Assert Zero Warnings and Clean Memory**:
   - All C compilation must pass with `-Wall -Wextra -Werror -pedantic`.
   - Sanitizer passes must report 0 leaks and 0 memory errors.
