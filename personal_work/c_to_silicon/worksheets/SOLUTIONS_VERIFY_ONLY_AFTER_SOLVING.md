# Sealed Paper Gauntlet Answer Key (OPEN ONLY AFTER COMMITTING YOUR PAPER SOLUTIONS)

> **Discipline Warning:** Reading an answer before writing your own derivation builds zero exam or debugging intuition. Open a section **only** after completing the corresponding `worksheets/day0N_*_paper.md` file.

---

## Day 01 Solutions (`day01_pipeline_elf_paper.md`)

1. **Line Splicing Before Comments (`§5.1.1.2p1(2–3)`)**:
   - Compiles cleanly and prints **`5`** (NOT `100`!).
   - Phase 2 deletes `\` + newline first, merging `x = 100;` onto the `//` comment line; Phase 3 replaces the entire comment with a single space.

2. **Maximal Munch & Preprocessing Numbers (`§6.4.8`)**:
   - `0x10e-1` is lexed in Phase 3 as **one single preprocessing number** (`0x10e-1`) because the pp-number grammar greedily absorbs `[eE][+-]`! Phase 7 rejects it as a malformed hex float (hex floats use `p`/`P`, not `e`).
   - `0x10f-1` has `f` before `-`, and `[f][-]` is **not** `[eEpP][+-]`, so Phase 3 stops after `0x10f` (`271`) and produces **three tokens**: `0x10f`, `-`, `1` $\implies 271 - 1 = \mathbf{270}$.

3. **5-Step Macro Expansion**:
   - `S1(VER)` $\rightarrow$ `"VER"` (`#` suppresses argument prescan).
   - `S2(VER)` $\rightarrow$ `"9"` (prescan expands `VER` $\rightarrow$ `9` in `S2`, then `S1(9)` stringifies `9`).
   - `C1(VER, _tag)` $\rightarrow$ `VER_tag` (`##` suppresses prescan).
   - `C2(VER, _tag)` $\rightarrow$ `9_tag` (invalid C identifier token in Phase 7, valid pp-number in Phase 4).
   - `LOOP` $\rightarrow$ `(1 + LOOP)` (inner `LOOP` is painted blue per `§6.10.3.4p2` and resolves to variable `LOOP = 10` $\implies 11$).

4. **Silent-Zero `#if` Trap**:
   - Both undefined identifiers become `0` (`0 == 0` $\rightarrow$ **`1` [true]**!). Flag: **`-Wundef`**.

5. **Relocation `R_X86_64_PLT32` / `PC32` Math**:
   - $V = S + A - P = \text{0x401185} + (-4) - \text{0x401121} = \mathbf{\text{0x00000060}}$ (`+96`).
   - Patched little-endian bytes at `0x401121..0x401124`: **`60 00 00 00`**.
   - Check: `$rip + V = \text{0x401125} + \text{0x60} = \text{0x401185} = S$.

6. **Initial `_start` Stack (`execve("./app", {"./app", "-v", NULL}, {"PATH=/bin", NULL})`)**:
   - `0(%rsp)`: `2` (`argc`)
   - `8(%rsp)`: ptr to `"./app"` (`argv[0]`)
   - `16(%rsp)`: ptr to `"-v"` (`argv[1]`)
   - `24(%rsp)`: `0` (`NULL` ending `argv`)
   - `32(%rsp)`: ptr to `"PATH=/bin"` (`envp[0]`)
   - `40(%rsp)`: `0` (`NULL` ending `envp`)
   - `48(%rsp)`: `Elf64_auxv_t[0].a_type` (beginning of Auxiliary Vector).

---

## Day 02 Solutions (`day02_types_twos_comp_paper.md`)

1. **Data Models (`char / short / int / long / long long / ptr`)**:
   - **ILP32**: `1 / 2 / 4 / 4 / 8 / 4`
   - **LP64**:  `1 / 2 / 4 / 8 / 8 / 8`
   - **LLP64**: `1 / 2 / 4 / 4 / 8 / 8`

2. **`0xDEADBEEFCAFEBABE` at `0x2000..0x2007`**:
   - **Little-Endian**: `BE BA FE CA EF BE AD DE`
   - **Big-Endian**:    `DE AD BE EF CA FE BA BE`

3. **`char c = getchar()` Cross-ISA Failure**:
   - **x86-64 (`char` signed)**: Valid input byte `0xFF` (`255`) truncates to `char` `-1`, comparing equal to `EOF` (`-1`) and **prematurely terminating** on binary data!
   - **AArch64 / RISC-V (`char` unsigned)**: `EOF` (`-1`) converts to `255` (`0xFF`), which integer-promotes to `+255 != -1`, causing an **infinite loop**!

4. **8-Bit Two's Complement**:
   - `+5 = 00000101`, `-5 = 11111011`, `+17 = 00010001`, `-17 = 11101111`, `+127 = 01111111`, `-128 = 10000000`.

5. **32-Bit Hex Decodes (`unsigned` / `signed`)**:
   - `0x00000000`: `0` / `0`
   - `0x00000001`: `1` / `1`
   - `0x7FFFFFFF`: `2147483647` / `+2147483647`
   - `0x80000000`: `2147483648` / `-2147483648`
   - `0xFFFFFFFF`: `4294967295` / `-1`
   - `0xFFFFFFFE`: `4294967294` / `-2`

6. **8-Bit Adder Flags (`Sum8`, `CF`, `OF`, `ZF`, `SF`)**:
   - `00000101 + 11111011` $\rightarrow$ `00000000`, `CF=1`, `OF=0`, `ZF=1`, `SF=0` (`5 + (-5) = 0`; unsigned `5 + 251 = 256` wraps).
   - `01111111 + 00000001` $\rightarrow$ `10000000`, `CF=0`, `OF=1`, `ZF=0`, `SF=1` (signed `+127 + 1` overflows!; unsigned `127 + 1 = 128` valid).
   - `11111111 + 00000001` $\rightarrow$ `00000000`, `CF=1`, `OF=0`, `ZF=1`, `SF=0` (`-1 + 1 = 0`; unsigned `255 + 1` wraps).
   - `10000000 + 11111111` $\rightarrow$ `01111111`, `CF=1`, `OF=1`, `ZF=0`, `SF=0` (signed `-128 + (-1)` underflows; unsigned `128 + 255 = 383` wraps).

7. **Safe `INT32_MIN` Magnitude**:
   - `x = -2147483648` $\implies x + 1 = -2147483647$, negation `-(x + 1) = +2147483647 = INT32_MAX` (fits in `int32_t`!), cast to `uint32_t` gives `2147483647U`, `+ 1U` gives `2147483648U` (`0x80000000U`). Zero signed overflow!

---

## Day 03 Solutions (`day03_ieee754_ast_paper.md`)

1. **Binary32 Decodes**:
   - `0x40000000`: $s=0, E=128, e=1, 1.0_2 \times 2^1 = \mathbf{2.0}$
   - `0x40200000`: $s=0, E=128, e=1, 1.25 \times 2^1 = \mathbf{2.5}$
   - `0xC0C00000`: $s=1, E=129, e=2, -1.5 \times 2^2 = \mathbf{-6.0}$
   - `0x3FC00000`: $s=0, E=127, e=0, 1.5 \times 2^0 = \mathbf{1.5}$
   - `0x00000001`: Subnormal $2^{-126} \times 2^{-23} = \mathbf{2^{-149}}$

2. **Binary64 `0x3FF8000000000000`**: $s=0, E=1023, e=0, 1.5 \times 2^0 = \mathbf{1.5}$.
3. **$0.1_{10}$ & ULP**: $0.1_{10} = 0.0\overline{0011}_2$. At $2^{24}$, $\text{ULP} = 2^{24-23} = 2.0$. `16777216 + 1` is halfway between `16777216` (LSB `0`, even) and `16777218` (LSB `1` at unit-2 bit, odd!), so round-ties-to-even rounds to `16777216`; whereas `16777218 + 1` is halfway between `16777218` (odd mantissa LSB) and `16777220` (even mantissa LSB), rounding up to `16777220`!
4. **AST & Values (1–14)**:
   1. `2 + (3 * 4) = 14` | 2. `(20 - 5) - 3 = 12` | 3. `(20 / 5) * 2 = 8` | 4. `2 << (1 + 2) = 16` | 5. `6 & (1 == 0) = 0` | 6. `1 || (0 && 0) = 1` | 7. `(3 < 2) < 1 = 0 < 1 = 1` | 8. `(10 < 20) == (30 > 20) = 1 == 1 = 1` | 9. `c = (getchar() != EOF)` | 10. `a ? b : (c ? d : e)` | 11. `a = (b += (c = 4))` $\rightarrow$ `c=4, b=6, a=6` | 12. `x = 3` vs `(x = 1), 2, 3` (`x = 1`) | 13. `*(p++)` vs `(*p)++` | 14. `0x7FFFFFFFU` vs `-1`.
5. **Sequencing (15–20)**:
   - 15: **Defined** (`(p++ && ++q) || r++`: `p=2, q=1, r=-1, val=1`, sum = **`3`**).
   - 16 (`i = i++`), 17 (`i++ + i++`), 18 (`a[i] = i++`), 19 (`f(i++, i++)`): **Undefined Behavior** (unsequenced modifications / value computations, C99 §6.5p2).
   - 20 (`f() + g()`): **Unspecified Order** (either `"AB"` or `"BA"`—function calls never interleave, and a sequence point occurs upon entering/exiting each function, so no UB if they touch no shared unsequenced scalar).

---

## Day 04 Solutions (`day04_uac_div_gdb_paper.md`)

| # | Common UAC Type | Result | # | Common UAC Type | Result |
|---:|:---|:---|---:|:---|:---|
| 1 | `unsigned int` (cmp yields `int`) | `0` | 11 | `int` | `2` |
| 2 | `unsigned long` (cmp yields `int`) | `0` | 12 | `double` (cast after int div!) | `2.0` |
| 3 | `long` (LP64!) | `1` | 13 | `double` | `2.5` |
| 4 | `unsigned long` (ILP32 / Win64!) | `0` | 14 | `int` | `-2` |
| 5 | `int` | `260` | 15 | `int` | `-1` |
| 6 | `int` | `-1` | 16 | `int` | `+1` |
| 7 | `int` (`~0xFF == -256`) | `0` | 17 | `int` (impl-defined arith shift) | `-4` |
| 8 | `size_t` (`unsigned long` wrap!) | `1` | 18 | `int` (`240 >> 2`) | `60` |
| 9 | `int` (`4 - 5 > 0`) | `0` | 19 | `unsigned int` (`UINT_MAX + 1U`) | `0U` |
| 10 | `unsigned int` | `1` | 20 | `unsigned int` (`0xFFFFFFF6U / 2U`) | `2147483643U` |

- **Signed Division Bias**: `(-7) >>a 2 == -2` (floors toward $-\infty$), whereas C99 `-7 / 4 == -1` (truncates toward $0$). Adding $2^2 - 1 = 3$ when $x < 0$ maps `(-7 + 3) >> 2 = -1` and `(-8 + 3) >> 2 = (-5) >> 2 = -2`!

---

## Day 05 Solutions (`day05_bitwise_isa_paper.md`)

- **Part A**: `x & (x - 1)` clears lowest 1-bit (`blsr`); `x ^ (x - 1)` sets trailing 1s up to lowest 1-bit (`blsmsk`); `x & (~x + 1U)` isolates lowest 1-bit (`blsi`). Power-of-two: `(x != 0U) && ((x & (x - 1U)) == 0U)`.
- **Part B**:
  1. `1 << 31` $\rightarrow$ **UB in C99** (`1 * 2^31 > INT_MAX`, §6.5.7p4)
  2. `1U << 31` $\rightarrow$ **Defined** (`0x80000000U`)
  3. `1U << 32` $\rightarrow$ **UB** (count $\ge$ width 32)
  4. `1 << 40ULL` $\rightarrow$ **UB** (LHS is `int` 32b; RHS type does NOT promote LHS in shifts!)
  5. `UINT64_C(1) << 40` $\rightarrow$ **Defined**
  6. `(-1) << 1` $\rightarrow$ **UB** (left-shifting negative value, §6.5.7p4)
  7. `(-8) >> 1` $\rightarrow$ **Implementation-Defined** (`-4` on x86-64/ARM64/RV64)
  8. `(x >> r) | (x << (32U - r))` at `r == 0` $\rightarrow$ **UB** (`x << 32U`!)
  9. `(x >> (r & 31U)) | (x << ((-r) & 31U))` at `r == 0` $\rightarrow$ **Defined** (`-0U & 31U == 0U`).

---

## Day 06 & Day 07 Solutions (`day06_capstone_rift_paper.md`)

- **Part A (Telemetry)**:
  - `(version=5, flags=0x1A, length=1025 [0x401], sequence=4095 [0xFFF])` $\rightarrow$ `(5 << 29) | (0x1A << 24) | (0x401 << 12) | 0xFFF =` **`0xBA401FFF`**.
  - Little-endian bytes: **`ff 1f 40 ba`**.

- **Part B.1 (Reflected CRC32 of `'A'` = `0x41`)**:
  - `crc_0` = `0xFFFFFFFF ^ 0x41` = **`0xFFFFFFBE`**
  - Bit 0 (`LSB=0`): `0x7FFFFFDF`
  - Bit 1 (`LSB=1`): `0xD2477CCF`
  - Bit 2 (`LSB=1`): `0x849B3D47`
  - Bit 3 (`LSB=1`): `0xAFF51D83`
  - Bit 4 (`LSB=1`): `0xBA420DE1`
  - Bit 5 (`LSB=1`): `0xB09985D0`
  - Bit 6 (`LSB=0`): `0x584CC2E8`
  - Bit 7 (`LSB=0`): `0x2C266174`
  - Final XOR (`^ 0xFFFFFFFF`): **`0xD3D99E8B`**

- **Part B.2 (RIFT PUT `"cat"` $\rightarrow$ `"blue"`, `seq = 1`, `39` bytes)**:
  - `payload_crc32` = `0x57BA065E`, `record_crc32` = `0xB3AD4DD9`.
  - Complete 39-byte little-endian hex dump:
    `27 00 00 00  01  00 00 00  01 00 00 00 00 00 00 00  03 00 00 00  04 00 00 00  5e 06 ba 57  d9 4d ad b3  63 61 74  62 6c 75 65`

- **Part B.3 (Adversarial Overflow)**:
  - Naive 32-bit `32U + 0xFFFFFFF0U + 0x20U` wraps mod $2^{32}$ to **`0x00000030` (`48` bytes)**! Allocating `48` bytes and reading `key_len` (`4 GiB`) causes catastrophic heap buffer overflow.
