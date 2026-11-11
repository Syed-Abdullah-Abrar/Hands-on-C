# Lab 01: The C Compilation Pipeline

This laboratory explores the 4 fundamental stages of compiling C code into machine executables on Linux `x86_64`.

**Reference Standards**:
- K&R 2nd Edition: Chapter 1 (Tutorial Introduction), Chapter 4.11 (The C Preprocessor).
- ISO C99 Standard (`ISO/IEC 9899:1999`): Section 5.1.1.2 (Translation phases).
- System V AMD64 ABI: Linux Kernel Syscall Interface.

---

## 1. The Four Compilation Stages

```
 +-------------------------------------------------------------------------+
 | Stage 1: Preprocessor (cpp)                                             |
 | Input:  pipeline.c                                                      |
 | Action: Macro replacement, header inclusion, conditional compilation   |
 | Output: pipeline.i (Pure expanded C code)                               |
 +------------------------------------+------------------------------------+
                                      |
                                      v
 +-------------------------------------------------------------------------+
 | Stage 2: Compiler Proper (cc1)                                          |
 | Input:  pipeline.i                                                      |
 | Action: Parsing, semantic checks, optimization, code generation         |
 | Output: pipeline_O0.s / pipeline_O2.s (x86_64 Assembly text)             |
 +------------------------------------+------------------------------------+
                                      |
                                      v
 +-------------------------------------------------------------------------+
 | Stage 3: Assembler (as)                                                 |
 | Input:  pipeline.s                                                      |
 | Action: Translation of mnemonic instructions into relocatable machine   |
 |         opcodes and symbol tables                                       |
 | Output: pipeline.o (ELF 64-bit Relocatable Object)                      |
 +------------------------------------+------------------------------------+
                                      |
                                      v
 +-------------------------------------------------------------------------+
 | Stage 4: Linker (ld)                                                    |
 | Input:  pipeline.o + C Runtime (crt1.o, crti.o, crtn.o) + libc.so       |
 | Action: Symbol resolution, address relocation, program segment layout   |
 | Output: pipeline (ELF 64-bit Executable)                                |
 +-------------------------------------------------------------------------+
```

---

## 2. Walkthrough & Manual Inspection Commands

### Stage 1: Preprocessing (`gcc -E`)

The preprocessor handles directives beginning with `#`:
- Strips source comments (`/* ... */` and `// ...`).
- Inlines included header files (`#include <stdio.h>`).
- Expands parameterized macros (`#define SQUARE(x) ((x) * (x))`).
- Evaluates stringification (`#x`) and token concatenation (`##`).
- Resolves conditional blocks (`#ifdef`, `#ifndef`, `#else`, `#endif`).

Command:
```bash
gcc -E -std=c99 pipeline.c -o pipeline.i
```

Inspection:
```bash
# Verify that #define is gone and macros are expanded:
grep -n "SQUARE" pipeline.i       # Should return 0 results
grep -n "PIPELINE_DEMO" pipeline.i # Returns the stringified literal "PIPELINE_DEMO"
```

---

### Stage 2: Compilation (`gcc -S`)

The compiler converts preprocessed C into target assembly. Optimizations drastically change generated assembly:

1. **Unoptimized (`-O0`)**:
   - Variables reside in stack memory slots (`-4(%rbp)`, `-8(%rbp)`).
   - Generates constant memory spills and reloads.
   - Preserves base pointer `%rbp` frame setup.
2. **Optimized (`-O2`)**:
   - Variables are mapped to registers (`%eax`, `%edx`, `%ecx`).
   - Constant expressions are folded at compile time (e.g., `2 * 3 * 4 * 5 * 6` becomes literal `720`).
   - Eliminates dead code branches.
   - Omits frame pointer `%rbp` unless required.

Commands:
```bash
gcc -S -O0 -std=c99 -fno-inline pipeline.c -o pipeline_O0.s
gcc -S -O2 -std=c99 pipeline.c -o pipeline_O2.s
```

Inspection:
```bash
# Compare stack frame pointer (%rbp) references:
grep -c "%rbp" pipeline_O0.s  # > 30 stack memory accesses
grep -c "%rbp" pipeline_O2.s  # 0 accesses (frame pointer omitted)

# Inspect constant folding of 720:
grep -A 4 "constant_folding:" pipeline_O2.s
```

---

### Stage 3: Assembly (`gcc -c`)

The assembler converts assembly instructions into binary machine code packed in an ELF (Executable and Linkable Format) relocatable object.

Key properties of an object file (`.o`):
- Not directly executable.
- Addresses for external functions (like `printf`) are unknown; placeholder addresses (`0x00000000`) are inserted.
- Relocation tables (`.rela.text`) tell the linker where to patch actual addresses later.

Command:
```bash
gcc -c -std=c99 -Wall -Wextra -Werror -pedantic pipeline.c -o pipeline.o
```

Inspection:
```bash
# Inspect relocation entries:
readelf -r pipeline.o

# Inspect symbol table (printf is listed as 'U' for Undefined):
nm pipeline.o
```

---

### Stage 4: Linking (Hosted vs Freestanding)

#### 4A. Hosted Linking (Standard C Library)
The GCC driver invokes the linker with system runtime initialization objects (`crt1.o`, `crti.o`, `crtn.o`) and standard libraries (`libc.so`).

Command:
```bash
gcc pipeline.o -o pipeline
./pipeline
```

#### 4B. Freestanding Bare-Metal Linking (`ld`)
A freestanding environment executes without standard library runtimes or start files.
- The true Linux ELF entry point is `_start`, not `main`.
- System calls are executed directly via `syscall` instruction with arguments passed in `%rdi`, `%rsi`, `%rdx`.

Commands:
```bash
gcc -c -std=c99 -Wall -Wextra -Werror -pedantic -fno-stack-protector freestanding.c -o freestanding.o
ld -m elf_x86_64 freestanding.o -o freestanding
./freestanding
```

Inspection:
```bash
# Verify freestanding binary has no dynamic library dependencies:
ldd ./freestanding   # Outputs: "not a dynamic executable"
```

---

## 3. Automated Test Verification

Run the test suite non-interactively:
```bash
make test
# or
bash test.sh
```
