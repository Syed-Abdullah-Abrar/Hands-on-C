# Day 01 Paper Gauntlet: Translation Phases, Preprocessor & ELF Relocations

**Rule:** Solve every problem below **before** running `gcc` or `readelf`.

---

## Part A: ISO C99 Translation Phases (`§5.1.1.2`) & Preprocessor Engine

1. **Phase 2 vs. Phase 3 (Line Splicing Before Comments)**:
   Predict whether this program compiles under `-std=c99`, and exact `stdout`:
   ```c
   #include <stdio.h>
   int main(void) {
       int x = 5;
       // Set x to 100 on next line: \
       x = 100;
       printf("%d\n", x);
       return 0;
   }
   ```
   - Your prediction & Phase trace:

2. **Phase 3 Maximal Munch & Preprocessing Numbers (`§6.4.8`)**:
   Why does `int a = 0x10e-1;` fail with a compiler error, whereas `int b = 0x10f-1;` compiles cleanly and evaluates to `270`? Trace exact tokens produced in Phase 3 for both lines:
   - `0x10e-1` tokens:
   - `0x10f-1` tokens:

3. **5-Step Macro Expansion (`#` / `##` Prescan Suppression & Blue-Painting)**:
   Given:
   ```c
   #define VER 9
   #define S1(x) #x
   #define S2(x) S1(x)
   #define C1(a, b) a##b
   #define C2(a, b) C1(a, b)
   #define LOOP (1 + LOOP)
   ```
   Write the exact Phase-4 expanded token output for:
   - `S1(VER)` $\rightarrow$
   - `S2(VER)` $\rightarrow$
   - `C1(VER, _tag)` $\rightarrow$
   - `C2(VER, _tag)` $\rightarrow$
   - `LOOP` (when `int LOOP = 10;` is in scope above `#define LOOP`) $\rightarrow$

4. **Silent-Zero `#if` Trap (`§6.10.1`)**:
   If neither `ARCH_X86` nor `ARCH_ARM` is `#define`d, what does `#if ARCH_X86 == ARCH_ARM` evaluate to, and which GCC flag turns this into a diagnostic?
   - Answer:

---

## Part B: ELF64 Relocations & Process Initialization Stack

5. **`R_X86_64_PLT32` / `R_X86_64_PC32` Hand Calculation**:
   Suppose inside `.text` of `app`, a `callq` instruction (`e8 __ __ __ __`, 5 bytes total) begins at virtual address `0x401120`:
   - `0x401120`: opcode `0xe8` (`1` byte)
   - `0x401121`: 32-bit signed displacement field (`4` bytes) $\implies$ patch site $P = \text{0x401121}$
   - Next instruction `$rip` = `0x401125`
   - Relocation entry has explicit addend $A = -4$, and target symbol `helper` resides at $S = \text{0x401185}$.
   Compute the exact 32-bit value $V = S + A - P$ in hex, write its **4 little-endian bytes** patched at `0x401121..0x401124`, and verify `$rip + V == S`:
   - $V = $
   - Patched bytes (`0x401121..0x401124`):
   - Verification `0x401125 + V`:

6. **System V AMD64 Initial `_start` Stack Layout**:
   When the Linux kernel's `execve("./app", {"./app", "-v", NULL}, {"PATH=/bin", NULL})` transfers control to `_start`, draw the exact 8-byte words starting at `0(%rsp)`, `8(%rsp)`, `16(%rsp)`, `24(%rsp)`, `32(%rsp)`, `40(%rsp)`, `48(%rsp)`:
   - Stack map:
