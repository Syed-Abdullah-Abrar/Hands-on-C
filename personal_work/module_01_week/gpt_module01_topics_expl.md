<https://chatgpt.com/s/t_6affa60ec7988191ab91a82f404369f5>

# Module 01 — Foundations, Types, Operators & Expressions

We're going to treat this as a serious C programming course, not a quick review for an exam.

The objective is to understand not just what an expression produces, but **why it produces that result, what type rules govern it, how its bits are represented, what the compiler is allowed to do, and what can happen at the machine level.**

I'll use your roadmap as the syllabus:

| Part | Subject | Your GATE focus |
|---|---|---|
| 1 | Integer types and representation | 2's complement |
| 2 | Floating-point types and representation | IEEE 754 |
| 3 | Operators and expressions | Precedence and associativity |
| 4 | Type conversions | Usual arithmetic conversions |
| 5 | Bitwise operations | Bitwise manipulations |

This corresponds to the foundations and types/operators/expression material in K&R Chapter 1 §§1.1–1.4 and Chapter 2 §§2.1–2.12.

## First: the rules of our study

There is an important historical issue with K&R 2nd Edition: it describes the C language as standardized in the early 1990s. Modern C has evolved since then.

We'll use three layers throughout the module:

**Layer A — ISO C:** What the language standard guarantees. Our baseline will be C17, with important C23 changes identified.

**Layer B — Linux x86-64:** What commonly happens on your Ubuntu environment with GCC. This is our practical laboratory environment.

**Layer C — Hardware:** What the processor and hardware are doing underneath the language abstractions.

Never confuse these layers. A result that happens on your x86-64 machine is not automatically guaranteed by the C language.

### Our working environment

Unless we explicitly change it, assume:

```text
Operating system:     Linux
Architecture:         x86-64
Compiler:             GCC
ABI:                  System V AMD64
C standard:           C17
Integer representation: Two's complement
Byte size:            8 bits
int:                  32 bits
long:                 64 bits
Pointer:              64 bits
float:                IEEE 754 binary32 (typical)
double:               IEEE 754 binary64 (typical)
```

These are normal properties of a typical x86-64 Linux GCC environment, not universal requirements of ISO C.

---

# PART 1 — INTEGER TYPES AND REPRESENTATION

## 1. What is a data type, really?

Consider:

```c
int age = 25;
```

At the C language level, this says:

- Create an object named `age`.
- Its type is `int`.
- Its initial value is 25.

But what does `int` actually mean?

A data type tells the compiler how to interpret and manipulate a value.

It determines properties such as:

1. Which values can be represented.
2. Which operations are valid.
3. What conversions are performed.
4. How much storage the object occupies.
5. How the object's representation is interpreted.

For example:

```c
int x = 10;
float y = 10.0f;
```

Although both represent the mathematical number ten, they have different types and commonly different binary representations.

The integer `10` is represented as an integer value.

The floating-point `10.0f` is represented according to a floating-point encoding.

The distinction affects arithmetic, comparisons, conversions, and generated instructions.

## 2. The integer types in C

The major standard integer types are:

```c
char
signed char
unsigned char

short
unsigned short

int
unsigned int

long
unsigned long

long long
unsigned long long

_Bool
```

C also supports enumerated integer types and, in modern C, other integer-related features.

The basic signed integer types have an increasing minimum rank:

```text
signed char
    |
short
    |
int
    |
long
    |
long long
```

But be careful: **higher rank does not universally mean that every type is twice as wide as the previous type.**

The language specifies minimum ranges and relationships. The actual sizes depend on the implementation.

For example, this is typical on Linux x86-64:

| Type | Typical size | Typical range |
|---|---:|---|
| `signed char` | 1 byte | −128 to 127 |
| `unsigned char` | 1 byte | 0 to 255 |
| `short` | 2 bytes | −32,768 to 32,767 |
| `unsigned short` | 2 bytes | 0 to 65,535 |
| `int` | 4 bytes | −2,147,483,648 to 2,147,483,647 |
| `unsigned int` | 4 bytes | 0 to 4,294,967,295 |
| `long` | 8 bytes | approximately −9.22 × 10¹⁸ to +9.22 × 10¹⁸ |
| `long long` | 8 bytes | at least a 64-bit signed range |

This layout is known as the **LP64 data model**:

```text
L  -> long is 64 bits
P  -> pointer is 64 bits
64 -> int is 32 bits
```

Windows 64-bit systems commonly use LLP64 instead, where `long` remains 32 bits.

### 2.1 Check your actual machine

Create `types.c`:

```c
#include <stdio.h>
#include <limits.h>
#include <stdint.h>

int main(void)
{
    printf("CHAR_BIT       = %d\n", CHAR_BIT);

    printf("sizeof(char)   = %zu\n", sizeof(char));
    printf("sizeof(short)  = %zu\n", sizeof(short));
    printf("sizeof(int)    = %zu\n", sizeof(int));
    printf("sizeof(long)   = %zu\n", sizeof(long));
    printf("sizeof(long long) = %zu\n", sizeof(long long));
    printf("sizeof(void*)  = %zu\n", sizeof(void*));

    printf("\nInteger limits:\n");
    printf("CHAR_MIN  = %d\n", CHAR_MIN);
    printf("CHAR_MAX  = %d\n", CHAR_MAX);
    printf("INT_MIN   = %d\n", INT_MIN);
    printf("INT_MAX   = %d\n", INT_MAX);
    printf("UINT_MAX  = %u\n", UINT_MAX);
    printf("LONG_MIN  = %ld\n", LONG_MIN);
    printf("LONG_MAX  = %ld\n", LONG_MAX);

    return 0;
}
```

Compile and run:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic types.c -o types
./types
```

Important details:

- `sizeof` returns a value of type `size_t`, so `%zu` is its appropriate `printf` conversion specifier.
- `sizeof(char)` is always 1.
- A C byte is defined as the size of a `char`, not necessarily eight bits. Check `CHAR_BIT`.
- `char` is a distinct type from both `signed char` and `unsigned char`. Whether plain `char` behaves as signed or unsigned is implementation-defined.

## 3. Signed and unsigned integers

Consider:

```c
int a = -10;
unsigned int b = 10;
```

A signed integer can represent negative and nonnegative values.

An unsigned integer represents nonnegative values.

For an unsigned type with \(N\) value bits, the range is:

\[
0 \leq x \leq 2^N-1
\]

For a typical 32-bit signed integer using two's complement:

\[
-2^{31} \leq x \leq 2^{31}-1
\]

That is:

\[
-2147483648 \leq x \leq 2147483647
\]

Why does the signed range have one more negative value than positive value?

We will derive that through two's complement.

---

# 4. Two's complement representation

This is one of the most important concepts in C and computer architecture.

First, understand that computers store integer values as bit patterns.

For an 8-bit unsigned integer:

```text
00000000 = 0
00000001 = 1
00000010 = 2
00000011 = 3
...
11111111 = 255
```

Each bit has a weight:

```text
Bit:     128  64  32  16   8   4   2   1
         |    |   |   |    |   |   |   |
Value:   1    0   0   0    0   0   0   1
```

For example:

```text
00000101
```

means:

\[
4+1=5
\]

But how do we represent negative numbers?

There are several historical approaches:

1. Sign-magnitude.
2. One's complement.
3. Two's complement.

Modern general-purpose processors, including x86-64, use two's complement.

C23 also requires two's complement for signed integer representation. Earlier C standards allowed other representations. [Open Standards](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf?utm_source=chatgpt.com)

## 4.1 The central idea

For an 8-bit two's complement integer:

```text
00000000 =  0
00000001 =  1
00000010 =  2
00000101 =  5
```

Positive numbers look like ordinary binary.

Negative numbers use a different interpretation.

For an 8-bit representation, the range is:

\[
-128 \text{ to } 127
\]

The most significant bit has a negative weight.

The weights are:

```text
-128  64  32  16   8   4   2   1
```

Consider:

```text
11111101
```

Its value is:

\[
-128+64+32+16+8+4+0+1
\]

\[
=-3
\]

Therefore:

```text
11111101 = -3
```

The sign bit is not merely a separate flag. In the two's complement value interpretation, it contributes a negative power-of-two weight.

## 4.2 How do we calculate the negative representation?

A useful method:

**To represent \(-x\) in two's complement:**

1. Write the positive number in binary.
2. Invert every bit.
3. Add one.

Example: represent `-5` using 8 bits.

Step 1:

```text
+5 = 00000101
```

Step 2: invert every bit.

```text
    00000101
NOT 11111010
```

Step 3: add one.

```text
    11111010
  + 00000001
  ----------
    11111011
```

Therefore:

```text
-5 = 11111011
```

Verify using the negative-weight method:

\[
-128+64+32+16+8+0+2+1=-5
\]

Correct.

## 4.3 Why does this representation work?

This is the mathematical reason.

For an unsigned \(N\)-bit number, the bit pattern represents an integer in:

\[
0,\ldots,2^N-1
\]

For two's complement signed representation:

- If the most significant bit is zero, the value is the ordinary unsigned value.
- If the most significant bit is one, subtract \(2^N\) from the unsigned interpretation.

Example:

```text
11111011
```

As unsigned:

\[
251
\]

As signed 8-bit two's complement:

\[
251-256=-5
\]

This gives the correct interpretation.

The formula is:

\[
\boxed{\text{signed value} =
\begin{cases}
U & U < 2^{N-1}\\
U-2^N & U \geq 2^{N-1}
\end{cases}}
\]

where \(U\) is the unsigned interpretation of the bit pattern.

## 4.4 Why is the range asymmetric?

For \(N\) bits:

\[
-2^{N-1}\leq x\leq 2^{N-1}-1
\]

For 8 bits:

\[
-128\leq x\leq127
\]

There are 256 possible bit patterns.

One is zero.

That leaves:

- 127 positive values.
- 128 negative values.

The most negative value has no positive counterpart in the same type.

For example:

```text
-128 = 10000000
```

But `+128` cannot be represented by a signed 8-bit integer.

This asymmetry has important consequences for C arithmetic.

## 4.5 Why does negation use NOT plus one?

We want the additive inverse of a number.

In an \(N\)-bit system:

\[
-x \equiv 2^N-x \pmod {2^N}
\]

Bitwise NOT of \(x\) gives:

\[
\sim x = 2^N-1-x
\]

Add one:

\[
\sim x+1=2^N-x
\]

Therefore:

\[
\boxed{-x=\sim x+1}
\]

when interpreting the fixed-width two's complement bit pattern and the mathematical result is representable in the signed type.

This is the foundation of how negative numbers and subtraction work in digital hardware.

## 4.6 Why this is convenient for hardware

Consider addition:

```text
  00000101   (+5)
+ 11111011   (-5)
----------
1 00000000
```

Discard the carry beyond the 8-bit result:

```text
00000000
```

The result is zero.

The processor's integer adder can perform signed and unsigned addition using essentially the same binary addition circuitry. The interpretation of the resulting bit pattern determines whether it is signed or unsigned.

This is a major advantage of two's complement.

## 4.7 A very important C distinction: representation versus arithmetic rules

Suppose:

```c
int x = 2147483647;
x = x + 1;
```

On a typical x86-64 system, the hardware instruction would produce the bit pattern corresponding to `INT_MIN`.

But this does **not** mean the C program is guaranteed to wrap from `INT_MAX` to `INT_MIN`.

In C, signed integer overflow is undefined behavior.

That means the compiler is allowed to assume that a signed arithmetic operation does not overflow when optimizing ordinary C code.

Unsigned arithmetic is different: it uses modulo arithmetic and wraps in a defined way. [GNU Operating System](https://www.gnu.org/software/gnu-c-manual/gnu-c-manual.html?utm_source=chatgpt.com)

For a typical 32-bit unsigned integer:

\[
UINT\_MAX+1=0
\]

But:

```c
int x = INT_MAX;
x++;
```

has undefined behavior.

**Keep this distinction firmly in mind:**

```text
Two's complement:
    Describes how signed integer values are represented.

Signed overflow:
    A C language rule governing arithmetic.

A two's complement machine does not make signed overflow defined.
```

### 4.8 The INT_MIN trap

Consider:

```c
int x = INT_MIN;
int y = -x;
```

Why is this dangerous?

For a 32-bit signed integer:

```text
INT_MIN = -2147483648
```

Its positive counterpart:

```text
+2147483648
```

cannot be represented by `int`.

Therefore, negating `INT_MIN` causes signed overflow and has undefined behavior.

This is a classic exam and systems-programming trap.

## 4.9 Unsigned arithmetic: modulo arithmetic

Unsigned arithmetic behaves differently.

Consider an 8-bit unsigned integer:

```text
Maximum = 255
```

Now add one:

```text
255 + 1 = 256
```

But 256 cannot fit in eight bits.

Unsigned arithmetic therefore calculates the result modulo 256:

\[
256 \bmod 256=0
\]

So:

```text
11111111
+      1
---------
00000000
```

The result is zero.

More generally, for an unsigned type with maximum value \(M\):

\[
\text{result}=(\text{mathematical result})\bmod(M+1)
\]

For a typical 32-bit `unsigned int`:

\[
2^{32}=4294967296
\]

Therefore:

```c
unsigned int x = UINT_MAX;
x = x + 1;
```

results in zero.

This behavior is guaranteed by C, unlike signed overflow. [GNU Operating System](https://www.gnu.org/software/c-intro-and-ref/manual/html_node/Unsigned-Overflow.html?utm_source=chatgpt.com)

## 4.10 Integer conversions: representation can change without arithmetic overflow

Consider:

```c
unsigned char x = 257;
```

On an implementation with 8-bit `unsigned char`, the result is:

\[
257\bmod256=1
\]

So `x` becomes 1.

Another example:

```c
unsigned int x = -1;
```

The `-1` is converted to the unsigned type. The result is the largest value of that type:

```text
On a 32-bit unsigned int:

x = 4294967295
```

This is a defined integer conversion. It is not signed arithmetic overflow.

That distinction is essential:

```text
Signed arithmetic overflow:
    Undefined behavior.

Conversion to an unsigned integer type:
    Reduction modulo one more than the destination's maximum value.
```

For conversion of an out-of-range value to a signed integer type, the result is implementation-defined in C17. C23 has more specific rules for integer conversions. [Cppreference](https://en.cppreference.com/c/language/conversion?utm_source=chatgpt.com)

## 4.11 Object representation versus numeric value

One last distinction.

An integer object has an object representation: the bytes used to store it.

The value is the mathematical interpretation of that representation.

For example, on a typical little-endian x86-64 system:

```c
uint32_t x = 0x12345678;
```

The numeric value is:

```text
0x12345678
```

But the bytes in memory are commonly:

```text
78 56 34 12
```

Why?

Because x86-64 is little-endian: the least significant byte is stored at the lowest memory address.

This is separate from two's complement. Two's complement describes signed integer representation; endianness describes byte order in memory.

A machine can be little-endian or big-endian while using two's complement.

### Hands-on: inspect integer bytes

Create `representation.c`:

```c
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

int main(void)
{
    uint32_t x = UINT32_C(0x12345678);
    unsigned char *bytes = (unsigned char *)&x;

    printf("Value: 0x%08" PRIx32 "\n", x);
    printf("Bytes in memory: ");

    for (size_t i = 0; i < sizeof x; ++i) {
        printf("%02x ", bytes[i]);
    }

    putchar('\n');
    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic representation.c -o representation
./representation
```

On a typical x86-64 Linux machine:

```text
Value: 0x12345678
Bytes in memory: 78 56 34 12
```

This is a safe way to inspect the bytes of an object: character types are allowed to examine an object's object representation.

---

# PART 2 — IEEE 754 FLOATING-POINT REPRESENTATION

## 5. Why do we need floating-point numbers?

Integers represent whole numbers:

```text
-3, -2, -1, 0, 1, 2, 3
```

But scientific and engineering calculations need fractional values:

```text
3.14159
0.00025
-12.75
```

A fixed-width integer cannot represent all of these exactly.

We therefore use floating-point representations.

Typical C types:

```c
float
double
long double
```

On many x86-64 Linux systems:

| Type | Typical representation | Precision |
|---|---|---:|
| `float` | IEEE 754 binary32 | 24 significant binary digits |
| `double` | IEEE 754 binary64 | 53 significant binary digits |
| `long double` | Commonly x87 extended precision on GCC/x86-64 | Often 64 significant binary digits |

Be careful: `long double` is particularly implementation-dependent. Its storage size and precision vary across systems.

C does not universally require every implementation to use IEEE 754. The `<float.h>` macros describe the implementation's floating-point characteristics; implementations that advertise IEC 60559 binary floating-point support provide the corresponding guarantees. [C Std Drafts](https://cstd.eisie.net/c23?utm_source=chatgpt.com)

## 6. The IEEE 754 binary32 format

A common `float` format uses 32 bits:

```text
+----------+----------------+--------------------------+
| Sign (1) | Exponent (8)   | Fraction (23)            |
+----------+----------------+--------------------------+
    31        30 ... 23          22 .............. 0
```

There are three fields:

1. Sign bit.
2. Exponent field.
3. Fraction field, also commonly called the significand field's fraction.

For normal finite values:

\[
\boxed{(-1)^s\times(1.f)\times2^{e-127}}
\]

Here:

- \(s\) is the sign bit.
- \(e\) is the stored exponent.
- 127 is the exponent bias.
- \(1.f\) is the significand, with an implicit leading 1.

The exponent bias is 127 for binary32.

## 6.1 Sign bit

```text
0 -> positive
1 -> negative
```

For example:

```text
0 10000000 01000000000000000000000
```

has a sign bit of zero, so it is positive.

## 6.2 Exponent

The exponent field stores a biased exponent.

For binary32:

\[
\text{actual exponent}=\text{stored exponent}-127
\]

Example:

```text
Stored exponent = 10000000₂ = 128
```

Therefore:

\[
128-127=1
\]

The actual exponent is 1.

## 6.3 Fraction

The leading binary digit of a normal finite significand is always 1, so it does not need to be stored.

For example:

```text
1.010₂
```

The stored fraction is:

```text
010000...
```

The actual significand is:

\[
1+0\times2^{-1}+1\times2^{-2}
\]

\[
=1.25
\]

## 7. Decode a floating-point number by hand

Consider this 32-bit bit pattern:

```text
0 10000000 01000000000000000000000
```

Step 1: Sign.

```text
s = 0
```

Therefore, positive.

Step 2: Exponent.

```text
10000000₂ = 128
```

Subtract the bias:

\[
128-127=1
\]

Step 3: Fraction.

```text
010000...
```

The significand is:

\[
1.01_2=1.25
\]

Step 4: Combine:

\[
(+1)\times1.25\times2^1
\]

\[
=2.5
\]

Therefore:

```text
0 10000000 01000000000000000000000
```

represents:

\[
\boxed{2.5}
\]

## 8. Special floating-point values

IEEE 754 has several special cases.

For binary32:

| Exponent | Fraction | Meaning |
|---|---|---|
| All zeros | All zeros | Positive or negative zero |
| All zeros | Nonzero | Subnormal value |
| Neither all zeros nor all ones | Any | Normal finite value |
| All ones | All zeros | Positive or negative infinity |
| All ones | Nonzero | NaN |

Let's understand these.

### 8.1 Positive and negative zero

IEEE 754 supports both:

```text
+0.0
-0.0
```

They compare equal:

```c
+0.0 == -0.0
```

is true.

However, some operations can distinguish them:

```c
1.0 / +0.0
1.0 / -0.0
```

Under typical IEC 60559 behavior, these produce positive infinity and negative infinity respectively, provided the implementation's floating-point environment supports the operation as expected.

### 8.2 Subnormal numbers

Normal floating-point values use an implicit leading 1.

But this makes the smallest normal value a boundary.

Subnormal values allow a gradual transition toward zero.

For binary32:

- Normal exponent field: 1 through 254.
- Subnormal exponent field: 0.
- Subnormal significand: no implicit leading 1.

The formula is:

\[
(-1)^s\times(0.f)\times2^{1-127}
\]

Subnormal numbers have reduced precision, but they allow values smaller than the smallest positive normal value.

This is called **gradual underflow**.

### 8.3 Infinity

Infinity represents a value beyond the finite range:

```c
INFINITY
```

Typical operations include:

```text
1.0 / 0.0 -> +infinity
-1.0 / 0.0 -> -infinity
```

Again, this is under the appropriate floating-point implementation and environment.

### 8.4 NaN

NaN means **Not a Number**.

It represents an undefined or unrepresentable floating-point result in IEEE 754 arithmetic.

For example:

```text
0.0 / 0.0
```

commonly produces NaN.

A surprising property:

```c
NaN == NaN
```

is false.

Even:

```c
NaN < 100
NaN > 100
NaN == 100
```

are all false.

Use:

```c
#include <math.h>

if (isnan(x)) {
    puts("x is NaN");
}
```

Do not test NaN with `x == NAN`.

---

# 9. Why is 0.1 not exactly representable?

This is one of the most famous floating-point questions.

In decimal, `0.1` has a finite representation:

```text
0.1
```

But in binary, it repeats forever.

Let's derive it.

Multiply the fractional part by two repeatedly.

```text
0.1 × 2 = 0.2  -> bit 0
0.2 × 2 = 0.4  -> bit 0
0.4 × 2 = 0.8  -> bit 0
0.8 × 2 = 1.6  -> bit 1, retain 0.6
0.6 × 2 = 1.2  -> bit 1, retain 0.2
0.2 × 2 = 0.4  -> bit 0
...
```

The process repeats.

Therefore:

\[
0.1_{10}=0.00011001100110011\ldots_2
\]

The binary expansion never terminates.

A finite-width floating-point format must approximate it.

For binary64, the stored value of `0.1` is the closest representable binary64 value under the normal rounding mode.

This is why floating-point calculations can produce surprising results.

## 9.1 The classic experiment

Create `floating.c`:

```c
#include <stdio.h>

int main(void)
{
    double a = 0.1;
    double b = 0.2;
    double c = 0.3;

    printf("a = %.17g\n", a);
    printf("b = %.17g\n", b);
    printf("c = %.17g\n", c);

    printf("a + b = %.17g\n", a + b);

    printf("a + b == c ? %s\n",
           (a + b == c) ? "true" : "false");

    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic floating.c -o floating
./floating
```

On a typical system, you will see that:

```c
a + b == c
```

is false.

Why?

Because the two expressions involve slightly different rounded binary values.

## 9.2 Floating-point precision

Binary32 typically has 24 bits of significand precision:

\[
2^{24}=16,777,216
\]

This means that above certain magnitudes, not every consecutive integer is representable exactly.

Try:

```c
float x = 16777216.0f;

printf("%.0f\n", x);
printf("%.0f\n", x + 1.0f);
printf("%.0f\n", x + 2.0f);
```

On IEEE binary32, the output is typically:

```text
16777216
16777216
16777218
```

Why did adding 1 not change the value?

Because the next representable floating-point number is two units away at that magnitude.

The spacing between representable values changes with the exponent.

This spacing is related to **ULP**, or unit in the last place.

## 9.3 Never use floating-point equality carelessly

This is risky:

```c
if (calculated == expected) {
    /* ... */
}
```

For many numerical algorithms, use a tolerance-based comparison.

For example:

```c
#include <math.h>

int approximately_equal(double a, double b)
{
    double scale = fmax(1.0, fmax(fabs(a), fabs(b)));
    return fabs(a - b) <= 1e-12 * scale;
}
```

This is a simple relative/absolute tolerance approach. The correct tolerance depends on the problem, algorithm, units, and accumulated numerical error. It is not a universal replacement for exact comparison.

## 9.4 Floating-point types and constants

In C:

```c
3.14       // double
3.14f      // float
3.14L      // long double
```

A decimal floating constant without a suffix has type `double`.

With `f` or `F`, it has type `float`.

With `l` or `L`, it has type `long double`.

Also remember:

```c
float x = 0.1;
```

The literal `0.1` is a `double` and is converted to `float` when assigned.

Prefer:

```c
float x = 0.1f;
```

when you intend a `float` constant.

## 9.5 Inspect your floating-point implementation

Create `floatinfo.c`:

```c
#include <stdio.h>
#include <float.h>

int main(void)
{
    printf("FLT_RADIX     = %d\n", FLT_RADIX);
    printf("FLT_MANT_DIG  = %d\n", FLT_MANT_DIG);
    printf("DBL_MANT_DIG  = %d\n", DBL_MANT_DIG);
    printf("FLT_MIN       = %e\n", FLT_MIN);
    printf("FLT_MAX       = %e\n", FLT_MAX);
    printf("DBL_MIN       = %e\n", DBL_MIN);
    printf("DBL_MAX       = %e\n", DBL_MAX);

    printf("sizeof(float) = %zu\n", sizeof(float));
    printf("sizeof(double) = %zu\n", sizeof(double));

#ifdef __STDC_IEC_559__
    puts("IEC 60559 support macro is defined.");
#else
    puts("IEC 60559 support macro is not defined.");
#endif

    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic floatinfo.c -o floatinfo
./floatinfo
```

Do not conclude that IEC 60559 support is absent solely because one historical feature macro is missing. Check the compiler's documented support and relevant C23 macros as well.

---

# PART 3 — OPERATORS, PRECEDENCE, ASSOCIATIVITY, AND EVALUATION

## 10. Operators are not just symbols

Consider:

```c
int result = 2 + 3 * 4;
```

What is the answer?

It is:

\[
2+(3\times4)=14
\]

not:

\[
(2+3)\times4=20
\]

Why?

Because multiplication has higher precedence than addition.

Precedence determines how an expression is grouped when parentheses are absent.

But there is another concept: associativity.

## 10.1 Precedence table

This is the conventional C operator precedence order, from highest to lowest.

| Level | Operators | Associativity |
|---:|---|---|
| 1 | `()`, `[]`, `.`, `->`, postfix `++`, postfix `--` | Left to right |
| 2 | Prefix `++`, prefix `--`, unary `+`, unary `-`, `!`, `~`, `*`, `&`, `sizeof`, casts | Right to left |
| 3 | `*`, `/`, `%` | Left to right |
| 4 | `+`, `-` | Left to right |
| 5 | `<<`, `>>` | Left to right |
| 6 | `<`, `<=`, `>`, `>=` | Left to right |
| 7 | `==`, `!=` | Left to right |
| 8 | `&` | Left to right |
| 9 | `^` | Left to right |
| 10 | `\|` | Left to right |
| 11 | `&&` | Left to right |
| 12 | `\|\|` | Left to right |
| 13 | `?:` | Right to left |
| 14 | `=`, `+=`, `-=`, `*=`, `/=`, etc. | Right to left |
| 15 | `,` | Left to right |

The comma listed here is the **comma operator**. The comma separating function arguments or initializer elements is not the same operator.

## 10.2 Associativity

Consider:

```c
int x = 20 - 5 - 3;
```

Subtraction associates left to right.

Therefore:

```c
(20 - 5) - 3
```

\[
=15-3=12
\]

Now consider:

```c
int a, b, c;
a = b = c = 10;
```

Assignment associates right to left:

```c
a = (b = (c = 10));
```

So all three variables become 10.

### Critical warning: precedence is not evaluation order

This is one of the most misunderstood subjects in C.

Precedence and associativity tell the compiler how to parse an expression.

They do **not** generally tell the compiler in which order its operands are evaluated.

Consider:

```c
f() + g()
```

The addition groups the results of the function calls. But C does not generally require `f()` to execute before `g()`.

Both orders are possible.

This distinction becomes essential when expressions have side effects.

## 10.3 Undefined behavior from unsequenced modifications

Consider:

```c
int i = 5;
int result = i++ + i++;
```

Do not try to calculate this as if C promised left-to-right execution.

The two increments modify the same scalar object without the required sequencing between them.

This is undefined behavior.

A compiler is not required to select one of the two imaginable results.

It may optimize based on the assumption that undefined behavior does not occur.

The safe approach is:

```c
int i = 5;

int first = i++;
int second = i++;

int result = first + second;
```

Now the operations are in separate full expressions and are sequenced.

The result is:

```text
first  = 5
second = 6
result = 11
i      = 7
```

### Another example

Avoid:

```c
int i = 5;
i = i++;
```

This has unsequenced conflicting accesses to `i` in C17 and is undefined behavior.

Write the intended operation explicitly instead.

## 10.4 Short-circuit operators

Logical AND:

```c
A && B
```

If `A` evaluates to false (zero), `B` is not evaluated.

Example:

```c
int x = 0;

if (x != 0 && 100 / x > 5) {
    puts("true");
}
```

The second condition is not evaluated.

Therefore, division by zero is avoided.

Logical OR:

```c
A || B
```

If `A` evaluates to true (nonzero), `B` is not evaluated.

Example:

```c
if (x == 0 || 100 / x > 5) {
    puts("true");
}
```

Since `x == 0` is true, the division is skipped.

This is called **short-circuit evaluation**.

By contrast:

```c
A & B
```

uses the bitwise AND operator and does not provide the logical short-circuit guarantee.

This distinction matters greatly.

## 10.5 Increment and decrement

Postfix:

```c
i++
```

Produces the old value of `i`, with the increment as a side effect.

Prefix:

```c
++i
```

Increments first, then produces the new value.

Example:

```c
int i = 10;

int a = i++;
int b = ++i;
```

Step 1:

```text
i++:
    a = 10
    i = 11
```

Step 2:

```text
++i:
    i = 12
    b = 12
```

Final:

```text
i = 12
a = 10
b = 12
```

In a simple standalone statement:

```c
i++;
```

and:

```c
++i;
```

produce the same final value of `i`.

But they differ when the expression's value is used.

## 10.6 Conditional operator

The conditional operator is:

```c
condition ? expression1 : expression2
```

Example:

```c
int max = (a > b) ? a : b;
```

It evaluates the condition first and then evaluates only the selected branch.

This is the only ternary operator in C.

It is an expression, so it produces a value.

## 10.7 Compound assignment

Consider:

```c
x += y;
```

This is similar to:

```c
x = x + y;
```

But the compound assignment expression evaluates the left operand only once.

This distinction matters when the left operand has side effects, such as an indexed array expression.

---

# PART 4 — USUAL ARITHMETIC CONVERSIONS

## 11. Why does C automatically convert types?

Consider:

```c
int a = 10;
double b = 2.5;

double result = a + b;
```

How does C add an integer and a floating-point value?

It converts the integer to a suitable floating-point type, then performs the operation.

This automatic conversion process is governed by the **usual arithmetic conversions**, together with the integer promotions.

This topic is a major source of GATE questions and real-world bugs.

## 11.1 Integer promotions

Types narrower in rank than `int` undergo integer promotion in many arithmetic expressions.

For example:

```c
char a = 10;
char b = 20;

int result = a + b;
```

The operands are generally promoted to `int` before addition.

So the compiler conceptually performs:

```c
int result = (int)a + (int)b;
```

Why?

Because narrow integer types are often less convenient for arithmetic.

Promoting them to `int` gives the implementation a natural arithmetic type.

For `char`, `signed char`, `unsigned char`, `short`, `unsigned short`, and certain enumeration types:

- If `int` can represent every value of the original type, the type promotes to `int`.
- Otherwise, it promotes to `unsigned int`.

On common x86-64 Linux systems, ordinary `unsigned char` and `unsigned short` values fit in `int`, so they promote to `int`.

### Example

```c
unsigned char x = 250;
unsigned char y = 10;

int z = x + y;
```

The result is:

```text
z = 260
```

The addition occurs after integer promotion, not in an 8-bit unsigned arithmetic domain.

This is a classic misconception.

## 11.2 Usual arithmetic conversions: integer operands

After integer promotions, C chooses a common type.

A useful decision procedure for two integer operands:

**Case 1: Same type**

No further conversion is needed.

**Case 2: Same signedness**

The operand with the lower integer conversion rank is converted to the type with the higher rank.

**Case 3: Different signedness**

Apply these rules:

1. If the unsigned operand's rank is at least the signed operand's rank, convert the signed operand to the unsigned type.
2. Otherwise, if the signed type can represent every value of the unsigned type, convert the unsigned operand to the signed type.
3. Otherwise, convert both operands to the unsigned type corresponding to the signed operand's type.

This is the part that makes mixed signed/unsigned comparisons surprising.

## 11.3 The famous `-1 < 1U` example

Consider:

```c
int a = -1;
unsigned int b = 1;

printf("%d\n", a < b);
```

Many beginners expect:

```text
-1 < 1
```

Therefore:

```text
true
```

But that is not what the C type rules produce on a typical system.

The `int` operand is converted to `unsigned int`.

For a typical 32-bit unsigned integer:

```text
-1 -> 4294967295
```

Now the comparison is:

```text
4294967295 < 1
```

False.

Therefore the program prints:

```text
0
```

The lesson:

**The type conversion occurs before the comparison.**

## 11.4 A subtle example involving `long`

On a typical LP64 Linux system:

```c
long a = -1;
unsigned int b = 1;

printf("%d\n", a < b);
```

What happens?

`long` is 64-bit signed.

`unsigned int` is 32-bit unsigned.

A 64-bit signed `long` can represent every value of a 32-bit `unsigned int`.

Therefore, the unsigned operand is converted to `long`.

The comparison becomes:

```c
-1L < 1L
```

This is true.

But:

```c
long a = -1;
unsigned long b = 1;

printf("%d\n", a < b);
```

Now the operands have the same rank but different signedness.

The signed operand is converted to `unsigned long`.

Therefore, the comparison is false.

The exact sizes and conversion results depend on the implementation's integer type model, so always inspect the types and their ranges.

## 11.5 Floating-point conversions

Consider:

```c
int x = 10;
float y = 2.5f;

float result = x + y;
```

The integer is converted to `float`.

The operation is then performed in floating-point arithmetic.

For:

```c
float a = 1.5f;
double b = 2.25;

double result = a + b;
```

The `float` operand is converted to `double`.

The result has type `double`.

## 11.6 Integer division versus floating-point division

This is another extremely common trap.

```c
int a = 5;
int b = 2;

double result = a / b;
```

What happens?

Both operands are integers.

So integer division happens first:

\[
5/2=2
\]

The integer result 2 is then converted to `double`.

Therefore:

```text
result = 2.0
```

To obtain 2.5:

```c
double result = (double)a / b;
```

or:

```c
double result = 5.0 / 2.0;
```

The key is that at least one operand must be floating-point **before the division happens**.

## 11.7 Integer division and remainder

For C99 and later, integer division truncates toward zero.

Examples:

```text
 7 /  3 =  2
-7 /  3 = -2
 7 / -3 = -2
-7 / -3 =  2
```

The remainder follows the relationship:

\[
(a/b)\times b+(a\%b)=a
\]

when the quotient is representable.

Examples:

```text
 7 %  3 =  1
-7 %  3 = -1
 7 % -3 =  1
-7 % -3 = -1
```

Notice the sign of the remainder follows the dividend (the left operand) for these C rules.

Division by zero is undefined behavior.

Also, `INT_MIN / -1` is undefined if the quotient cannot be represented.

---

# PART 5 — BITWISE MANIPULATIONS

## 12. What are bitwise operators?

Bitwise operators work on the individual bits of integer operands.

They are different from logical operators.

The main operators are:

```c
&     // bitwise AND
|     // bitwise OR
^     // bitwise XOR
~     // bitwise NOT
<<    // left shift
>>    // right shift
```

These are fundamental for systems programming, networking, embedded systems, hardware registers, binary protocols, and efficient data manipulation.

## 12.1 Bitwise AND

Truth table:

| A | B | A & B |
|---:|---:|---:|
| 0 | 0 | 0 |
| 0 | 1 | 0 |
| 1 | 0 | 0 |
| 1 | 1 | 1 |

Example:

```text
  1100
& 1010
------
  1000
```

Only bit positions where both operands have a one remain one.

A practical use is testing whether a particular bit is set.

```c
unsigned int flags = 0b1010;
unsigned int mask  = 0b0010;

if (flags & mask) {
    puts("Bit is set");
}
```

For maximum portability with older C compilers, use hexadecimal or decimal constants rather than binary integer literals; `0b` literals were added in C23, though GCC supports them as an extension in some modes.

## 12.2 Bitwise OR

Truth table:

| A | B | A \| B |
|---:|---:|---:|
| 0 | 0 | 0 |
| 0 | 1 | 1 |
| 1 | 0 | 1 |
| 1 | 1 | 1 |

Example:

```text
  1100
| 1010
------
  1110
```

Use it to set a bit.

```c
flags = flags | mask;
```

Or:

```c
flags |= mask;
```

## 12.3 Bitwise XOR

Truth table:

| A | B | A ^ B |
|---:|---:|---:|
| 0 | 0 | 0 |
| 0 | 1 | 1 |
| 1 | 0 | 1 |
| 1 | 1 | 0 |

A bit becomes one if the corresponding input bits differ.

Useful identities:

\[
x\oplus0=x
\]

\[
x\oplus x=0
\]

\[
x\oplus y\oplus y=x
\]

XOR is useful for toggling bits.

```c
flags ^= mask;
```

If the masked bit was zero, it becomes one. If it was one, it becomes zero.

## 12.4 Bitwise NOT

The `~` operator inverts each bit.

```text
x:  00001111
~x: 11110000
```

Be careful: C performs integer promotions before applying `~`.

For example:

```c
unsigned char x = 0x0F;
int y = ~x;
```

On a typical system, `x` is promoted to `int` first.

For 32-bit `int`, the result is commonly:

```text
11111111 11111111 11111111 11110000
```

That is:

```text
-16
```

It is not simply the 8-bit value `0xF0`.

This is an important interaction between bitwise operations and integer promotions.

## 12.5 Left shift

Example:

```c
unsigned int x = 5;
unsigned int y = x << 1;
```

Binary:

```text
00000101
```

Shift left by one:

```text
00001010
```

The result is 10.

For unsigned values, left shifting by a valid count performs multiplication by a power of two modulo one more than the type's maximum value.

However, if the shift count is negative or greater than or equal to the width of the promoted left operand, behavior is undefined.

For signed values, the rules are more restrictive. A negative signed left operand, or a result not representable in the signed type, causes undefined behavior.

For reliable bit manipulation, prefer unsigned types. [Cigix](https://cigix.me/c23?utm_source=chatgpt.com)

## 12.6 Right shift

Example:

```c
unsigned int x = 20;
unsigned int y = x >> 2;
```

Binary:

```text
00010100
```

Shift right by two:

```text
00000101
```

The result is 5.

For unsigned values, right shift inserts zeros at the left.

For negative signed values, the result of right shift is implementation-defined.

Do not write portable code that assumes a particular negative signed right-shift behavior.

---

## 13. Practical bit manipulation patterns

For a bit position `n`, using an unsigned integer type:

### Set bit

```c
x |= (1u << n);
```

### Clear bit

```c
x &= ~(1u << n);
```

### Toggle bit

```c
x ^= (1u << n);
```

### Test bit

```c
if (x & (1u << n)) {
    /* bit is set */
}
```

The shift count must be valid for the promoted left operand. For a 32-bit `unsigned int`, `n` must be between 0 and 31.

A more robust solution for a particular width uses `<stdint.h>` and a checked shift count:

```c
#include <stdint.h>
#include <stdbool.h>

bool bit_is_set(uint32_t x, unsigned int n)
{
    if (n >= 32u) {
        return false;
    }

    return (x & (UINT32_C(1) << n)) != 0;
}
```

For a fixed-width protocol field, `uint32_t` makes the intended width explicit, assuming the implementation provides that exact-width type.

## 13.1 Extracting a bit field

Suppose a byte stores:

```text
bits 7-4: upper field
bits 3-0: lower field
```

Given:

```c
uint8_t x = 0xAB;
```

In binary:

```text
1010 1011
```

Extract upper four bits:

```c
uint8_t upper = (x >> 4) & 0x0F;
```

Result:

```text
1010 = 10
```

Extract lower four bits:

```c
uint8_t lower = x & 0x0F;
```

Result:

```text
1011 = 11
```

This is common in network protocols and hardware registers.

## 13.2 Logical versus bitwise

Compare:

```c
if (a && b)
```

and:

```c
if (a & b)
```

The first:

- Treats operands as logical truth values.
- Produces 0 or 1.
- Short-circuits.
- Does not evaluate `b` if `a` is zero.

The second:

- Performs an integer bitwise operation.
- Produces a bitwise result.
- Evaluates both operands.
- Does not short-circuit.

They are not interchangeable.

---

# PART 6 — CONSTANTS, DECLARATIONS, AND TYPE DETAILS

These are also part of your K&R material. They look basic, but they are important because literals have types before they participate in expressions.

## 14. Integer constants

Consider:

```c
10
10U
10L
10UL
10LL
10ULL
```

These are integer constants with different type-selection rules.

| Constant | Suffix | Intended type category |
|---|---|---|
| `10` | None | First suitable signed integer type |
| `10U` | `U` | Unsigned integer type |
| `10L` | `L` | Long integer type |
| `10UL` | `UL` | Unsigned long |
| `10LL` | `LL` | Long long |
| `10ULL` | `ULL` | Unsigned long long |

The exact type of an unsuffixed integer constant depends on its base and which standard integer types can represent its value.

For decimal constants, the candidate sequence differs from that for octal and hexadecimal constants. This matters for large constants.

For example:

```c
int x = 10;
unsigned int y = 10U;
long z = 10L;
```

The suffix influences the type of the literal itself, not just the destination variable.

This can change the type of a larger expression.

## 15. Integer bases

C supports three common integer constant bases:

**Decimal:**

```c
int a = 25;
```

**Octal:**

```c
int b = 031;
```

A leading zero indicates octal.

```text
031 (octal) = 25 (decimal)
```

**Hexadecimal:**

```c
int c = 0x19;
```

```text
0x19 = 25 (decimal)
```

Be careful:

```c
int x = 010;
```

This is octal ten, which is decimal eight—not decimal ten.

## 16. Floating-point constants

```c
3.14
3.14f
3.14F
3.14L
```

| Literal | Type |
|---|---|
| `3.14` | `double` |
| `3.14f` | `float` |
| `3.14F` | `float` |
| `3.14L` | `long double` |

The default type of a floating-point constant without a suffix is `double`.

## 17. Character constants

Consider:

```c
char ch = 'A';
```

An ordinary character constant such as `'A'` has type `int` in C.

The value is associated with the execution character set. On ASCII-compatible systems:

```text
'A' = 65
'a' = 97
'0' = 48
```

Do not assume ASCII is the only possible C execution character set.

Escape sequences include:

| Escape | Meaning |
|---|---|
| `\n` | Newline |
| `\t` | Horizontal tab |
| `\r` | Carriage return |
| `\0` | Null character |
| `\\` | Backslash |
| `\'` | Single quote |
| `\"` | Double quote |

For example:

```c
char newline = '\n';
char tab = '\t';
char null_character = '\0';
```

A subtle point:

```c
'\0'
```

is a character constant whose value is zero.

It is not the same thing as the string:

```c
""
```

An empty string literal contains a terminating null character.

## 18. String literals

Consider:

```c
char message[] = "Hello";
```

The array contains:

```text
'H' 'e' 'l' 'l' 'o' '\0'
```

That is six characters, including the terminator.

Therefore:

```c
sizeof message
```

is 6 on a system where `char` has the usual one-byte size.

But:

```c
char *p = "Hello";
```

makes `p` point to a string literal.

Modifying a string literal has undefined behavior:

```c
char *p = "Hello";
p[0] = 'h';  /* Undefined behavior */
```

Use an array if you need a modifiable string:

```c
char p[] = "Hello";
p[0] = 'h';  /* Valid */
```

This distinction is important in C's memory and type model.

---

# PART 7 — USUAL ARITHMETIC CONVERSIONS: DEEPER EXAMPLES

## 19. Work out the type before calculating the value

A common mistake is to calculate an expression mathematically first and think about types afterward.

For C, do the reverse:

1. Identify the type of every operand.
2. Perform integer promotions where required.
3. Apply the usual arithmetic conversions.
4. Determine the operation's result type.
5. Calculate the value using that type's rules.

Let's apply that procedure.

### Example A

```c
char a = 10;
char b = 20;

printf("%d\n", a + b);
```

On a typical platform:

```text
a -> int
b -> int
```

The expression type is `int`.

The result is:

```text
30
```

### Example B

```c
unsigned char a = 250;
unsigned char b = 10;

printf("%d\n", a + b);
```

On a typical system, both operands promote to `int`.

The result is:

```text
260
```

It does not wrap to 4.

### Example C

```c
unsigned char a = 250;
a += 10;
```

This is different.

The arithmetic is performed after integer promotion, but the final result is converted back to `unsigned char`.

On an 8-bit `unsigned char` implementation:

\[
260\bmod256=4
\]

Therefore:

```text
a = 4
```

That is why compound assignments need to be examined carefully: they convert the final result back to the left operand's type.

### Example D

```c
int a = -1;
unsigned int b = 1;

unsigned int result = a + b;
```

The signed operand is converted to `unsigned int`.

For a typical 32-bit system:

```text
a -> 4294967295
b -> 1
```

Unsigned addition:

\[
4294967295+1\bmod2^{32}=0
\]

So:

```text
result = 0
```

### Example E

```c
int a = -1;
unsigned int b = 1;

printf("%d\n", a < b);
```

The comparison happens after the conversion.

It becomes equivalent to comparing:

```text
4294967295 < 1
```

Therefore false.

### Example F

```c
unsigned int a = 10;
int b = -20;

printf("%d\n", a + b);
```

On a typical system, `b` is converted to `unsigned int`.

The result is unsigned modulo arithmetic:

\[
10 + (2^{32}-20)
\]

\[
=2^{32}-10
\]

Therefore the result is:

```text
4294967286
```

The key lesson is not to memorize surprising outputs. Learn the conversion algorithm and derive them.

## 20. `sizeof` and signed/unsigned comparisons

Consider:

```c
int i = -1;

if (i < sizeof(int)) {
    puts("yes");
}
```

Why might this print `no`?

Because `sizeof` returns `size_t`, an unsigned integer type.

The comparison combines `int` and an unsigned type.

The usual arithmetic conversions may convert `i` to an unsigned type.

On a typical x86-64 Linux system, the comparison can become something like:

```text
4294967295 < 4
```

which is false.

This is one reason to be careful when comparing signed loop counters with `sizeof` results.

## 21. A conversion checklist

Whenever you encounter an expression, ask:

```text
1. What is the type of each operand?

2. Does integer promotion occur?

3. Are the operands signed or unsigned?

4. Which operand has the higher rank?

5. Can the signed type represent every value of the unsigned type?

6. What is the common type?

7. Can the operation overflow?

8. Is the final result converted to another type?
```

This process is particularly useful for GATE multiple-choice questions.

---

# PART 8 — PRECEDENCE VERSUS EVALUATION ORDER: EXAM-LEVEL TRAPS

## 22. Parse these expressions carefully

### Example 1

```c
int x = 5 + 3 * 2;
```

Multiplication has higher precedence.

```text
5 + (3 * 2) = 11
```

### Example 2

```c
int x = 20 / 5 * 2;
```

Multiplication and division have the same precedence and associate left to right.

```text
(20 / 5) * 2 = 8
```

### Example 3

```c
int x = 10 - 5 - 2;
```

```text
(10 - 5) - 2 = 3
```

### Example 4

```c
int x = 2 << 1 + 2;
```

Addition has higher precedence than shift.

Therefore:

```c
2 << (1 + 2)
```

\[
2\times2^3=16
\]

### Example 5

```c
int x = 1 & 2 == 0;
```

Equality has higher precedence than bitwise AND.

Therefore this groups as:

```c
1 & (2 == 0)
```

The comparison evaluates to zero.

Then:

```c
1 & 0
```

The result is zero.

Many programmers intend:

```c
(1 & 2) == 0
```

which evaluates to true.

Use parentheses to make the intention explicit.

### Example 6

```c
int x = 1 || 0 && 0;
```

Logical AND has higher precedence than logical OR.

Therefore:

```c
1 || (0 && 0)
```

The result is 1.

### Example 7

```c
int x = 5, y = 10;

int result = x > 0 ? x : y;
```

The conditional operator evaluates `x > 0`, then selects one branch.

The result is 5.

## 23. Why precedence tables are insufficient

Consider:

```c
int i = 1;
int j = i++ + 2;
```

This is valid.

The postfix increment produces the old value of `i`, then updates `i` as a side effect.

The result is:

```text
j = 3
i = 2
```

Now:

```c
int i = 1;
int j = i++ + ++i;
```

This has unsequenced modifications to `i`, so it is undefined behavior.

You cannot fix this by claiming that postfix increment has higher precedence than prefix increment or addition.

Precedence determines grouping. Sequencing determines when side effects occur relative to other evaluations.

---

# PART 9 — BITWISE OPERATIONS: DEEPER APPLICATIONS

## 24. A realistic flag register

Imagine a device has a status register:

```text
Bit 0: READY
Bit 1: ERROR
Bit 2: BUSY
Bit 3: INTERRUPT
```

Define masks:

```c
#include <stdint.h>

#define READY_MASK      (UINT32_C(1) << 0)
#define ERROR_MASK      (UINT32_C(1) << 1)
#define BUSY_MASK       (UINT32_C(1) << 2)
#define INTERRUPT_MASK  (UINT32_C(1) << 3)
```

Now:

```c
uint32_t status = 0;
```

Set READY:

```c
status |= READY_MASK;
```

Set ERROR:

```c
status |= ERROR_MASK;
```

Clear ERROR:

```c
status &= ~ERROR_MASK;
```

Toggle INTERRUPT:

```c
status ^= INTERRUPT_MASK;
```

Test BUSY:

```c
if ((status & BUSY_MASK) != 0) {
    puts("Device is busy");
}
```

This is exactly the type of code you find in embedded systems and hardware interfaces.

## 25. Packing multiple fields into one integer

Suppose we want to pack three values into a 32-bit integer:

```text
Bits 31-24: type
Bits 23-16: flags
Bits 15-0 : length
```

We can construct it:

```c
#include <stdint.h>

uint32_t pack(uint8_t type, uint8_t flags, uint16_t length)
{
    return ((uint32_t)type  << 24) |
           ((uint32_t)flags << 16) |
           (uint32_t)length;
}
```

Extract the fields:

```c
uint8_t get_type(uint32_t x)
{
    return (uint8_t)(x >> 24);
}

uint8_t get_flags(uint32_t x)
{
    return (uint8_t)(x >> 16);
}

uint16_t get_length(uint32_t x)
{
    return (uint16_t)(x & UINT32_C(0xFFFF));
}
```

This illustrates why understanding shifts, masks, unsigned types, and conversions is essential.

One warning: this example describes a numeric packing format. If you are creating a binary network or file protocol, you must separately define byte order and serialize the bytes explicitly. The in-memory representation of a `uint32_t` is not automatically a portable wire format.

## 26. Bitwise operations and hardware

At the hardware level, the simplest bitwise operations are closely related to logic gates.

For each bit position:

```text
AND -> AND gate
OR  -> OR gate
XOR -> XOR gate
NOT -> inverter
```

For example:

```text
A = 1100
B = 1010

A & B = 1000
```

Each bit position is computed independently.

Addition is different: carries propagate between bit positions.

This is one reason bitwise operations are such fundamental hardware operations.

---

# PART 10 — THE COMPLETE HANDS-ON LAB

Now we'll connect the concepts in one experiment.

The lab is designed so that you can compile, run, inspect, and verify the behavior instead of relying on explanations alone.

Create a directory:

```bash
mkdir -p ~/c-module-01
cd ~/c-module-01
```

## Lab 1 — Integer types and conversions

Create `integers.c`:

```c
#include <stdio.h>
#include <limits.h>
#include <stdint.h>
#include <inttypes.h>

int main(void)
{
    printf("=== Integer properties ===\n");

    printf("CHAR_BIT = %d\n", CHAR_BIT);
    printf("sizeof(int) = %zu\n", sizeof(int));
    printf("sizeof(long) = %zu\n", sizeof(long));
    printf("sizeof(void*) = %zu\n", sizeof(void *));

    printf("\n=== Integer limits ===\n");

    printf("INT_MIN = %d\n", INT_MIN);
    printf("INT_MAX = %d\n", INT_MAX);
    printf("UINT_MAX = %u\n", UINT_MAX);

    printf("\n=== Unsigned arithmetic ===\n");

    unsigned int u = UINT_MAX;
    printf("UINT_MAX = %u\n", u);

    u = u + 1u;
    printf("UINT_MAX + 1 = %u\n", u);

    printf("\n=== Integer promotions ===\n");

    unsigned char a = 250u;
    unsigned char b = 10u;

    int result = a + b;

    printf("a = %u\n", (unsigned int)a);
    printf("b = %u\n", (unsigned int)b);
    printf("a + b = %d\n", result);

    printf("\n=== Signed/unsigned conversion ===\n");

    int negative = -1;
    unsigned int positive = 1u;

    printf("-1 < 1U : %s\n",
           (negative < positive) ? "true" : "false");

    printf("\n=== Fixed-width integer ===\n");

    uint32_t value = UINT32_C(0x12345678);

    printf("value = 0x%08" PRIx32 "\n", value);

    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    -Wconversion -Wsign-conversion \
    integers.c -o integers
```

Run:

```bash
./integers
```

Questions to answer:

1. Why does `UINT_MAX + 1u` become zero?
2. Why is `a + b` equal to 260 rather than 4?
3. Why does `-1 < 1U` evaluate to false?
4. Why do we use `uint32_t` instead of assuming that `int` is 32 bits?
5. Why does `sizeof` return `size_t`?

---

## Lab 2 — Two's complement bit representation

Create `twos_complement.c`:

```c
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

static void print_bits_u32(uint32_t value)
{
    for (int bit = 31; bit >= 0; --bit) {
        putchar(((value >> bit) & UINT32_C(1)) ? '1' : '0');

        if (bit % 8 == 0 && bit != 0) {
            putchar(' ');
        }
    }

    putchar('\n');
}

int main(void)
{
    int32_t positive = 5;
    int32_t negative = -5;

    /*
     * Conversion to uint32_t is defined modulo 2^32
     * on implementations providing an exact 32-bit type.
     */
    uint32_t positive_bits = (uint32_t)positive;
    uint32_t negative_bits = (uint32_t)negative;

    printf("+5:\n");
    print_bits_u32(positive_bits);

    printf("\n-5:\n");
    print_bits_u32(negative_bits);

    printf("\n~5 + 1 (unsigned arithmetic):\n");

    uint32_t calculated_negative = (~positive_bits) + UINT32_C(1);

    print_bits_u32(calculated_negative);

    printf("\nNegative value: %" PRId32 "\n", negative);

    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    twos_complement.c -o twos_complement
```

Run:

```bash
./twos_complement
```

Expected conceptual output:

```text
+5:
00000000 00000000 00000000 00000101

-5:
11111111 11111111 11111111 11111011

~5 + 1 (unsigned arithmetic):
11111111 11111111 11111111 11111011
```

This experiment shows the relationship between:

- Two's complement.
- Unsigned arithmetic.
- Bitwise NOT.
- Addition.

Notice that we use `uint32_t` for the bit manipulation. That avoids relying on signed overflow.

---

## Lab 3 — Floating-point precision

Create `precision.c`:

```c
#include <stdio.h>
#include <float.h>
#include <math.h>

int main(void)
{
    double a = 0.1;
    double b = 0.2;
    double c = 0.3;

    printf("=== Floating-point representation ===\n");

    printf("a = %.17g\n", a);
    printf("b = %.17g\n", b);
    printf("c = %.17g\n", c);

    printf("\n=== Floating-point arithmetic ===\n");

    printf("a + b = %.17g\n", a + b);
    printf("a + b == c : %s\n",
           (a + b == c) ? "true" : "false");

    printf("\n=== Float precision ===\n");

    float x = 16777216.0f;

    printf("x     = %.0f\n", x);
    printf("x + 1 = %.0f\n", x + 1.0f);
    printf("x + 2 = %.0f\n", x + 2.0f);

    printf("\n=== Floating-point properties ===\n");

    printf("FLT_RADIX = %d\n", FLT_RADIX);
    printf("FLT_MANT_DIG = %d\n", FLT_MANT_DIG);
    printf("DBL_MANT_DIG = %d\n", DBL_MANT_DIG);
    printf("FLT_EPSILON = %.10g\n", FLT_EPSILON);
    printf("DBL_EPSILON = %.17g\n", DBL_EPSILON);

    printf("\n=== NaN ===\n");

    double nan_value = NAN;

    printf("NaN == NaN : %s\n",
           (nan_value == nan_value) ? "true" : "false");

    printf("isnan(NaN) : %s\n",
           isnan(nan_value) ? "true" : "false");

    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    precision.c -lm -o precision
```

Run:

```bash
./precision
```

Questions:

1. Why can't binary floating-point represent decimal 0.1 exactly?
2. Why does adding 1 to 16,777,216 in binary32 fail to change the result?
3. What is the difference between `FLT_MANT_DIG` and `FLT_EPSILON`?
4. Why is `NaN == NaN` false?
5. Why do we link with `-lm` on many Linux systems when using mathematical-library functions?

---

## Lab 4 — Operator precedence and evaluation

Create `operators.c`:

```c
#include <stdio.h>

int main(void)
{
    printf("=== Arithmetic precedence ===\n");

    printf("2 + 3 * 4 = %d\n", 2 + 3 * 4);
    printf("(2 + 3) * 4 = %d\n", (2 + 3) * 4);

    printf("\n=== Associativity ===\n");

    printf("20 - 5 - 3 = %d\n", 20 - 5 - 3);
    printf("20 / 5 * 2 = %d\n", 20 / 5 * 2);

    printf("\n=== Shift precedence ===\n");

    printf("2 << 1 + 2 = %d\n", 2 << (1 + 2));

    printf("\n=== Relational and bitwise ===\n");

    printf("1 & (2 == 0) = %d\n", 1 & (2 == 0));
    printf("(1 & 2) == 0 = %d\n", (1 & 2) == 0);

    printf("\n=== Increment ===\n");

    int i = 5;

    int old_value = i++;
    int new_value = ++i;

    printf("old_value = %d\n", old_value);
    printf("new_value = %d\n", new_value);
    printf("i = %d\n", i);

    printf("\n=== Short circuit ===\n");

    int x = 0;

    if (x != 0 && 100 / x > 5) {
        puts("First condition true");
    } else {
        puts("Short-circuit prevented division");
    }

    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    operators.c -o operators
```

Run:

```bash
./operators
```

Then remove parentheses from selected expressions and predict whether their results change.

---

## Lab 5 — Bitwise operations

Create `bitwise.c`:

```c
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

#define READY       (UINT32_C(1) << 0)
#define ERROR       (UINT32_C(1) << 1)
#define BUSY        (UINT32_C(1) << 2)
#define INTERRUPT   (UINT32_C(1) << 3)

static void print_hex(const char *label, uint32_t value)
{
    printf("%-20s 0x%08" PRIX32 "\n", label, value);
}

int main(void)
{
    uint32_t flags = 0;

    print_hex("Initial", flags);

    flags |= READY;
    print_hex("Set READY", flags);

    flags |= ERROR;
    print_hex("Set ERROR", flags);

    flags |= BUSY;
    print_hex("Set BUSY", flags);

    flags &= ~ERROR;
    print_hex("Clear ERROR", flags);

    flags ^= INTERRUPT;
    print_hex("Toggle INTERRUPT", flags);

    if ((flags & READY) != 0) {
        puts("\nREADY is set");
    }

    if ((flags & BUSY) != 0) {
        puts("BUSY is set");
    }

    if ((flags & ERROR) == 0) {
        puts("ERROR is clear");
    }

    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    bitwise.c -o bitwise
```

Run:

```bash
./bitwise
```

Now modify the program:

1. Add another flag.
2. Toggle the READY flag twice.
3. Clear all flags with one operation.
4. Test whether two flags are both set.
5. Extract a four-bit field from an integer.

---

## Lab 6 — Catch undefined behavior

A critical C programmer must recognize not just correct code, but dangerous code.

Create `bad_overflow.c`:

```c
#include <stdio.h>
#include <limits.h>

int main(void)
{
    int x = INT_MAX;

    printf("%d\n", x + 1);

    return 0;
}
```

Compile with the undefined-behavior sanitizer:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    -fsanitize=undefined \
    -fno-sanitize-recover=all \
    bad_overflow.c -o bad_overflow
```

Run:

```bash
./bad_overflow
```

GCC's sanitizer should report signed integer overflow.

Now consider this code:

```c
int i = 5;
int result = i++ + i++;
```

It also has undefined behavior because the modifications are unsequenced.

Create `bad_sequence.c`:

```c
#include <stdio.h>

int main(void)
{
    int i = 5;

    int result = i++ + i++;

    printf("result = %d\n", result);
    printf("i = %d\n", i);

    return 0;
}
```

Compile:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    -fsanitize=undefined \
    -fno-sanitize-recover=all \
    bad_sequence.c -o bad_sequence
```

A sanitizer is a useful diagnostic, but not every kind of undefined behavior is guaranteed to be detected. Do not assume that a program is valid merely because the sanitizer remains silent.

---

## Lab 7 — Compare optimization levels

This experiment connects your current module back to our earlier assembly work.

Create `optimization.c`:

```c
int add(int a, int b)
{
    return a + b;
}

int multiply_by_8(int x)
{
    return x * 8;
}

int divide_by_2(int x)
{
    return x / 2;
}

int test_condition(int x)
{
    if (x > 0) {
        return 1;
    }

    return 0;
}
```

Compile without optimization:

```bash
gcc -std=c17 -O0 -S -masm=intel \
    optimization.c -o optimization_O0.s
```

Compile with optimization:

```bash
gcc -std=c17 -O2 -S -masm=intel \
    optimization.c -o optimization_O2.s
```

Compare:

```bash
diff -u optimization_O0.s optimization_O2.s
```

Then inspect:

```bash
less optimization_O0.s
less optimization_O2.s
```

Look for:

- Multiplication by a power of two.
- Addition instructions.
- Function prologues and epilogues.
- Conditional branches.
- Removed or simplified operations.

Do not assume that `x * 8` must always become a shift instruction. The compiler chooses the instruction sequence based on the target architecture and optimization context.

The purpose is to see how the C expression is transformed into machine instructions—not to memorize one particular assembly output.

# PART 11 — SAFETY-CRITICAL C PROGRAMMING RULES

Since you want to study C at a systems level, I want you to develop a habit of examining not only whether a program works, but whether the C standard guarantees that it works.

These are especially important rules.

## 27. Integer safety

| Risk | Dangerous code | Better approach |
|---|---|---|
| Signed overflow | `x = x + 1` when `x == INT_MAX` | Check bounds before arithmetic |
| Unsigned underflow | `unsigned x = 0; x--;` | Check before decrementing |
| Signed/unsigned comparison | `int x; size_t n; if (x < n)` | Validate and convert deliberately |
| Narrowing conversion | `uint8_t x = large_value;` | Check the value fits first |
| Shift count out of range | `x << n` with unchecked `n` | Validate the shift count |
| Division by zero | `x / divisor` | Check the divisor |
| Minimum signed value | `-INT_MIN` | Handle the minimum value separately |

For example, don't write:

```c
int result = a + b;
```

when `a + b` might exceed the range of `int`.

A portable precondition check for addition of two `int` values is:

```c
#include <limits.h>
#include <stdbool.h>

bool safe_add_int(int a, int b, int *result)
{
    if (result == NULL) {
        return false;
    }

    if (b > 0 && a > INT_MAX - b) {
        return false;
    }

    if (b < 0 && a < INT_MIN - b) {
        return false;
    }

    *result = a + b;
    return true;
}
```

This avoids performing the overflowing addition.

The principle is:

> Check that the operation is safe before performing it.

## 28. Floating-point safety

| Risk | What can happen | Better approach |
|---|---|---|
| Exact decimal comparison | Values differ slightly due to rounding | Use a problem-appropriate tolerance |
| Division near zero | Very large or non-finite result | Validate denominator and input range |
| Accumulated error | Small rounding errors build up | Analyze numerical error |
| NaN | Comparisons behave unexpectedly | Use `isnan()` |
| Infinity | Result exceeds finite range | Use `isinf()` and check domain/range |
| Loss of precision | Small changes disappear at large magnitudes | Choose suitable precision and scaling |

One particularly important point:

**A `double` is not an infinitely precise real number.**

It is a finite representation with a limited significand and exponent range.

## 29. Do not trust an expression merely because it compiled

Consider:

```c
if (x + 1 > x) {
    /* ... */
}
```

For an ordinary signed integer, this is true whenever `x + 1` is representable.

A compiler may optimize under the assumption that signed overflow does not happen. The behavior when the addition overflows is undefined.

This is why undefined behavior is dangerous: it gives the compiler freedom to optimize based on assumptions that may not match the programmer's intention.

GCC also offers options such as `-fwrapv`, which change how the compiler handles signed arithmetic overflow, but this is a compiler option rather than a general portable C guarantee. [GNU Operating System](https://www.gnu.org/software/c-intro-and-ref/manual/c-intro-and-ref.html?utm_source=chatgpt.com)

---

# PART 12 — GATE-STYLE PRACTICE QUESTIONS

Try these without running a compiler first. Write down your reasoning, especially the type conversions and expression grouping.

### Question 1 — Two's complement

For an 8-bit two's complement signed integer, what is the decimal value of:

```text
11110110
```

### Question 2 — Range

What is the range of an \(N\)-bit two's complement signed integer?

### Question 3 — Unsigned wraparound

Assume `unsigned char` has 8 bits:

```c
unsigned char x = 255;
x++;
printf("%u\n", x);
```

What is printed?

### Question 4 — Integer promotion

Assume `unsigned char` has 8 bits:

```c
unsigned char a = 250;
unsigned char b = 10;

int result = a + b;
```

What is `result`?

### Question 5 — Signed/unsigned comparison

Assume 32-bit `int` and `unsigned int`:

```c
int a = -1;
unsigned int b = 1;

printf("%d\n", a < b);
```

What is printed, and why?

### Question 6 — Operator precedence

What is the result?

```c
int x = 2 + 3 * 4;
```

### Question 7 — Shift precedence

What is the result?

```c
int x = 2 << 1 + 2;
```

### Question 8 — Relational operators

What is the result?

```c
int x = 3 < 2 < 1;
```

### Question 9 — Integer division

What are the results?

```c
-7 / 3
-7 % 3
```

### Question 10 — Floating point

On a typical IEEE 754 binary64 system, is this comparison true?

```c
0.1 + 0.2 == 0.3
```

### Question 11 — Bitwise operators

What is the value?

```c
unsigned int x = 12;
unsigned int y = 10;

unsigned int result = x & y;
```

### Question 12 — Bit testing

Given:

```c
unsigned int x = 10;
```

Does this condition evaluate to true?

```c
x & (1u << 1)
```

### Question 13 — Undefined behavior

Is this valid C behavior?

```c
int i = 5;
int result = i++ + i++;
```

### Question 14 — Integer division surprise

What is the value of `x`?

```c
double x = 5 / 2;
```

### Question 15 — Signed overflow

Assume `int` is 32 bits:

```c
int x = INT_MAX;
x++;
```

Does ISO C guarantee that `x` becomes `INT_MIN`?

---

## Answer key

| Question | Answer | Reason |
|---:|---|---|
| 1 | `-10` | Unsigned interpretation is 246; subtract 256 |
| 2 | \(-2^{N-1}\) to \(2^{N-1}-1\) | Two's complement range |
| 3 | `0` | Unsigned conversion/wraparound modulo 256 |
| 4 | `260` | Both operands promote to `int` |
| 5 | `0` | `-1` converts to `UINT_MAX` |
| 6 | `14` | Multiplication has higher precedence |
| 7 | `16` | Addition groups before shifting |
| 8 | `1` | `(3 < 2) < 1` becomes `0 < 1` |
| 9 | `-2`, `-1` | Division truncates toward zero |
| 10 | Typically false | Decimal fractions are approximated in binary |
| 11 | `8` | `1100 & 1010 = 1000` |
| 12 | True | Bit 1 is set in binary `1010` |
| 13 | Undefined behavior | Unsequenced modifications |
| 14 | `2.0` | Integer division occurs before conversion |
| 15 | No | Signed overflow is undefined behavior |

---

# PART 13 — THE MODULE 01 COMPLETION CHECKLIST

Here is how we will judge whether you've actually mastered this module.

| Requirement | What you must be able to do |
|---|---|
| Integer types | Explain type ranges, ranks, sizes, signedness and integer promotions |
| Two's complement | Convert positive and negative integers between decimal and binary |
| Integer overflow | Distinguish signed undefined behavior from unsigned modulo arithmetic |
| IEEE 754 | Decode a floating-point bit pattern manually |
| Floating-point precision | Explain rounding, subnormal numbers, NaN, infinity and precision loss |
| Operator precedence | Parse complicated expressions correctly |
| Associativity | Determine how operators group |
| Evaluation order | Identify unspecified evaluation order and undefined behavior |
| Usual arithmetic conversions | Determine the resulting type before calculating an expression |
| Bitwise operations | Manipulate individual bits using masks, shifts, AND, OR and XOR |
| Compiler verification | Confirm your reasoning using GCC warnings, assembly and sanitizers |

## How I recommend studying this module

Use this order:

```text
01. Integer types and their properties
          |
          v
02. Two's complement representation
          |
          v
03. Signed vs unsigned arithmetic
          |
          v
04. IEEE 754 floating point
          |
          v
05. Operators and precedence
          |
          v
06. Associativity and evaluation order
          |
          v
07. Integer promotions
          |
          v
08. Usual arithmetic conversions
          |
          v
09. Bitwise operations
          |
          v
10. GATE-style problems and practical labs
```

Don't rush through the integer representation and conversion topics. They form the foundation for almost everything else.

## Important standards references

One final standards distinction to remember:

- **C17:** Earlier C standards permitted multiple signed-integer representations.
- **C23:** Signed integers are required to use two's complement.
- **Both:** Signed arithmetic overflow remains undefined behavior.
- **Floating point:** IEEE 754 support is not universally mandatory for every C implementation; inspect the implementation's floating-point characteristics. [Open Standards](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf?utm_source=chatgpt.com)

Useful references:

1. [ISO C23 draft — N3220](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf)
2. [ISO C11 draft — N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)
3. [GCC documentation — Integer implementation](https://gcc.gnu.org/onlinedocs/gcc/Integers-implementation.html)
4. [GNU C manual — Arithmetic](https://www.gnu.org/software/c-intro-and-ref/manual/c-intro-and-ref.html)

---

## Where we stand

**Conceptually, we've now covered every focus area in Module 01.** We have also established practical experiments for verifying the important behaviors.

However, reading the explanations and mastering the material are different things. We should consider Module 01 complete only after you've worked through the labs and can solve the practice problems independently.

The next step is to work through the material in order, beginning with **two's complement and integer arithmetic**, until you can derive the results yourself rather than memorize them.
