# Module 01: Foundations, Types, Operators & Expressions

---

## Authoritative References
- Brian W. Kernighan & Dennis M. Ritchie, *The C Programming Language* (2nd Edition - ANSI C):
  - Chapter 1: A Tutorial Introduction (§1.1–§1.4)
  - Chapter 2: Types, Operators and Expressions (§2.1–§2.12)
- ISO/IEC 9899:1999 (C99 Standard Specification):
  - §6.2.5 Types
  - §6.2.6 Representations of types
  - §6.3 Conversions
  - §6.5 Expressions

---

## 1. First-Principles Theory & Memory Layout

### 1.1 Integral Data Types & Two's Complement Representation

In ISO C99, signed integers on modern computing platforms are encoded using Two's Complement notation. For a signed integer of width $w$ bits, the most significant bit (MSB, at index $w-1$) is the sign bit with negative weight $-2^{w-1}$. Every remaining bit $i \in [0, w-2]$ contributes a positive weight $2^i$:

$$\text{Value}(B) = -b_{w-1} 2^{w-1} + \sum_{i=0}^{w-2} b_i 2^i$$

```
  32-bit Signed Integer Memory Layout (Two's Complement):
   Bit:   31  30  29  28  ...   3   2   1   0
        +---+---+---+---+-----+---+---+---+---+
        |MSB|   |   |   | ... |   |   |   |LSB|
        +---+---+---+---+-----+---+---+---+---+
        Weight:
        -2^31 +2^30 +2^29 ...  +2^3 +2^2 +2^1 +2^0

   Value Ranges for w = 32:
     INT_MIN: -2,147,483,648  (Bit pattern: 0x80000000 -> 10000000...00000000b)
     INT_MAX: +2,147,483,647  (Bit pattern: 0x7FFFFFFF -> 01111111...11111111b)
     -1:      -1              (Bit pattern: 0xFFFFFFFF -> 11111111...11111111b)
      0:       0              (Bit pattern: 0x00000000 -> 00000000...00000000b)
```

**Asymmetry of Two's Complement**:
Notice that $| \text{INT\_MIN} | = \text{INT\_MAX} + 1$. Consequently, attempting to evaluate `-INT_MIN` in signed 32-bit arithmetic results in integer overflow, which is **Undefined Behavior** in ISO C99 (§6.5).

---

### 1.2 Endianness: Little-Endian vs Big-Endian

Memory is a contiguous sequence of byte addresses. When a multi-byte primitive (e.g., a 4-byte `uint32_t`) is stored in memory, the architectural byte ordering determines how significant bytes map to addresses:
- **Little-Endian (x86_64 System V AMD64)**: The least significant byte (LSB) is stored at the lowest numerical address.
- **Big-Endian (Network Byte Order / RISC)**: The most significant byte (MSB) is stored at the lowest numerical address.

```
 Storing 32-bit Hex Word 0x12345678 at base address 0x1000:

 Little-Endian Layout (x86_64 Architecture):
   Address:   0x1000       0x1001       0x1002       0x1003
            +------------+------------+------------+------------+
   Content: |    0x78    |    0x56    |    0x34    |    0x12    |
            +------------+------------+------------+------------+
                 LSB                                     MSB

 Big-Endian Layout (Network Protocol / RISC):
   Address:   0x1000       0x1001       0x1002       0x1003
            +------------+------------+------------+------------+
   Content: |    0x12    |    0x34    |    0x56    |    0x78    |
            +------------+------------+------------+------------+
                 MSB                                     LSB
```

Inspection via pointer aliasing:
```c
uint32_t val = 0x12345678;
uint8_t *byte_ptr = (uint8_t *)&val;
/* On x86_64: byte_ptr[0] == 0x78, byte_ptr[1] == 0x56 */
```

---

### 1.3 IEEE 754 Floating-Point Format (Single Precision)

In ISO C99, `float` types correspond to IEEE 754 single-precision (32-bit) binary representations:

$$\text{Value} = (-1)^s \times 2^{e - 127} \times (1.m)$$

```
 Single Precision (float): 32 bits total
  31    30        23 22                                 0
 +----+-------------+-----------------------------------+
 | s  |  exponent e |             fraction m            |
 +----+-------------+-----------------------------------+
  1b       8b                        23b

 Field Definitions:
   - Sign bit (s): 0 for positive, 1 for negative.
   - Biased Exponent (e): 8 bits with bias = 127.
     * e = 255 and m != 0: NaN (Not-a-Number).
     * e = 255 and m == 0: Infinity (+/- Inf).
     * 0 < e < 255: Normalized number.
     * e = 0 and m != 0: Denormalized / Subnormal number.
     * e = 0 and m == 0: Zero (+0.0 or -0.0).
   - Significand / Mantissa (m): 23 fractional bits. Implicit leading 1.
```

---

### 1.4 Usual Arithmetic Conversions & Integer Promotions

When operators evaluate operands of differing primitive types, ISO C99 applies two conversion stages:

1. **Integer Promotions (C99 §6.3.1.1)**:
   Every integer type with conversion rank less than `int` (`char`, `signed char`, `unsigned char`, `short`, `unsigned short`, bitfields) is promoted to `int` if `int` can represent all values of the source type; otherwise, it is promoted to `unsigned int`.

2. **Usual Arithmetic Conversions Hierarchy (C99 §6.3.1.8)**:
```
 Lowest Rank:
   char, signed char, unsigned char, short, unsigned short
             |
             v  [Integer Promotion]
            int
             |
             v
       unsigned int
             |
             v
            long
             |
             v
       unsigned long
             |
             v
         long long
             |
             v
    unsigned long long
             |
             v
           float
             |
             v
           double
             |
             v
 Highest Rank:
        long double
```

**Crucial Conversion Invariant**:
If one operand is `signed int` and the other is `unsigned int`, the signed operand is converted to `unsigned int`. A negative signed integer converts into a very large unsigned integer, altering comparison outcomes.

---

## 2. K&R Idiomatic Code Analysis

### Snippet 1: The Canonical Character Copy Loop (K&R §1.5.1)

```c
int c;
while ((c = getchar()) != EOF) {
    putchar(c);
}
```

#### Line-by-Line Execution Analysis:
1. `int c;`:
   `c` is explicitly declared as `int`, not `char`. `getchar()` returns an `int` because it must return every valid character representation ($0 \dots 255$ for `unsigned char`) plus the out-of-band sentinel value `EOF` (defined in `<stdio.h>` as a negative integer, typically `-1`). If `c` were declared `char` on an architecture where `char` is unsigned, `c` could never evaluate to `-1`, causing an infinite loop.
2. `(c = getchar()) != EOF`:
   - Assignment operator `=` has precedence 14.
   - Inequality operator `!=` has precedence 7.
   - Due to the higher precedence of `!=`, omitting the inner parentheses as `c = getchar() != EOF` parses as `c = (getchar() != EOF)`. This assigns `0` or `1` to `c`, destroying the character stream.
3. The assignment expression `(c = getchar())` yields the value assigned to `c`. The while loop tests whether that value differs from `EOF`.

---

### Snippet 2: Brian Kernighan's Bit-Counting Algorithm (K&R §2.9)

```c
int bitcount(unsigned x) {
    int b;
    for (b = 0; x != 0; x &= (x - 1))
        b++;
    return b;
}
```

#### Line-by-Line Execution Analysis:
1. **Mathematical Invariant**: In Two's complement representation, subtracting $1$ from any non-zero binary number `x` flips the least significant set bit (rightmost 1-bit) to $0$ and turns all trailing $0$-bits to $1$.
2. **Bitwise Masking**: Evaluating `x & (x - 1)` performs a bitwise AND between the original value and the decremented value. The least significant 1-bit becomes $0$ while all higher-order bits remain unchanged.
3. **Complexity Advantage**: Naive bit counting shifts through every bit position, taking $O(w)$ iterations (32 iterations for a 32-bit integer). Kernighan's algorithm iterates exactly $k$ times, where $k$ is the number of 1-bits in `x`.

#### Step-by-Step Trace for `x = 12` (`0b1100`):
- **Initialization**: `b = 0`, `x = 12` (`0b1100`).
- **Iteration 1**:
  - `x != 0` is true ($12 \neq 0$).
  - `x - 1` = $11$ (`0b1011`).
  - `x = x & (x - 1)` = `0b1100 & 0b1011` = `0b1000` ($8$).
  - `b` increments to `1`.
- **Iteration 2**:
  - `x != 0` is true ($8 \neq 0$).
  - `x - 1` = $7$ (`0b0111`).
  - `x = x & (x - 1)` = `0b1000 & 0b0111` = `0b0000` ($0$).
  - `b` increments to `2`.
- **Termination**:
  - `x != 0` evaluates to false ($0 \neq 0$ is false).
  - Loop terminates; function returns `b = 2`.

---

## 3. Compiler & Assembly View

Consider evaluating arithmetic, masking, and sign-extended shifts:

```c
int evaluate(int a, short b) {
    return (a & 0xFF) + (b >> 2);
}
```

### x86_64 Assembly Translation (`gcc -std=c99 -O1 -S`):

```assembly
evaluate:
    # Calling Convention: a in %edi (32-bit), b in %si (16-bit)
    movswl  %si, %edx           # Sign-extend 16-bit b to 32-bit register %edx
    sarl    $2, %edx            # Arithmetic shift right by 2 (preserves sign bit)
    movzbl  %dil, %eax          # Zero-extend lowest 8 bits of a (%dil) into %eax (a & 0xFF)
    addl    %edx, %eax          # Add shifted b to masked a
    ret                         # Return result in %eax
```

### Key Assembly Mechanics:
- `movswl`: Moves a signed 16-bit word to a signed 32-bit long with sign extension. If `b = -8` (`0xFFF8`), `%edx` becomes `0xFFFFFFF8`.
- `sarl`: Shift Arithmetic Right. Injects copies of the sign bit into the vacated high-order bit positions, maintaining negative values.
- `shrl`: Shift Logical Right (used for unsigned primitives). Injects zero bits into vacated positions.
- `movzbl`: Move zero-extended byte to long. Performs bitwise `& 0xFF` in a single clock cycle without requiring a separate `and` instruction.
- System V AMD64 ABI: First 6 integer/pointer arguments arrive in `%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9`. Return values depart in `%rax`.

---

## 4. The GATE Trap Playbook

### Trap 1.1: Precedence of Relational/Equality Operators over Assignment
```c
int c;
while (c = getchar() != EOF) {
    putchar(c);
}
```
- **Observed Behavior**: The program outputs non-printable characters or ASCII 1 for every character read, followed by terminating on EOF.
- **Root Cause**: Operator precedence of `!=` (level 7) is strictly higher than assignment `=` (level 14).
- **Execution Trace**: `getchar() != EOF` evaluates first to boolean `1` (true) or `0` (false). `c` receives this `1` or `0`.
- **Remediation**: Force assignment priority using explicit parentheses: `while ((c = getchar()) != EOF)`.

---

### Trap 1.2: Signed vs Unsigned Usual Arithmetic Conversion Trap
```c
int a = -5;
unsigned int b = 2;
if (a + b > 0) {
    printf("Positive\n");
} else {
    printf("Negative\n");
}
```
- **Observed Behavior**: Prints `Positive`.
- **Root Cause**: Under ISO C99 §6.3.1.8, mixing `signed int` and `unsigned int` promotes the signed operand to `unsigned int`.
- **Execution Trace**:
  - `a = -5` in 32-bit Two's complement: `0xFFFFFFFB`.
  - Converted to `unsigned int`: $2^{32} - 5 = 4,294,967,291$.
  - Addition: $4,294,967,291 + 2 = 4,294,967,293$ (`0xFFFFFFFD`).
  - Comparison: $4,294,967,293 > 0$ evaluates to `1` (true).
- **Remediation**: Cast unsigned operands to signed types before arithmetic, or maintain uniform signedness.

---

### Trap 1.3: Short-Circuit Side-Effect Bypass
```c
int i = 0, j = 1;
if (i++ && ++j) {
    /* Unreachable block */
}
printf("i=%d, j=%d\n", i, j);
```
- **Observed Behavior**: Prints `i=1, j=1` (NOT `j=2`).
- **Root Cause**: ISO C99 §6.5.13 guarantees left-to-right evaluation with a sequence point after the left operand. If the left operand of `&&` evaluates to `0` (false), the right operand is bypassed entirely.
- **Execution Trace**:
  - `i++` yields current value `0` (false), then increments `i` to `1`.
  - Because LHS of `&&` is `0`, `++j` is never executed. `j` remains `1`.
- **Remediation**: Extract expressions with required side-effects outside logical conditions.

---

### Trap 1.4: Equality vs Bitwise Mask Precedence
```c
int x = 6; /* Binary 0b110 */
if (x & 1 == 0) {
    printf("Even\n");
}
```
- **Observed Behavior**: Does NOT print `Even`.
- **Root Cause**: Equality operator `==` (level 7) binds tighter than bitwise AND `&` (level 8).
- **Execution Trace**:
  - Parsed as `x & (1 == 0)`.
  - `1 == 0` evaluates to `0`.
  - Expression becomes `6 & 0`, which evaluates to `0` (false).
- **Remediation**: Explicitly parenthesize bitwise operations: `if ((x & 1) == 0)`.

---

### Trap 1.5: Integer Division and Negative Modulo in C99
```c
int q = -7 / 3;
int r = -7 % 3;
```
- **Observed Behavior**: `q == -2`, `r == -1`.
- **Root Cause**: In ANSI C (C89), integer division with negative operands had implementation-defined rounding. ISO C99 §6.5.5 strictly mandates algebraic truncation toward zero:
  $$\text{trunc}(-7 / 3) = -2$$
  The algebraic identity `(a / b) * b + (a % b) == a` must hold:
  $$(-2) \times 3 + r = -7 \implies -6 + r = -7 \implies r = -1$$

---

### Trap 1.6: Right Shift of Negative Signed Integers
```c
int8_t x = -16;
int y = x >> 2;
```
- **Observed Behavior**: On x86_64, `y` evaluates to `-4`.
- **Root Cause**: ISO C99 §6.5.7 states that right shifting a negative signed value produces **implementation-defined behavior**. Most modern processors perform an arithmetic shift, but code relying on this behavior is non-portable.
- **Remediation**: Cast to unsigned types before shifting: `((uint8_t)x) >> 2`.

---

### Trap 1.7: Multiple Unsequenced Modifications in an Expression
```c
int i = 1;
i = i++;
```
- **Observed Behavior**: Inconsistent results across compilers; clang/gcc emit undefined operation warnings.
- **Root Cause**: ISO C99 §6.5 states: "Between the previous and next sequence point an object shall have its stored value modified at most once by the evaluation of an expression." In ISO C11 §5.1.2.3, the evaluation of the side-effect and the value computation are unsequenced. This produces **Undefined Behavior**.

---

## 5. K&R Hands-On Exercises (Compilable C99)

### Exercise 1.1: Bit Manipulation Routines (K&R Ex 2-6)

**Objective**: Implement `getbits(x, p, n)` to extract $n$ bits from position $p$ (right-adjusted), and `setbits(x, p, n, y)` to replace $n$ bits of $x$ at position $p$ with the rightmost $n$ bits of $y$.

```c
#include <stdio.h>
#include <stdint.h>

/* getbits: extract n bits from position p (right-adjusted) */
unsigned getbits(unsigned x, int p, int n) {
    return (x >> (p + 1 - n)) & ~(~0U << n);
}

/* setbits: set n bits of x at position p with rightmost n bits of y */
unsigned setbits(unsigned x, int p, int n, unsigned y) {
    unsigned mask = ~(~0U << n) << (p + 1 - n);
    return (x & ~mask) | ((y & ~(~0U << n)) << (p + 1 - n));
}

int main(void) {
    unsigned x = 0xAFU; /* Binary 10101111 */
    /* Extract 3 bits at pos 4 (bits 4, 3, 2: 0b011 = 3) */
    unsigned extracted = getbits(x, 4, 3);
    printf("getbits(0xAF, 4, 3) = %u\n", extracted);

    /* Set 3 bits at pos 4 with 0b000 */
    unsigned modified = setbits(x, 4, 3, 0U);
    printf("setbits(0xAF, 4, 3, 0) = 0x%X\n", modified);
    return 0;
}
```

---

### Exercise 1.2: Two's Complement Safe Base Conversion `itob` (K&R Ex 3-5)

**Objective**: Convert integer $n$ into a base $b$ character representation, supporting bases $2 \le b \le 36$ and handling `INT_MIN` without arithmetic overflow.

```c
#include <stdio.h>
#include <string.h>
#include <limits.h>

static void reverse_str(char s[]) {
    size_t i = 0;
    size_t j = strlen(s);
    if (j == 0) return;
    j--;
    while (i < j) {
        char temp = s[i];
        s[i] = s[j];
        s[j] = temp;
        i++;
        j--;
    }
}

/* itob: convert integer n into base b string representation */
void itob(int n, char s[], int b) {
    int i = 0;
    int sign = n;
    unsigned int un;

    if (b < 2 || b > 36) {
        s[0] = '\0';
        return;
    }

    /* Safe Two's complement conversion avoiding -INT_MIN overflow */
    if (sign < 0) {
        un = (unsigned int)(-(n + 1)) + 1U;
    } else {
        un = (unsigned int)n;
    }

    do {
        unsigned int rem = un % (unsigned int)b;
        s[i++] = (char)((rem < 10) ? (rem + '0') : (rem - 10 + 'a'));
    } while ((un /= (unsigned int)b) > 0U);

    if (sign < 0) {
        s[i++] = '-';
    }
    s[i] = '\0';
    reverse_str(s);
}

int main(void) {
    char buf[64];
    itob(-255, buf, 16);
    printf("Base 16: %s\n", buf);

    itob(42, buf, 2);
    printf("Base 2:  %s\n", buf);

    itob(INT_MIN, buf, 10);
    printf("INT_MIN: %s\n", buf);
    return 0;
}
```

---

### Exercise 1.3: Endianness Detection & 32-bit Byte Swapper

**Objective**: Mechanically probe architecture byte ordering using union punning and implement an optimized bitwise 32-bit byte reversal routine.

```c
#include <stdio.h>
#include <stdint.h>

int is_little_endian(void) {
    uint16_t probe = 0x0001;
    return *((uint8_t *)&probe) == 0x01;
}

uint32_t bswap32(uint32_t val) {
    return ((val & 0x000000FFU) << 24) |
           ((val & 0x0000FF00U) << 8)  |
           ((val & 0x00FF0000U) >> 8)  |
           ((val & 0xFF000000U) >> 24);
}

int main(void) {
    printf("Host Architecture: %s\n", is_little_endian() ? "Little-Endian" : "Big-Endian");
    uint32_t original = 0x12345678U;
    uint32_t swapped = bswap32(original);
    printf("Original: 0x%08X -> Swapped: 0x%08X\n", original, swapped);
    return 0;
}
```

---

## 6. GATE CSE Mock Problem Set

### Problem 1 (NAT - 2 Marks)
**Question**: Consider the following C program:
```c
#include <stdio.h>
int main(void) {
    int a = 0xAA;
    int b = 0x55;
    int res = 0;
    for (int i = 0; i < 8; i++) {
        if ((a >> i) & 1)
            res += (b << i);
    }
    printf("%d\n", res);
    return 0;
}
```
What is the decimal integer printed to standard output?

#### Mechanical Execution Trace:
1. `a = 0xAA = 0b10101010`, `b = 0x55 = 0b01010101 = 85`.
2. The condition `(a >> i) & 1` tests if bit $i$ of `a` is $1$.
3. Bit positions of `a` with value $1$: $i \in \{1, 3, 5, 7\}$.
4. For each active bit, `b << i` is accumulated into `res`:
   - $i=1$: $85 \times 2^1 = 170$
   - $i=3$: $85 \times 2^3 = 680$
   - $i=5$: $85 \times 2^5 = 2720$
   - $i=7$: $85 \times 2^7 = 10880$
5. Total sum: $170 + 680 + 2720 + 10880 = 14450$.
6. Mathematical identity: This loop executes binary shift-and-add multiplication: $a \times b = 170 \times 85 = 14450$.

**Verified Answer**: `14450`

---

### Problem 2 (MCQ - 2 Marks)
**Question**: What is the output of the following C program executed on a 32-bit Two's complement system?
```c
#include <stdio.h>
int main(void) {
    int x = -5;
    unsigned int y = 2;
    int ans = (x + y > 0) ? 100 : 200;
    printf("%d\n", ans);
    return 0;
}
```
- (A) `200`
- (B) `100`
- (C) `Compilation error`
- (D) `Undefined behavior`

#### Mechanical Execution Trace:
1. Operator `+` has operands `x` (`int`) and `y` (`unsigned int`).
2. Usual Arithmetic Conversions (ISO C99 §6.3.1.8) promote `x` to `unsigned int`.
3. In 32-bit Two's complement representation, `-5` becomes $2^{32} - 5 = 4,294,967,291$.
4. Addition evaluates to: $4,294,967,291 + 2 = 4,294,967,293$.
5. The comparison `4294967293U > 0U` evaluates to true ($1$).
6. Ternary conditional evaluates to `100`.

**Verified Answer**: `(B) 100`

---

### Problem 3 (NAT - 2 Marks)
**Question**: Consider the following C snippet:
```c
#include <stdio.h>
int main(void) {
    int p = 1, q = 0, r = -1;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
    int val = p++ && ++q || r++;
#pragma GCC diagnostic pop
    printf("%d\n", val + p + q + r);
    return 0;
}
```
What integer value is printed to standard output?

#### Mechanical Execution Trace:
1. Operator Precedence: `&&` has precedence level 11; `||` has precedence level 12.
   The expression parses as: `(p++ && ++q) || r++`.
2. Evaluate LHS `(p++ && ++q)`:
   - `p++` yields current value `1` (true), then increments `p` to `2`.
   - Because LHS is true, RHS `++q` is evaluated: `q` increments from `0` to `1` (true).
   - `(1 && 1)` evaluates to `1` (true).
3. Evaluate `||`:
   - Since the LHS is true (`1`), short-circuit evaluation applies: RHS `r++` is completely skipped!
   - `r` remains `-1`.
   - `val` is assigned `1`.
4. Final variable states: `val = 1`, `p = 2`, `q = 1`, `r = -1`.
5. Sum: $1 + 2 + 1 + (-1) = 3$.

**Verified Answer**: `3`

---

### Problem 4 (NAT - 2 Marks)
**Question**: What is the output of the following C code on an x86_64 Linux machine?
```c
#include <stdio.h>
#include <stdint.h>
int main(void) {
    int8_t s = -16;
    int t = (s >> 2) + ((uint8_t)s >> 2);
    printf("%d\n", t);
    return 0;
}
```

#### Mechanical Execution Trace:
1. `s = -16` (8-bit representation: `0xF0`).
2. Evaluation of `s >> 2`:
   - `s` undergoes integer promotion to `int` (`-16`).
   - On x86_64, right-shifting signed `-16` performs an arithmetic shift right: $-16 / 4 = -4$.
3. Evaluation of `(uint8_t)s >> 2`:
   - `(uint8_t)s` converts `0xF0` to unsigned integer $240$.
   - Integer promotion elevates $240$ to `int` ($240$).
   - Logical right shift: $240 / 4 = 60$.
4. Sum: $t = (-4) + 60 = 56$.

**Verified Answer**: `56`

---

### Problem 5 (NAT - 2 Marks)
**Question**: Consider the program:
```c
#include <stdio.h>
int main(void) {
    int u = 10, v = 20, w = 30;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
    int z = u < v == w > v;
#pragma GCC diagnostic pop
    printf("%d\n", z);
    return 0;
}
```
What is the decimal integer printed?

#### Mechanical Execution Trace:
1. Operator Precedence: Relational operators (`<`, `>`) have level 6; equality (`==`) has level 7.
2. The expression parses as: `(u < v) == (w > v)`.
3. `u < v` $\rightarrow$ `10 < 20` evaluates to `1`.
4. `w > v` $\rightarrow$ `30 > 20` evaluates to `1`.
5. `1 == 1` evaluates to `1`.
6. `z = 1`.

**Verified Answer**: `1`
