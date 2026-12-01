# 04 — Toolchain Forensics Manual: Compilers, GDB, Sanitizers, Valgrind & ELF

This manual gives exact, high-signal workflows for every binary, memory, and debugging instrument installed on your machine.

---

## 1. Compiler Pipeline & Middle-End IR Inspection (`GCC 15.2` & `Clang 21.1`)

When `-O2` deletes a branch or folds a loop into a constant, do **not** guess why—inspect the compiler's internal Static Single Assignment (SSA) Intermediate Representation!

```bash
# 1. Inspect GCC's final GIMPLE SSA tree right before RTL/assembly lowering:
gcc -std=c99 -O2 -fdump-tree-optimized-stdout -S program.c -o /dev/null

# 2. Inspect Clang's typed LLVM IR (.ll):
clang -std=c99 -O2 -S -emit-llvm program.c -o -

# 3. Emit clean assembly interlaced with original C source lines & variable names:
gcc -std=c99 -O2 -g -fverbose-asm -Wa,-adhln program.c -c -o /dev/null | less
```

### Build Profile Discipline (`mk/toolchain.mk`)
Never mix `-O0` with benchmarks or `-O2` with initial line-by-line stepping:
1. **`CFLAGS_DEBUG` (`-O0 -g3 -fno-omit-frame-pointer`)**: `-g3` embeds `#define` macro tables into `.debug_macro` so `gdb` can run `macro expand SQUARE(x+1)` interactively!
2. **`CFLAGS_SANITIZE` (`-O1 -g3 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all`)**: `-fno-sanitize-recover=all` forces immediate nonzero exit (`abort`) on the very first UB or memory violation so automated test scripts catch every defect.
3. **`CFLAGS_RELEASE` (`-O2 -g -DNDEBUG`)**: Full production optimization while keeping non-allocatable DWARF sections on disk (`SHF_ALLOC` unset—zero runtime RAM or `.text` impact!).

---

## 2. ELF64 & Relocation Forensics (`readelf`, `objdump`, `nm`, `xxd`)

| Question | Exact Command | What to Inspect |
| :--- | :--- | :--- |
| Is this `ET_REL` (`.o`), `ET_DYN` (PIE/shared), or static `ET_EXEC`? | `readelf -h file` | `Type:`, `Machine:`, `Entry point address:` (`0x0` in `.o`, `_start` in executable) |
| Where do my globals/constants live, and what enters RAM? | `readelf -S -W file` | Flag `A` (`SHF_ALLOC` = mapped into memory), `W` (writable), `X` (executable); `.bss` is `NOBITS` (0 disk bytes!) |
| How does the Linux kernel `mmap` this executable? | `readelf -l -W file` | `LOAD` segments (`R E` for code, `R` for `.rodata`, `RW` for `.data/.bss`), `INTERP`, `GNU_STACK` (`RW`, never `RWE`!) |
| Which symbols are unresolved (`U`) vs local (`t`/`d`/`b`) vs global (`T`/`D`/`B`)? | `nm -n file` / `readelf -Ws file` | `static` C functions become local `t` (internal linkage); non-`static` become global `T` (external linkage) |
| What addresses must the linker patch, and with what math? | `objdump -dr -M intel file.o` | Interleaves machine bytes (`e8 00 00 00 00`) with exact relocation record (`R_X86_64_PLT32 printf-0x4`) |
| How do shared-library calls resolve at runtime (`PLT`/`GOT`)? | `LD_DEBUG=bindings ./app` | Watch `ld-linux-x86-64.so.2` bind external symbols into `.got` / `.got.plt` |
| What raw bytes are in `.rodata` or a binary database file? | `objdump -s -j .rodata file` or `xxd -g 1 db.rift` | Verify little-endian byte order and string NUL terminators directly |

---

## 3. Register- & Memory-Level Debugging (`GNU GDB 17.1`)

### Essential Interactive Session
```bash
gdb -q ./build/program_debug
```
Inside `(gdb)`:
```gdb
set disassembly-flavor intel
start                           # Temporary breakpoint at main() and run!
layout split                    # TUI split view: C source + Assembly + Command prompt (Ctrl-X A toggles)
info args                       # Function parameters in current stack frame
info locals                     # Automatic variables in current stack frame
info registers                  # General-purpose registers (rax..r15, rip, rsp, rbp, eflags)
print /x $rdi                   # Print 1st argument register in hex
print /t $eax                   # Print %eax in raw binary!
disassemble /rm                 # Source + raw opcode bytes + Intel assembly of current function
x/16xb &var                     # Examine 16 raw bytes in hex at address of `var` (verify endianness!)
x/4gx $rsp                      # Examine four 8-byte (giant) hex words at top of stack
stepi                           # Execute exactly ONE machine instruction (into calls)
nexti                           # Execute ONE machine instruction (stepping over calls)
watch -l my_var                 # Hardware watchpoint (`DR0..DR3`): halts CPU the instant memory changes!
bt full                         # Complete call stack with all frame locals
```

### Non-Interactive Batch Crash / State Triage
Automate reproducible GDB inspections in scripts and reports (used in **Day 04**):
```bash
gdb -batch -ex "start" -ex "info registers" -ex "disassemble /rm" ./build/program_debug
```

---

## 4. Runtime Verification Triad: `ASan`, `UBSan` & `Valgrind`

Understand **how** each tool works mechanically so you never mistake a clean run for a mathematical proof:

1. **AddressSanitizer (`-fsanitize=address`)**:
   - Reserves virtual shadow memory at `1:8` scale (`ShadowAddr = (MemAddr >> 3) + Offset`). Every `8` aligned application bytes map to `1` shadow byte encoding how many bytes are addressable (`00` = all 8 valid; `01..07` = partial; `fa` = heap left redzone; `fd` = freed heap; `f1/f2/f3` = stack redzones).
   - Compiler inserts a fast shadow-byte load+check before every memory load/store (~2x slowdown, vs ~20x in Valgrind).
   - **Catches**: Stack/heap/global buffer overflows, use-after-free, double-free, memory leaks (LeakSanitizer).
   - **Misses**: Reading **uninitialized** stack/heap memory inside valid bounds!

2. **UndefinedBehaviorSanitizer (`-fsanitize=undefined`)**:
   - Compiler inserts inline branch checks around signed `add`/`sub`/`mul`/`neg` (`jo` overflow check!), shifts (`count >= bit_width` or `count < 0`), integer division (`div by 0` or `INT_MIN / -1`), null/misaligned pointers, and unreachable paths.
   - **Misses**: Unsequenced evaluation (`i++ + i++`), strict-aliasing violations, and any unexecuted code branch.

3. **Valgrind Memcheck (`valgrind --leak-check=full --track-origins=yes`)**:
   - JIT-translates compiled binary through **VEX IR** (do **not** run Valgrind on an ASan-compiled binary—run it on normal Debug/Release binaries!).
   - Maintains two shadow bitmaps: **A-bits** (Addressability per byte) and **V-bits** (**Validity/Definedness per individual bit!**).
   - **Unique Superpower**: Catches `Conditional jump or move depends on uninitialised value(s)` down to the exact bit and stack/heap allocation origin!

---

## 5. Kernel Boundary Tracing (`strace 6.19`)

```bash
# Count and time all system calls made by a binary:
strace -c ./program

# Trace file/memory syscalls with decoded fd paths (-y) and instruction pointers (-i):
strace -i -y -e trace=execve,brk,mmap,openat,read,write,pread64,pwrite64,fsync,ftruncate,rename,exit_group ./program
```
**Key Observation**: When `./program` calls `printf("A"); printf("B\n");` on a terminal (line-buffered `stdout`), `strace` shows **one** `write(1, "AB\n", 3)` syscall! When redirected to a file (`./program > out.txt`, block-buffered `4096 B`), `write(2)` only fires when the `4 KiB` glibc `FILE` buffer fills or `exit()` flushes streams prior to `exit_group(2)`.
