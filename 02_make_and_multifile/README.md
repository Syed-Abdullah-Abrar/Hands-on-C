# Lab 02: GNU Make, Modular Multi-File Architecture & Dependency Tracking

This laboratory demonstrates modular software architecture in ISO C99, separate translation unit compilation, header guard discipline, external vs static linkage, and automatic prerequisite dependency tracking in GNU Make.

**Reference Standards**:
- K&R 2nd Edition: Chapter 4.3 (External Variables), Chapter 4.4 (Scope Rules), Chapter 4.5 (Header Files).
- ISO C99 Standard (`ISO/IEC 9899:1999`): Section 6.2.2 (Linkages of identifiers), Section 6.7 (Declarations).
- GNU Make Manual: Automatic Prerequisites (`-MMD -MP`), Pattern Rules, Phony Targets.

---

## 1. Modular Architecture & Directory Layout

A production-grade C systems project separates interface contracts from implementation logic:

```
02_make_and_multifile/
├── Makefile                # Multi-profile build automation with dependency tracking
├── test.sh                 # Non-interactive test verification runner
├── include/                # Public header interface definitions
│   ├── math_utils.h        # Mathematical routines and extern operation counter
│   └── vector.h            # Dynamic array struct definition and lifecycle API
└── src/                    # Source translation units (private implementations)
    ├── main.c              # Application entry point orchestrating components
    ├── math_utils.c        # Math implementation with internal static helpers
    └── vector.c            # Dynamic array implementation and memory allocation
```

---

## 2. Linkage and Scope Rules in C99

### 2.1 Include Guards
Every header file MUST encapsulate its definitions with an include guard to prevent multiple-definition compilation errors when transitively included:

```c
#ifndef VECTOR_H
#define VECTOR_H

/* Declarations */

#endif /* VECTOR_H */
```

### 2.2 External Linkage (`extern`)
To share global variables across multiple translation units without violating the One Definition Rule (ODR):
1. **Declaration** in header (`include/math_utils.h`):
   ```c
   extern size_t g_math_operations_count;
   ```
   This informs the compiler that storage for `g_math_operations_count` exists elsewhere.
2. **Single Definition** in exactly one translation unit (`src/math_utils.c`):
   ```c
   size_t g_math_operations_count = 0;
   ```
   The compiler emits a global data symbol `D` into `.data`.
3. **Usage** across any source file (`src/main.c`):
   Including `math_utils.h` allows direct access to `g_math_operations_count`.

### 2.3 Internal Linkage (`static`)
Helper functions that should not be visible outside their immediate translation unit are marked `static`:
```c
static int vector_grow(Vector *v);
```
- In the ELF symbol table, static functions receive local scope (`t`), hiding them from other translation units.
- Eliminates namespace pollution and prevents name collision across independent modules.

---

## 3. Automated Dependency Generation (`-MMD -MP`)

### The Problem
If a Makefile manually lists:
```make
app: src/main.c src/vector.c
    gcc src/main.c src/vector.c -o app
```
Modifying `include/vector.h` will **not** trigger a rebuild, because `make` only checks timestamps of `src/*.c` files. Manually listing every `#include` header for every file is error-prone.

### The Solution: `-MMD -MP`
- `-MMD`: Emits a `.d` prerequisite file listing user headers (omits system headers like `<stdio.h>`).
- `-MP`: Adds an empty target rule for every header file. If a header is renamed or deleted, `make` does not fail with `"No rule to make target 'include/vector.h'"`.

Example generated `.d` file (`build/release/vector.d`):
```make
build/release/vector.o: src/vector.c include/vector.h
include/vector.h:
```

Integrating in Makefile:
```make
-include $(wildcard $(RELEASE_DIR)/*.d)
```
The hyphen prefix `-include` suppresses warnings when `.d` files do not exist yet on a clean build.

---

## 4. Multi-Profile Build Targets

The laboratory Makefile supports three distinct compilation profiles:

| Target | Flags | Purpose |
|---|---|---|
| `make debug` | `-g3 -O0 -DDEBUG` | Full DWARF symbols, zero optimization, preserved frame pointers for GDB inspection. |
| `make sanitize` | `-fsanitize=address,undefined -g3` | AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan) instrumentation. Traps memory leaks and UB at runtime. |
| `make release` (default) | `-O3 -DNDEBUG` | Maximum compiler optimizations, vectorization, assertions disabled. |
| `make clean` | `rm -rf build` | Removes build directories and artifacts. |
| `make test` | `./test.sh` | Executes non-interactive automated test suite. |

---

## 5. Verification Instructions

Run the automated test runner:
```bash
chmod +x test.sh
make test
# or
bash test.sh
```

Manual dependency check:
```bash
# 1. Build release
make release

# 2. Modify include/vector.h
touch include/vector.h

# 3. Observe selective rebuild (vector.o and main.o rebuild; math_utils.o does not rebuild):
make release
```
