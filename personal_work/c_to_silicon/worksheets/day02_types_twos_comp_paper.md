# Day 02 Paper Gauntlet: Data Models, Endianness, $\mathbb{Z}/2^w\mathbb{Z}$ Ring & Overflow Flags

**Rule:** Complete without a calculator or compiler.

---

## Part A: Data Models & Object Representation

1. Fill in exact byte sizes (`sizeof`) across the three major C data models:

   | Type | ILP32 (32-bit x86 / RV32) | LP64 (Linux x86-64 / ARM64 / RV64) | LLP64 (64-bit Windows) |
   | :--- | :---: | :---: | :---: |
   | `char` | | | |
   | `short` | | | |
   | `int` | | | |
   | `long` | | | |
   | `long long` | | | |
   | `void *` / `size_t` | | | |

2. Store `uint64_t val = 0xDEADBEEFCAFEBABEULL;` at base address `0x2000`. Write the exact byte at each address `0x2000 .. 0x2007` under:
   - **Little-Endian (`x86_64`, `aarch64`, `riscv64`)**:
   - **Big-Endian (`aarch64_be`, network wire order)**:

3. Explain why `char c; while ((c = getchar()) != EOF)` fails in two *different* ways on `x86_64-linux-gnu` vs `aarch64-linux-gnu` / `riscv64-linux-gnu`:
   - On `x86_64` (`char` signed):
   - On `aarch64` / `riscv64` (`__CHAR_UNSIGNED__ == 1`):

---

## Part B: Two's Complement Derivations & Hardware `CF` vs. `OF` Flags

4. **8-Bit Two's Complement Encode** (show `+x`, `~x`, `~x + 1`, and verify with $-128\cdot b_7 + \sum_{i=0}^6 b_i 2^i$):
   - `+5`   = 
   - `-5`   = 
   - `+17`  = 
   - `-17`  = 
   - `+127` = 
   - `-128` = 

5. **32-Bit Boundary Hex Decodes** (write both `uint32_t` and `int32_t` decimal values):
   - `0x00000000` $\rightarrow$ unsigned: __________, signed: __________
   - `0x00000001` $\rightarrow$ unsigned: __________, signed: __________
   - `0x7FFFFFFF` $\rightarrow$ unsigned: __________, signed: __________
   - `0x80000000` $\rightarrow$ unsigned: __________, signed: __________
   - `0xFFFFFFFF` $\rightarrow$ unsigned: __________, signed: __________
   - `0xFFFFFFFE` $\rightarrow$ unsigned: __________, signed: __________

6. **8-Bit Hardware Adder Flag Trace**:
   Perform binary addition and determine the 8-bit result, **Carry Flag (`CF` = unsigned overflow)**, **Overflow Flag (`OF` = $C_7 \oplus C_8$ = signed overflow)**, **Zero Flag (`ZF`)**, and **Sign Flag (`SF`)**:
   - `00000101 (+5)   + 11111011 (-5 / 251u)` $\rightarrow$ Sum8: ________, `CF`: _, `OF`: _, `ZF`: _, `SF`: _
   - `01111111 (+127) + 00000001 (+1)`        $\rightarrow$ Sum8: ________, `CF`: _, `OF`: _, `ZF`: _, `SF`: _
   - `11111111 (-1)   + 00000001 (+1)`        $\rightarrow$ Sum8: ________, `CF`: _, `OF`: _, `ZF`: _, `SF`: _
   - `10000000 (-128) + 11111111 (-1 / 255u)` $\rightarrow$ Sum8: ________, `CF`: _, `OF`: _, `ZF`: _, `SF`: _

7. **Safe `INT32_MIN` Magnitude Proof**:
   Prove step-by-step why `(uint32_t)(-(x + 1)) + 1U` evaluates to `2147483648U` (`0x80000000U`) when `x == INT32_MIN` (`-2147483648`) without triggering signed overflow at any intermediate step:
   - Proof:
