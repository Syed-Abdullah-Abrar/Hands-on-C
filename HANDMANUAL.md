# Systems Engineering & Laboratory Handmanual: C-Lab
**Platform**: Linux `x86_64` | **Standard**: ISO C99 (`-std=c99 -Wall -Wextra -Werror -pedantic`)  
**Repository**: `/home/uni-kernel/dev/Prog-Lang/C-lab`  
**Toolchain**: GCC 15.2 | GNU GDB 17.1 | GNU Make 4.4 | Binutils 2.46 | JetBrains CLion & PyCharm Pro | CodeScene CLI

---

## 1. System Architecture & Environment Map

This repository trains low-level systems programming, compilation pipelines, memory mechanics, and bare-metal POSIX interfaces.

### 1.1 Directory Layout & Component Roles

```
/home/uni-kernel/dev/Prog-Lang/C-lab/
├── HANDMANUAL.md                     <- This master operational and troubleshooting manual
├── README.md                         <- Core specifications, flags, and ABI reference
├── compile_commands.json             <- AST compilation database for clangd, CLion, and PyCharm
├── setup_check.sh                    <- Automated toolchain diagnostic script
├── .codescene/
│   └── code-health-rules.json        <- Strict ISO C99 and Python CodeScene quality thresholds
├── modules/                          <- Theoretical GATE CSE & K&R curriculum modules (01 to 07)
│   ├── ROADMAP.md                    <- Master curriculum roadmap and standards matrix
│   └── module_01.md ... module_07.md <- 6-part pedagogy: Theory, K&R code, Assembly, Traps, Drills
├── 01_compilation_pipeline/          <- Stage-by-stage translation (cpp -> cc1 -> as -> ld)
├── 02_make_and_multifile/            <- Modular C, header guards, automated dependency tracking (-MMD)
├── 03_gdb_mastery/                   <- Triage of SIGSEGV, recursion overflow, corruption, alignment
├── 04_memory_sanitizers/             <- ASan, UBSan, Valgrind verification (leaks, UAF, double-free)
├── 05_binary_analysis/               <- ELF structure, symbols (nm), sections (readelf), disassembly
├── 06_gate_pointer_drills/           <- 10 pointer gauntlets (scaling, endianness, dispatch, row-major)
├── 07_capstone_projects/             <- Full systems projects:
│   ├── my_malloc/                    <- 16-byte aligned circular free-list memory allocator
│   ├── minish/                       <- POSIX Unix shell with pipelines, redirection, signal handling
│   └── kv_store/                     <- Append-only log key-value database with CRC32 integrity
└── tests/                            <- Master automated test suites (Tiers 1, 2, 3, and 4)
    ├── run_e2e_tests.sh              <- End-to-end master test harness
    └── test_tier[1-4]_*.sh           <- Progressive verification tiers
```

### 1.2 System File Locations & Launchers

| Subsystem | File / Command | Description |
|---|---|---|
| **IdeaVim Config** | [`~/.ideavimrc`](file:///home/uni-kernel/.ideavimrc) | Vim keymap configuration for CLion and PyCharm |
| **PyCharm Pro CLI** | [`~/.local/bin/pycharm`](file:///home/uni-kernel/.local/bin/pycharm) | Symlinked launcher to JetBrains PyCharm Pro 2026.2.3 |
| **CLion Launcher** | [`~/.local/bin/clion`](file:///home/uni-kernel/.local/bin/clion) | Shell locator and launcher for JetBrains CLion |
| **JetBrains Toolbox** | [`~/.local/bin/jetbrains-toolbox`](file:///home/uni-kernel/.local/bin/jetbrains-toolbox) | JetBrains application and license manager |
| **CodeScene CLI** | [`~/.local/bin/cs`](file:///home/uni-kernel/.local/bin/cs) | Static analysis and Code Health verification tool |
| **CodeScene Rules** | [`.codescene/code-health-rules.json`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/.codescene/code-health-rules.json) | Local complexity and smell threshold configuration |
| **Compilation DB** | [`compile_commands.json`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/compile_commands.json) | Exact compiler arguments per translation unit (34 files) |

---

## 2. Terminal-First Development Workflow

All laboratory work supports terminal-only execution and terminal-launched JetBrains graphical inspection.

### 2.1 Essential Terminal Commands

```bash
# 1. Run full toolchain diagnostic
bash /home/uni-kernel/dev/Prog-Lang/C-lab/setup_check.sh

# 2. Execute master test suite (all 4 tiers)
cd /home/uni-kernel/dev/Prog-Lang/C-lab/tests && bash run_e2e_tests.sh

# 3. Clean and build an individual lab module (e.g., Lab 03)
cd /home/uni-kernel/dev/Prog-Lang/C-lab/03_gdb_mastery
make clean && make all && ./test.sh

# 4. Clean and test all capstone projects
cd /home/uni-kernel/dev/Prog-Lang/C-lab/07_capstone_projects
make clean && make all && ./test_all.sh
```

### 2.2 Launching JetBrains IDEs from Terminal

Open project directories directly without using the graphical mouse interface:

```bash
# Open C-lab in CLion as a Compilation Database project
clion /home/uni-kernel/dev/Prog-Lang/C-lab

# Open a specific file at an exact line number
clion --line 40 /home/uni-kernel/dev/Prog-Lang/C-lab/06_gate_pointer_drills/gauntlet.c

# Compare two files using the JetBrains structural diff engine
clion diff /home/uni-kernel/dev/Prog-Lang/C-lab/01_compilation_pipeline/pipeline_O0.s \
           /home/uni-kernel/dev/Prog-Lang/C-lab/01_compilation_pipeline/pipeline_O2.s

# Launch PyCharm Pro for Python ML / C-Extension development
pycharm /home/uni-kernel/dev/Prog-Lang/C-lab
```

---

## 3. IdeaVim Keyboard Navigation (`~/.ideavimrc`)

The JetBrains environment uses [`~/.ideavimrc`](file:///home/uni-kernel/.ideavimrc), matching your Neovim LazyVim key bindings.

### 3.1 Window Splits & Motion
- `<Space>`: Mapleader key.
- `<C-h>`, `<C-j>`, `<C-k>`, `<C-l>`: Move focus between split editor windows.
- `<leader>sv`: Split editor vertically.
- `<leader>sh`: Split editor horizontally.
- `<leader>sc`: Close current split window (`Unsplit`).
- `<leader>so`: Close all other split windows (`UnsplitAll`).
- `<leader>w`: Save active file (`:w`).
- `<leader>q`: Close active buffer (`CloseContent`).
- `<leader>uw`: Toggle soft line wrapping.
- `<leader>uz`: Toggle Zen / Distraction-Free mode.

### 3.2 AST & LSP Code Navigation
- `gd`: Jump to declaration (`GotoDeclaration`).
- `gi`: Jump to implementation (`GotoImplementation`).
- `gr`: Find all symbol usages (`ShowUsages`).
- `gt`: Jump to type declaration (`GotoTypeDeclaration`).
- `gh`: Toggle between C header file (`.h`) and source file (`.c`) (`GotoHeaderSource`).
- `K`: Expand preprocessor macro / show quick documentation (`QuickJavaDoc`).
- `<leader>ca`: Open CodeScene / Clang-Tidy intentions and quick fixes (`ShowIntentionActions`).
- `<leader>cr`: Refactor / rename symbol project-wide (`RenameElement`).
- `<leader>cf`: Auto-format code according to C99 standards (`ReformatCode`).
- `]d` / `[d`: Navigate to next / previous diagnostic warning or error.

### 3.3 Hardware Debugging & GDB Registers
- `<leader>db`: Toggle breakpoint at current line.
- `<leader>dc`: Edit conditional breakpoint parameters.
- `<leader>dd`: Start debugging session.
- `<leader>dr`: Run target binary without debugger.
- `<leader>ds`: Terminate active debug session.
- `<leader>dn`: Step over instruction/line (`next` in GDB).
- `<leader>di`: Step into function call (`step` in GDB).
- `<leader>do`: Step out of current function (`finish` in GDB).
- `<leader>dm`: Open Hex Memory View (inspect heap/stack memory bytes).
- `<leader>da`: Toggle CPU Assembly view (inspect `x86_64` machine instructions).
- `<leader>de`: Evaluate arbitrary C expression in active stack frame.

### 3.4 Tool Window Toggles (Zero-Mouse Architecture)
- `<leader>ep`: Toggle Project tree view.
- `<leader>et`: Toggle integrated terminal.
- `<leader>ed`: Toggle Debugger and GDB console pane.
- `<leader>ex`: Toggle Problems / Diagnostics tool window.
- `<leader>eg`: Toggle Git status window.
- `<Esc>`: Close all open tool windows and return focus to the editor buffer.

---

## 4. CodeScene Quality & Code Health Manual

CodeScene measures code quality through **Code Health** (scale: `1.0` to `10.0`) and detects anti-patterns (Brain Methods, Bumpy Road, Deep Nesting).

### 4.1 Enforced Quality Thresholds ([`.codescene/code-health-rules.json`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/.codescene/code-health-rules.json))

| Metric Rule | ISO C99 Threshold | Systems Engineering Justification |
|---|---|---|
| `function_lines_of_code_warning` | **70 LOC** | Keeps functions focused on a single responsibility; prevents monolithic functions. |
| `function_cyclomatic_complexity_warning` | **9** | Limits distinct execution paths; simplifies test cases and mental reasoning. |
| `function_nesting_depth_warning` | **3 levels** | Restricts deeply nested `if`/`for`/`while` blocks; forces early guard returns. |
| `function_max_arguments` | **4 parameters** | Fits directly into System V AMD64 ABI registers (`%rdi`, `%rsi`, `%rdx`, `%rcx`) without stack spills. |
| `function_bumpy_road_nesting_level_depth` | **2 levels** | Eliminates alternating indentations and fragmented error-handling paths. |

### 4.2 Terminal Workflow with `cs` CLI

```bash
# 1. Verify rules configuration integrity
cd /home/uni-kernel/dev/Prog-Lang/C-lab
cs rules-config validate

# 2. Check which rule applies to a specific source file
cs check-rules 07_capstone_projects/my_malloc/src/my_malloc.c

# 3. Export Personal Access Token (PAT) for full analysis
export CS_ACCESS_TOKEN="<your-codescene-pat>"

# 4. Review staged Git changes before committing
cs delta --staged

# 5. Check a specific file for Code Health defects
cs check 07_capstone_projects/kv_store/src/kv_store.c
```

---

## 5. Lab-by-Lab Execution & Operational Guide

### Lab 01: The C Compilation Pipeline (`01_compilation_pipeline/`)
- **Key Concepts**: Four translation phases (`cpp` $\to$ `cc1` $\to$ `as` $\to$ `ld`), stack frame spills in `-O0` vs register allocation in `-O2`, bare-metal freestanding binaries.
- **Commands**:
  ```bash
  cd 01_compilation_pipeline
  make clean && make all && ./test.sh
  ```
- **Key Files**:
  - [`pipeline.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/01_compilation_pipeline/pipeline.c): Demonstrates macro stringification (`#x`), constant folding (`2*3*4*5*6` $\to$ `720`), and dead code elimination.
  - [`freestanding.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/01_compilation_pipeline/freestanding.c): Direct Linux system calls via inline assembly (`SYS_WRITE = 1`, `SYS_EXIT = 60`) entering at `_start` without `libc`.
- **Key Verification**:
  ```bash
  # Compare stack frame pointer (%rbp) usage across optimization levels:
  grep -c "%rbp" pipeline_O0.s    # > 30 stack memory accesses
  grep -c "%rbp" pipeline_O2.s    # 0 accesses (frame pointer omitted)

  # Trace syscalls: freestanding issues 2 syscalls; hosted pipeline issues 38
  strace -c ./freestanding
  strace -c ./pipeline
  ```

---

### Lab 02: Modular C & GNU Make (`02_make_and_multifile/`)
- **Key Concepts**: Translation units, header guards (`#ifndef`), automatic dependency tracking (`-MMD -MP`), modular `include/` and `src/` layout.
- **Commands**:
  ```bash
  cd 02_make_and_multifile
  make clean && make all && ./test.sh
  ```
- **Key Files**:
  - [`include/vector.h`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/02_make_and_multifile/include/vector.h): Opaque struct declaration and interface contract.
  - [`src/vector.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/02_make_and_multifile/src/vector.c): Dynamic geometric resizing (2x growth) and boundary checks.
- **IdeaVim Action**: Place cursor on `vector_init` in `main.c` and press `gh` to jump to its header declaration in `vector.h`, then press `gd` to jump to its implementation in `vector.c`.

---

### Lab 03: GDB Mastery & Debugging (`03_gdb_mastery/`)
- **Key Concepts**: Crash triage, stack unwinding, pointer corruption, hardware data watchpoints, natural struct alignment and padding.
- **Commands**:
  ```bash
  cd 03_gdb_mastery
  make clean && make all && ./test.sh
  ```
- **Triage Targets**:
  - [`segfault.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/03_gdb_mastery/segfault.c): NULL pointer dereference in array loop.
  - [`corrupted_pointer.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/03_gdb_mastery/corrupted_pointer.c): Wild pointer overwrite.
  - [`infinite_recursion.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/03_gdb_mastery/infinite_recursion.c): Stack overflow exhausting user-space stack space.
  - [`struct_alignment.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/03_gdb_mastery/struct_alignment.c): Calculation of padding bytes for 1-byte, 4-byte, and 8-byte primitives.
- **Automated GDB Batch Scripting**:
  ```bash
  gdb --batch -x scripts/gdb_segfault.gdb ./segfault
  gdb --batch -x scripts/gdb_struct.gdb ./struct_alignment
  ```

---

### Lab 04: Memory Sanitizers & Valgrind (`04_memory_sanitizers/`)
- **Key Concepts**: AddressSanitizer (ASan) shadow memory, UndefinedBehaviorSanitizer (UBSan), Valgrind Memcheck.
- **Commands**:
  ```bash
  cd 04_memory_sanitizers
  make clean && make all && ./test.sh
  ```
- **Paired Experiments**:
  - [`list_broken.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/04_memory_sanitizers/list_broken.c) vs [`list_fixed.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/04_memory_sanitizers/list_fixed.c): Heap use-after-free, double-free, and memory leaks.
  - [`hash_broken.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/04_memory_sanitizers/hash_broken.c) vs [`hash_fixed.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/04_memory_sanitizers/hash_fixed.c): Out-of-bounds array reads and uninitialized memory access.
- **Sanitizer Flags**: Compiled with `-fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer -g3`.

---

### Lab 05: Binary Analysis & ELF Internals (`05_binary_analysis/`)
- **Key Concepts**: Executable and Linkable Format (ELF), Symbol table scopes (`nm`), ELF headers (`readelf`), disassembly (`objdump`).
- **Commands**:
  ```bash
  cd 05_binary_analysis
  make clean && make all && ./test.sh
  ```
- **Inspecting ELF Segments in [`target.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/05_binary_analysis/target.c)**:
  ```bash
  nm -C ./target | grep " g_"       # Inspect global variables: D (data), B (bss)
  readelf -S ./target | grep rodata # Inspect read-only data section permissions
  objdump -d -M intel ./target      # Disassemble text section into Intel syntax
  ```

---

### Lab 06: GATE CSE Pointer Gauntlet (`06_gate_pointer_drills/`)
- **Key Concepts**: 10 rigorous unit-tested pointer and memory mechanics in [`gauntlet.c`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/06_gate_pointer_drills/gauntlet.c):
  1. Pointer arithmetic scaling: byte offset equals `k * sizeof(T)`.
  2. Endianness verification: little-endian byte ordering on `x86_64`.
  3. Struct padding and alignment: `offsetof` calculations.
  4. Generic pointer swapping via `void **` indirection.
  5. Function pointer dispatch tables.
  6. 2D array row-major linearization: `Index(r, c) = r * COLS + c`.
  7. Dynamic array geometric reallocation simulation.
  8. Re-entrant string tokenization pointer state machine (`my_strtok_r`).
  9. Array of pointers (`int *arr[N]`) vs Pointer to an array (`int (*ptr)[N]`).
  10. Complex declaration evaluation using the Spiral Rule.
- **Commands**:
  ```bash
  cd 06_gate_pointer_drills
  make clean && make all && ./test.sh
  ```

---

### Lab 07: Capstone Systems Projects (`07_capstone_projects/`)

```bash
cd 07_capstone_projects
make clean && make all && ./test_all.sh
```

#### 1. Custom Memory Allocator (`my_malloc/`)
- **Architecture**: Circular doubly linked free list, 16-byte aligned payload addresses, boundary tag coalescing, `mmap(MAP_ANONYMOUS)` backend expansion.
- **Key Header**: [`my_malloc/include/my_malloc.h`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/07_capstone_projects/my_malloc/include/my_malloc.h)
- **Header Alignment**: Exactly 32 bytes (`sizeof(block_header_t) == 32`).
- **Test Harness**: Interleaved allocation, fragmentation stress, and 1.5x buffer growth.

#### 2. Unix Shell (`minish/`)
- **Architecture**: Command tokenizer, recursive process pipeline execution (`pipe()`, `fork()`, `execvp()`), file redirection (`dup2()`), signal safety (`SIGINT` handler with `write()`), and asynchronous zombie reaping (`waitpid(-1, &status, WNOHANG)`).
- **Key Header**: [`minish/include/shell.h`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/07_capstone_projects/minish/include/shell.h)

#### 3. Durable Key-Value Store (`kv_store/`)
- **Architecture**: Append-only log architecture, CRC32 data validation, in-memory hash index (`1024` buckets), log compaction, and crash recovery across process restarts.
- **Key Header**: [`kv_store/include/kv_store.h`](file:///home/uni-kernel/dev/Prog-Lang/C-lab/07_capstone_projects/kv_store/include/kv_store.h)

---

## 6. Universal Blocker Troubleshooting & Triage Playbook

### 6.1 Compiler Errors (`-std=c99 -Wall -Wextra -Werror -pedantic`)

| Error Message | Root Cause | Compliant Solution |
|---|---|---|
| `error: ISO C90 forbids mixed declarations and code` | Compiler flag defaulted to legacy C90. | Add `-std=c99` to `CFLAGS` in Makefile. |
| `error: unused parameter 'var' [-Werror=unused-parameter]` | Function parameter is not referenced in body. | Cast parameter to void: `(void)var;` at top of function. |
| `error: comparison between signed and unsigned integer` | Comparing `int i` with `size_t len`. | Use `size_t i` for buffer indices and loop counters. |
| `error: function declaration isn’t a prototype` | Legacy empty parameter list `int foo();`. | Explicitly specify void: `int foo(void);`. |
| `error: no previous prototype for 'bar'` | Global function defined without header declaration. | Add prototype to corresponding `.h` or declare function as `static`. |

---

### 6.2 Segmentation Faults & Memory Bugs (GDB Triage Protocol)

When a target binary crashes with `SIGSEGV` or `SIGABRT`:

1. **Step 1: Obtain the Full Stack Trace**:
   ```bash
   gdb -q -ex "run" -ex "bt full" -ex "quit" ./buggy_binary
   ```
2. **Step 2: Inspect Faulting Instruction and CPU Registers**:
   Inside GDB:
   ```gdb
   info registers
   disassemble $rip-16, $rip+16
   ```
   If `%rdi` or `%rax` is `0x0000000000000000`, a NULL pointer was dereferenced.
3. **Step 3: Inspect Memory at Address**:
   ```gdb
   x/4gx $rsp        # Examine top 4 64-bit words of the stack
   x/16xb ptr        # Examine 16 raw bytes at pointer in hexadecimal
   ```
4. **Step 4: Trap Memory Corruption with Watchpoints**:
   If a struct member or pointer gets overwritten unexpectedly:
   ```gdb
   break target_function
   run
   watch my_struct.corrupted_field   # Traps exactly when field is modified
   continue
   ```

---

### 6.3 AddressSanitizer (ASan) Traps

1. **`heap-use-after-free`**:
   - *Cause*: A pointer dereferenced memory after `free()` was called.
   - *Fix*: Set pointers to `NULL` immediately after `free(p); p = NULL;`, or inspect the lifetime of the holding struct.
2. **`heap-buffer-overflow`**:
   - *Cause*: Reading or writing past the allocated `malloc(size)` boundary.
   - *Fix*: Verify off-by-one errors in `strlen()` allocation (remember `+ 1` for null-terminator `\0`).
3. **`attempting double-free`**:
   - *Cause*: Calling `free(p)` twice on the same pointer address.
   - *Fix*: Track block state flags (e.g., `is_free` in allocator blocks) or set pointer to `NULL`.

---

### 6.4 Linker Errors (`ld`)

1. **`undefined reference to 'function_name'`**:
   - *Cause*: The function prototype was in a `.h` file, but the `.o` implementation was not passed to the linker command.
   - *Fix*: Add `$(OBJ_DIR)/function_name.o` to the Makefile target dependencies.
2. **`multiple definition of 'variable_name'`**:
   - *Cause*: Global variable defined in a header without `extern`.
   - *Fix*: Use `extern int g_counter;` in `header.h`, and define `int g_counter = 0;` in exactly one `.c` translation unit.
3. **`undefined reference to 'main'` during freestanding compilation**:
   - *Cause*: Freestanding binaries enter at `_start`, not `main`.
   - *Fix*: Ensure `void _start(void)` exists in source and pass `-nostdlib` or compile with `ld -m elf_x86_64`.

---

### 6.5 JetBrains IDE & Toolchain Blockers

1. **CLion Shows Red Unresolved Header Warnings**:
   - *Cause*: CLion opened without indexing `compile_commands.json`.
   - *Fix*: Right click `compile_commands.json` in the Project view $\to$ click **Load Compilation Database Project**.
2. **Debugger Breakpoints Not Being Hit**:
   - *Cause*: The binary was compiled with `-O2` or `-O3` (functions inlined, variables eliminated), or compiled without `-g3`.
   - *Fix*: Build using the debug target: `make clean && make CFLAGS="-g3 -O0 -fno-omit-frame-pointer"`.
3. **CLion Not Installed**:
   - *Fix*: Run `sudo snap install clion --classic` or run `jetbrains-toolbox`.

---

### 6.6 CodeScene Blockers

1. **`In order to use the full CLI tool you will need to set up your environment with a Personal Access Token`**:
   - *Cause*: Missing `CS_ACCESS_TOKEN` environment variable.
   - *Fix*: Generate a token at [codescene.io PAT](https://codescene.io/users/me/pat) and add `export CS_ACCESS_TOKEN="..."` to `~/.zshrc`.
2. **Code Health Degradation Warning on Commit**:
   - *Cause*: Function exceeds 70 LOC, cyclomatic complexity exceeds 9, or nesting depth exceeds 3.
   - *Fix*:
     - Extract nested loops/switches into dedicated helper functions (`static inline`).
     - Invert conditional statements to return early on error conditions, reducing indentation levels.
     - Replace complex multi-branch condition chains with lookup tables or function pointer arrays.

---

## 7. Quick Reference & System V AMD64 ABI Cheat Sheet

### 7.1 Register Roles & Calling Conventions (`x86_64`)

| Register | Bit 63..0 | Bit 31..0 | Role | Preserved by Callee? |
|---|---|---|---|---|
| `%rax` | Full 64-bit | `%eax` | 1st Return Value / Syscall Number | **No** (Caller-Saved) |
| `%rdi` | Full 64-bit | `%edi` | **1st Function Argument** / Syscall Arg 1 | **No** (Caller-Saved) |
| `%rsi` | Full 64-bit | `%esi` | **2nd Function Argument** / Syscall Arg 2 | **No** (Caller-Saved) |
| `%rdx` | Full 64-bit | `%edx` | **3rd Function Argument** / Syscall Arg 3 | **No** (Caller-Saved) |
| `%rcx` | Full 64-bit | `%ecx` | **4th Function Argument** / Syscall Arg 4 | **No** (Caller-Saved) |
| `%r8`  | Full 64-bit | `%r8d` | **5th Function Argument** / Syscall Arg 5 | **No** (Caller-Saved) |
| `%r9`  | Full 64-bit | `%r9d` | **6th Function Argument** / Syscall Arg 6 | **No** (Caller-Saved) |
| `%rbp` | Full 64-bit | `%ebp` | Frame Pointer (Base of stack frame) | **Yes** (Callee-Saved) |
| `%rsp` | Full 64-bit | `%esp` | Stack Pointer (Top of stack frame) | **Yes** (Callee-Saved) |
| `%rbx`, `%r12`–`%r15` | 64-bit | — | Local variables across calls | **Yes** (Callee-Saved) |

### 7.2 Strict Compilation Flags

```bash
gcc -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes -g3 -fno-omit-frame-pointer
```

### 7.3 Pointer Arithmetic Axioms
1. For any pointer `T *p` and integer `i`:
   $$\text{Address}(p + i) = \text{Address}(p) + \left(i \times \operatorname{sizeof}(T)\right)$$
2. For any two pointers `p1` and `p2` to elements of the same array:
   $$p2 - p1 = \frac{\text{Address}(p2) - \text{Address}(p1)}{\operatorname{sizeof}(T)} \quad (\text{type is } \texttt{ptrdiff\_t})$$
3. Array subscript equivalence:
   $$\texttt{arr}[i] \equiv *(\texttt{arr} + i) \equiv *(i + \texttt{arr}) \equiv i[\texttt{arr}]$$
