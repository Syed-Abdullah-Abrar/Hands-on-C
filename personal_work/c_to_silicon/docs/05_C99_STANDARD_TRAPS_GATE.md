# 05 — ISO C99 Mechanical Rules, Standards Delta & GATE CSE Trap Playbook

This manual establishes the exact ISO/IEC 9899:1999 (`-std=c99`) rules governing types, promotions, expressions, sequence points, and aliasing—separating portable C99 guarantees from C17/C23 changes and GATE CSE traps.

---

## 1. Standards Evolution Ledger (Reconciling All Notes)

| Language Rule | ANSI C89 / K&R2 | **ISO C99 (`-std=c99` Baseline)** | ISO C11 / C17 | ISO C23 |
| :--- | :--- | :--- | :--- | :--- |
| **Signed Int Encodings** | 3 allowed | Sign-magnitude, 1's comp, or 2's comp (`§6.2.6.2`); **`intN_t` must be 2's comp (`§7.18.1.1`)** | Same as C99 | **Strictly 2's complement** |
| **Negative `/` & `%`** | Impl-defined rounding | **Truncates toward zero (`§6.5.5`)**: `-7/3 == -2`, `-7%3 == -1` | Truncates toward zero | Truncates toward zero |
| **Empty Prototype `int f();`** | Unspecified params | **Unspecified params** (use `int f(void);` + `-Wstrict-prototypes`) | Unspecified params (obsolescent) | Means `(void)` (0 params) |
| **Compile-Time Assert** | Negative array typedef | `typedef char chk[(cond)?1:-1];` | `_Static_assert(c, "m")` | `static_assert(c)` |
| **Sequencing Model** | Sequence points | **Sequence points (`§5.1.2.3`, Annex C)** | *Sequenced-before* relation | *Sequenced-before* relation |
| **Left Shift `1 << 31` (`32b int`)** | UB | **Undefined Behavior (`§6.5.7p4`)** (`1 * 2^31 > INT_MAX`) | **Undefined Behavior** | Defined on 2's comp |
| **Type Punning via `union`** | Unspecified | **Permitted (`§6.5.2.3` footnote 82)**; `memcpy` & `unsigned char*` also 100% portable | Permitted | Permitted |

---

## 2. The Four-Way Behavior Taxonomy (`ISO C99 §3.4`)

1. **Strictly Defined**: Identical result required on every conforming implementation (`1U + UINT_MAX == 0U`, `sizeof(char) == 1`, `-7 % 3 == -1`, `&&` left-to-right short-circuit).
2. **Implementation-Defined (`§3.4.1`)**: Implementation must choose and document (`CHAR_BIT == 8`, signedness of plain `char`, `sizeof(int) == 4`, arithmetic right-shift `(-16) >> 2 == -4` on GCC x86-64/ARM64/RV64).
3. **Unspecified (`§3.4.4`)**: Valid C with $\ge 2$ legal outcomes; compiler need not document or be consistent (`f(g(), h())`—either `g()` or `h()` runs first!).
4. **Undefined Behavior — UB (`§3.4.3`)**: Zero requirements. **Optimizer Axiom**: `cc1` assumes UB is unreachable across all valid inputs (`INT_MAX + 1`, `x << 32` on 32-bit `x`, `INT_MIN / -1`, `INT_MIN % -1`, `i = i++`, null/out-of-bounds dereference, strict-aliasing violation).

---

## 3. Deterministic Algorithm for Promotions & Usual Arithmetic Conversions (`§6.3.1`)

Never guess the type of `a OP b`. Execute this 4-step mechanical state machine:

### Step 1: Integer Promotions (`§6.3.1.1`) — Applied to Unary `+`, `-`, `~`, Both Shift Operands, & Before UAC!
Every integer type with conversion rank **strictly less than `int`** (`_Bool`, `char`, `signed char`, `unsigned char`, `short`, `unsigned short`) promotes to:
- **`int`**, if `int` can represent **all** values of the original type (true for all 8-bit and 16-bit signed *and* unsigned types when `int` is 32-bit!);
- otherwise **`unsigned int`**.
> **Trap Consequence 1**: `uint8_t a = 250, b = 10;` $\rightarrow$ `a + b` promotes **both** to `int` and evaluates to `int` `260` (no 8-bit wrap!).  
> **Trap Consequence 2**: `uint8_t mask = 0xFF; ~mask` promotes `mask` to `int` `0x000000FF`, so `~mask` is `int` `-256` (`0xFFFFFF00`), **not** `0`!

### Step 2: Floating-Point Check (`§6.3.1.8`)
If either operand is `long double` $\rightarrow$ convert other to `long double`; else `double` $\rightarrow$ `double`; else `float` $\rightarrow$ `float`.

### Step 3: Integer Usual Arithmetic Conversions (After Both Operands Have Undergone Step 1!)
Let $T_1, T_2$ be the promoted integer types (so both have rank $\ge \text{rank}(\text{int})$):
1. **Same type?** Done.
2. **Same signedness** (both signed or both unsigned)? Convert lower-rank operand to the higher-rank operand's type.
3. **Unsigned operand has rank $\ge$ Signed operand's rank?** Convert the signed operand to the **unsigned operand's type** modulo $2^w$!
   - Example: `int (-1) < unsigned int (1U)` $\rightarrow$ equal rank $\rightarrow$ `-1` converts to `UINT_MAX` (`4294967295U < 1U`) $\rightarrow$ **`0` (false)**!
4. **Signed operand has strictly higher rank than Unsigned operand**:
   - **4a.** Can the signed type represent **all** values of the unsigned type? If **YES**, convert unsigned to the **signed type**!
     - Example on **LP64 Linux** (`long` is 64-bit, `unsigned int` is 32-bit): `(long)-1 < (unsigned int)1` $\rightarrow$ `long` covers `[0, 2^32 - 1]` $\rightarrow$ `1U` converts to `1L` $\rightarrow$ `-1L < 1L` $\rightarrow$ **`1` (true)**!
   - **4b.** Otherwise (e.g., **ILP32 or Win64 LLP64** where `long` is 32-bit and `unsigned int` is 32-bit!), **both** operands convert to the **unsigned counterpart of the signed operand's type** (`unsigned long`) $\rightarrow$ **`0` (false)**!

> **Note on Shifts (`x << y`, `x >> y`, `§6.5.7`):** Shifts do **NOT** perform Usual Arithmetic Conversions between `x` and `y`! Each operand undergoes Step 1 (Integer Promotion) independently, and the **type of `x << y` is solely the promoted type of `x`**! Thus `1 << 40ULL` still shifts a 32-bit `int` `1` by `40` $\rightarrow$ **Undefined Behavior**! Write `UINT64_C(1) << 40`.

---

## 4. Precedence vs. Associativity vs. Sequence Points (`§6.5`)

### 4.1 The 5 Highest-Frequency Precedence Traps (`man 7 operator`)
1. **Postfix binds tighter than Unary**: `*p++` parses as `*(p++)`, **not** `(*p)++`.
2. **Arithmetic (`+`, `-`) binds tighter than Shifts (`<<`, `>>`)**: `1 << 2 + 3` parses as `1 << (2 + 3)` = `32`, **not** `(1 << 2) + 3` = `7`!
3. **Relational (`<, <=, >, >=`) binds tighter than Equality (`==, !=`)**: `u < v == w > v` parses as `(u < v) == (w > v)`. Also `3 < 2 < 1` parses left-to-right as `(3 < 2) < 1` $\rightarrow$ `0 < 1` $\rightarrow$ **`1` (true)**!
4. **Equality (`==`, `!=`) & Relational bind tighter than Bitwise (`&`, `^`, `|`)**: `x & 1 == 0` parses as `x & (1 == 0)` $\rightarrow$ `0`! **Always** parenthesize `(x & 1) == 0`.
5. **Logical AND (`&&`) binds tighter than Logical OR (`||`), and Inequality (`!=`) binds tighter than Assignment (`=`)**:
   - `p++ && ++q || r++` parses as `(p++ && ++q) || r++`.
   - `while (c = getchar() != EOF)` parses as `c = (getchar() != EOF)` (`0` or `1`).

### 4.2 Precedence $\neq$ Order of Evaluation!
In `int z = f() + g() * h();`:
- **Precedence** dictates the AST: `+(f(), *(g(), h()))` (the return values of `g()` and `h()` are multiplied before adding `f()`'s return value).
- **Order of Evaluation** dictates *when* `f()`, `g()`, and `h()` execute at runtime: ISO C99 leaves operand evaluation order **Unspecified**—the compiler may legally call `f()`, then `h()`, then `g()`, in any permutation!
- **Sequence Points in Expressions (ISO C99 Annex C)**: Only four binary/ternary expression operators introduce a sequence point guaranteeing LHS side effects complete before RHS begins:
  1. Logical AND **`e1 && e2`** (if `e1 != 0`)
  2. Logical OR **`e1 || e2`** (if `e1 == 0`)
  3. Conditional **`e1 ? e2 : e3`** (between `e1` and whichever of `e2`/`e3` is chosen)
  4. Comma **operator** **`e1 , e2`** *(WARNING: commas separating function arguments `f(a, b)` are punctuators, **not** the comma operator, and have **no** sequence point between `a` and `b`!)*

---

## 5. Strict Aliasing & Legal Byte Inspection (`ISO C99 §6.5p7`)

Writing `float f = 1.5f; uint32_t bits = *(uint32_t *)&f;` violates **Strict Aliasing (`§6.5p7`)** and is **Undefined Behavior** (at `-O2`, `-fstrict-aliasing` assumes a `uint32_t *` and a `float *` cannot point to the same address and reorders stores past loads!).

**The Three Legal Ways in ISO C99:**
1. **`memcpy(&bits, &f, sizeof bits)`**: 100% portable ISO C99; both GCC and Clang optimize `4-byte` / `8-byte` `memcpy` to a **single register move** (`movd %xmm0, %eax`) with zero function call!
2. **Character-pointer byte inspection (`const unsigned char *p = (const unsigned char *)&f`)**: C99 §6.5p7 explicitly permits character types to inspect any object's byte representation.
3. **`union { float f; uint32_t u; }` type-punning**: Permitted in ISO C99 (§6.5.2.3 footnote 82, TC3). *(Note: remains UB in ISO C++, so `memcpy` is universally preferred across C99 and C++).*
