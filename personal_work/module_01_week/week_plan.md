# Your 7-Day C Systems Programming Plan

**Dates:** Friday, November 20 – Thursday, November 26, 2026.

**Primary objective:** Finish the practical and theoretical work for Module 01 — Foundations, Types, Operators & Expressions.

I don't want you to spend this week jumping between ELF, CPU architecture, pointers, Linux internals and random C topics. We need to establish a strong foundation first.

However, we'll continue building your toolchain skills alongside C.

## 1. Your daily routine

Assuming approximately **3–4 hours per day**:

| Activity | Time | What you do |
|---|---:|---|
| Theory | 60 min | Study the day's concepts |
| Paper exercises | 45 min | Derive results without a compiler |
| Coding | 60 min | Implement experiments |
| Toolchain investigation | 30 min | Compile, debug, inspect |
| Documentation | 15 min | Record findings and mistakes |

Use this repository structure:

```text
C-lab/
└── personal_work/
    └── module_01_week/
        ├── day1_integer_types/
        ├── day2_twos_complement/
        ├── day3_ieee754/
        ├── day4_operators/
        ├── day5_conversions/
        ├── day6_bitwise/
        ├── day7_capstone/
        ├── paper_exercises/
        └── reports/
```

Create it:

```bash
cd /home/uni-kernel/dev/Prog-Lang/C-lab

mkdir -p personal_work/module_01_week/{day1_integer_types,day2_twos_complement,day3_ieee754,day4_operators,day5_conversions,day6_bitwise,day7_capstone,paper_exercises,reports}
```

Use ISO C99 as your default standard, matching your laboratory manual.

Your baseline compilation flags:

```bash
gcc -std=c99 \
    -Wall -Wextra -Werror -pedantic \
    -Wstrict-prototypes -Wmissing-prototypes \
    -g3 -O0 -fno-omit-frame-pointer \
    program.c -o program
```

These are consistent with the strict compilation policy in your manual.

---

# DAY 1 — Friday, November 20

## Integer types, ranges and representation

**Goal:** Understand exactly what C's integer types represent and what your Linux machine actually implements.

### Theory

Study:

1. Integer types in C.
2. Signed versus unsigned.
3. Integer ranks.
4. `sizeof`.
5. `CHAR_BIT`.
6. Integer ranges.
7. LP64 versus LLP64.
8. `stdint.h`.
9. Object representation.
10. Endianness.

Pay particular attention to the difference between:

```text
C language guarantees

versus

Your x86-64 Linux implementation
```

### Coding assignment

Create:

```text
day1_integer_types/types.c
```

Write a program that prints:

- `CHAR_BIT`
- `sizeof` every standard integer type.
- `CHAR_MIN`, `CHAR_MAX`.
- `SHRT_MIN`, `SHRT_MAX`.
- `INT_MIN`, `INT_MAX`.
- `UINT_MAX`.
- `LONG_MIN`, `LONG_MAX`.
- `LLONG_MIN`, `LLONG_MAX`.
- Sizes of pointers and floating-point types.

Use `<limits.h>`, `<stdint.h>` and `<inttypes.h>`.

### Paper assignment

Without using a calculator or compiler, answer:

1. Why is `sizeof(char)` always 1?
2. Why is a C byte not universally guaranteed to be eight bits?
3. What is the difference between `char` and `signed char`?
4. What is LP64?
5. Why is `uint32_t` preferable to assuming `int` is 32 bits?
6. Explain why endianness and signed representation are separate concepts.

Then construct a table comparing the ranges of 8-bit, 16-bit and 32-bit signed and unsigned integers.

### Toolchain assignment

Compile with:

```bash
gcc -std=c99 -Wall -Wextra -Werror -pedantic \
    -g3 -O0 types.c -o types
```

Inspect:

```bash
file types
readelf -h types
objdump -d -M intel types
```

**Deliverable:** A short report titled `day1_findings.md` containing your machine's actual integer properties.

---

# DAY 2 — Saturday, November 21

## Two's complement and integer overflow

**Goal:** Become capable of converting signed integers between decimal and binary manually.

This is one of the most important days of the week.

### Theory

Study:

1. Binary positional notation.
2. Sign-magnitude representation.
3. One's complement.
4. Two's complement.
5. Negative-number construction.
6. Two's complement addition.
7. Signed integer ranges.
8. Unsigned modulo arithmetic.
9. Signed overflow.
10. `INT_MIN` and its special behavior.

### Paper assignment

Use eight bits throughout the first exercise.

Convert these values to binary:

```text
+5
-5
+17
-17
+127
-128
```

Then convert these binary patterns to decimal:

```text
11111111
11111110
10000000
01111111
11110110
10101010
```

For every negative value, show:

1. Positive representation.
2. Bitwise inversion.
3. Addition of one.
4. Final result.

Then perform these additions manually:

```text
  00000101
+ 11111011
----------

  01111111
+ 00000001
----------

  11111111
+ 00000001
----------
```

Explain which operations represent valid signed arithmetic and which results demonstrate overflow or unsigned wraparound.

### Coding assignment

Create:

```text
day2_twos_complement/twos_complement.c
```

Implement a program that:

- Prints the binary representation of `int32_t` values.
- Shows the unsigned representation of negative values.
- Demonstrates the relationship between inversion and addition of one.
- Demonstrates defined unsigned wrapping.

**Important:** Use unsigned arithmetic for deliberate bit manipulation. Do not rely on signed overflow.

### Undefined behavior experiment

Create:

```c
#include <limits.h>
#include <stdio.h>

int main(void)
{
    int x = INT_MAX;

    printf("%d\n", x + 1);

    return 0;
}
```

Compile:

```bash
gcc -std=c99 -g3 -O1 \
    -fsanitize=undefined \
    -fno-sanitize-recover=all \
    overflow.c -o overflow
```

Run it and examine the UBSan report.

The objective is to understand why a processor's two's complement representation does not make signed overflow valid ISO C behavior.

### Toolchain assignment

Inspect the assembly of a safe unsigned addition:

```bash
gcc -std=c99 -O0 -S -masm=intel \
    twos_complement.c -o twos_complement.s
```

Then compare with:

```bash
gcc -std=c99 -O2 -S -masm=intel \
    twos_complement.c -o twos_complement_O2.s
```

**Deliverable:** `day2_findings.md` containing all manual calculations and an explanation of the UBSan report.

---

# DAY 3 — Sunday, November 22

## IEEE 754 floating-point representation

**Goal:** Stop treating floating-point numbers as mysterious decimal values.

### Theory

Study:

1. Binary fractions.
2. Floating-point normalization.
3. Sign, exponent and fraction fields.
4. Exponent bias.
5. IEEE 754 binary32.
6. IEEE 754 binary64.
7. Normal numbers.
8. Subnormal numbers.
9. Positive and negative zero.
10. Infinity and NaN.
11. Precision and rounding.
12. ULP.
13. Floating-point comparison.

### Paper assignment

Decode these binary32 patterns:

```text
0 10000000 00000000000000000000000

0 10000000 01000000000000000000000

1 10000001 10000000000000000000000

0 01111111 10000000000000000000000
```

For each:

- Identify the sign.
- Calculate the exponent.
- Calculate the significand.
- Calculate the final decimal value.

Then answer:

1. Why is decimal 0.1 repeating in binary?
2. Why do binary32 values have 24 significant binary digits?
3. Why does spacing between representable numbers depend on the exponent?
4. Why is NaN unequal to itself?
5. What is gradual underflow?

### Coding assignment

Create:

```text
day3_ieee754/floating.c
```

Investigate:

```c
0.1 + 0.2 == 0.3
```

Also investigate:

```c
16777216.0f + 1.0f
16777216.0f + 2.0f
```

Print results with sufficient precision:

```c
printf("%.17g\n", value);
```

Use:

```c
#include <float.h>
#include <math.h>
```

Inspect:

```c
FLT_RADIX
FLT_MANT_DIG
DBL_MANT_DIG
FLT_EPSILON
DBL_EPSILON
FLT_MIN
FLT_MAX
DBL_MIN
DBL_MAX
```

Try `isnan()`, `isinf()` and `isfinite()`.

### Toolchain assignment

Compare floating-point assembly:

```bash
gcc -std=c99 -O0 -S -masm=intel floating.c -o floating_O0.s

gcc -std=c99 -O2 -S -masm=intel floating.c -o floating_O2.s
```

Identify the instructions used for arithmetic and comparisons.

Do not assume every compiler version must generate identical assembly.

**Deliverable:** `day3_findings.md` with your manual binary32 decoding and experimental results.

---

# DAY 4 — Monday, November 23

## Operators, precedence, associativity and evaluation order

**Goal:** Learn to parse C expressions correctly without guessing.

### Theory

Study:

1. Arithmetic operators.
2. Relational operators.
3. Logical operators.
4. Bitwise operators.
5. Assignment operators.
6. Increment and decrement.
7. Conditional operator.
8. Operator precedence.
9. Associativity.
10. Sequencing and side effects.
11. Undefined behavior involving expressions.

### Paper assignment

Derive the expression trees for:

```c
2 + 3 * 4

20 - 5 - 3

20 / 5 * 2

2 << 1 + 2

1 & 2 == 0

1 || 0 && 0

3 < 2 < 1

a = b = c = 10
```

For each, draw the actual parse tree.

Then classify these expressions:

```c
i++ + i++

++i + i++

i = i++

i++ + 2

i++ + ++j
```

Classify each as:

- Valid.
- Unspecified evaluation order.
- Undefined behavior.

Explain your reasoning using C sequencing rules.

### Coding assignment

Create:

```text
day4_operators/operators.c
```

Write separate examples for:

- Prefix/postfix increment.
- Short-circuit evaluation.
- Conditional expressions.
- Compound assignment.
- Arithmetic precedence.
- Bitwise versus logical operations.

Do not execute expressions with undefined behavior as if their result were predictable.

### Toolchain assignment

Compile with:

```bash
gcc -std=c99 \
    -Wall -Wextra -Wsequence-point \
    -Werror -pedantic \
    operators.c -o operators
```

Then inspect the assembly:

```bash
objdump -d -M intel operators
```

**Deliverable:** `day4_expression_trees.md` containing the complete expression trees and classifications.

---

# DAY 5 — Tuesday, November 24

## Integer promotions and usual arithmetic conversions

**Goal:** Become exceptionally good at predicting the type and value of mixed-type expressions.

This is where many GATE CSE questions become tricky.

### Theory

Study:

1. Integer promotions.
2. Integer conversion ranks.
3. Usual arithmetic conversions.
4. Signed-to-unsigned conversion.
5. Unsigned-to-signed conversion.
6. Integral conversions.
7. Floating-point promotions and conversions.
8. Integer division.
9. Remainder operator.
10. `sizeof` and `size_t`.
11. Integer constants and suffixes.

### Paper assignment

For every expression, determine:

1. Type of each operand.
2. Promotions.
3. Conversion rules.
4. Final common type.
5. Final value.

Work through:

```c
-1 < 1U

-1 < 1UL

sizeof(int) - 1

5 / 2

5.0 / 2

(unsigned char)250 + (unsigned char)10

(unsigned int)-1 + 1

(long)-1 < (unsigned int)1
```

Assume the relevant integer widths and ranks are those of your x86-64 Linux environment, unless the problem asks for a standard-only answer.

### Coding assignment

Create:

```text
day5_conversions/conversions.c
```

Write experiments to verify your manual calculations.

Use:

```bash
-Wconversion -Wsign-conversion
```

These warnings can reveal suspicious implicit conversions.

You will probably encounter warnings that require deliberate handling. Don't silence them blindly; understand each one.

### Toolchain assignment

Use GDB.

Compile:

```bash
gcc -std=c99 -g3 -O0 \
    -fno-omit-frame-pointer \
    conversions.c -o conversions
```

Launch:

```bash
gdb ./conversions
```

Useful commands:

```gdb
break main
run
next
step
print variable
display variable
info registers
disassemble /m main
```

Your handmanual contains a complete GDB triage procedure covering register inspection, stack memory and watchpoints.

**Deliverable:** `day5_conversion_table.md` with at least 20 analyzed expressions.

---

# DAY 6 — Wednesday, November 25

## Bitwise manipulation

**Goal:** Think in binary, not just in decimal arithmetic.

### Theory

Study:

1. AND.
2. OR.
3. XOR.
4. NOT.
5. Left shift.
6. Right shift.
7. Bit masks.
8. Setting bits.
9. Clearing bits.
10. Toggling bits.
11. Testing bits.
12. Extracting bit fields.
13. Packing multiple fields into integers.
14. Shift-related undefined behavior.

### Paper assignment

Without a compiler, calculate:

```text
11001010 & 10101010

11001010 | 10101010

11001010 ^ 10101010

~00001111
```

Then solve:

```c
x = 12;

x & 10
x | 10
x ^ 10
x << 2
x >> 1
```

For every operation, show the binary calculation.

### Coding assignment

Create:

```text
day6_bitwise/flags.c
```

Implement a simulated device status register.

```text
Bit 0: READY
Bit 1: ERROR
Bit 2: BUSY
Bit 3: INTERRUPT
Bit 4: LOW_BATTERY
```

Implement functions that:

- Set a flag.
- Clear a flag.
- Toggle a flag.
- Test a flag.
- Extract a range of bits.
- Validate shift counts.

Use `uint32_t` where appropriate.

### Toolchain assignment

Compile both debug and optimized versions:

```bash
gcc -std=c99 -g3 -O0 \
    -fno-omit-frame-pointer \
    flags.c -o flags_debug

gcc -std=c99 -O2 \
    flags.c -o flags_optimized
```

Compare:

```bash
objdump -d -M intel flags_debug
objdump -d -M intel flags_optimized
```

Try stepping through the flag functions using GDB.

**Deliverable:** `day6_bitwise_report.md`, including a complete binary trace of each operation.

### Valgrind?

You don't need to force Valgrind into this particular day. There is little dynamic-memory activity here.

We'll introduce Memcheck properly when pointers, allocation and ownership become central.

---

# DAY 7 — Thursday, November 26

# CAPSTONE: Binary Telemetry Header Engine

This is your week's integration project.

The objective is to combine:

- Integer representation.
- Signedness.
- Type conversions.
- Bitwise operations.
- Boundary checking.
- C functions.
- Testing.
- Compiler diagnostics.
- GDB.
- Sanitizers.
- Assembly inspection.

You will implement a small binary protocol header encoder and decoder.

## 1. Protocol specification

A packet header is exactly 32 bits.

```text
31                  29 28           24 23             12 11              0
+--------------------+---------------+-----------------+-----------------+
| VERSION (3 bits)   | FLAGS (5 bits)| LENGTH (12 bits)| SEQUENCE (12)   |
+--------------------+---------------+-----------------+-----------------+
```

Field limits:

| Field | Bits | Valid range |
|---|---:|---:|
| Version | 3 | 0–7 |
| Flags | 5 | 0–31 |
| Length | 12 | 0–4095 |
| Sequence | 12 | 0–4095 |

The encoded header must be stored as a `uint32_t`.

## 2. Your implementation

Create:

```text
day7_capstone/
├── include/
│   └── telemetry.h
├── src/
│   └── telemetry.c
├── tests/
│   └── test_telemetry.c
├── Makefile
└── README.md
```

Implement:

```c
bool telemetry_pack(
    uint32_t version,
    uint32_t flags,
    uint32_t length,
    uint32_t sequence,
    uint32_t *output
);
```

Also implement functions to extract each field from an encoded header.

The implementation must:

- Reject values outside the valid ranges.
- Reject a null output pointer.
- Avoid undefined shifts.
- Avoid signed overflow.
- Use unsigned arithmetic deliberately.
- Never silently truncate an invalid field.
- Be independent of the host's in-memory byte order at the logical 32-bit packing level.

## 3. Required mathematical derivation

Before writing the code, derive the masks:

```text
VERSION_MASK
FLAGS_MASK
LENGTH_MASK
SEQUENCE_MASK
```

Derive their positions.

For example:

\[
\text{VERSION}=(header>>29)\ \&\ 0x7
\]

For the flags:

\[
\text{FLAGS}=(header>>24)\ \&\ 0x1F
\]

Derive the remaining two.

Then derive the packing formula:

\[
H=(V<<29)|(F<<24)|(L<<12)|S
\]

Explain why each operation is safe for valid inputs.

## 4. Required test cases

Test:

```text
All fields = 0

All fields = maximum

Version = 8

Flags = 32

Length = 4096

Sequence = 4096

NULL output pointer

One field at a time set to its maximum

One field at a time set to zero
```

Also test at least 10,000 deterministic valid inputs.

For valid inputs, require:

\[
decode(encode(x))=x
\]

For invalid inputs, require rejection.

## 5. Sanitizer build

Compile:

```bash
gcc -std=c99 -Wall -Wextra -Werror -pedantic \
    -g3 -O1 -fno-omit-frame-pointer \
    -fsanitize=address,undefined \
    -fno-sanitize-recover=all \
    src/telemetry.c tests/test_telemetry.c \
    -o telemetry_san
```

Run:

```bash
./telemetry_san
```

You must have no sanitizer reports.

## 6. Debugging

Build:

```bash
gcc -std=c99 -g3 -O0 \
    -fno-omit-frame-pointer \
    src/telemetry.c tests/test_telemetry.c \
    -o telemetry_debug
```

Then:

```bash
gdb ./telemetry_debug
```

Set a breakpoint on:

```gdb
break telemetry_pack
run
```

Inspect:

```gdb
print version
print flags
print length
print sequence
print output
display *output
```

Then step through the packing calculation.

## 7. Assembly investigation

Build optimized code:

```bash
gcc -std=c99 -O2 \
    src/telemetry.c tests/test_telemetry.c \
    -o telemetry_optimized
```

Inspect:

```bash
objdump -d -M intel \
    --disassemble=telemetry_pack telemetry_optimized
```

Explain:

- How the compiler implements shifts.
- How it implements masking.
- Whether it uses conditional branches.
- How it handles validation.
- Which registers hold arguments on x86-64.

Then inspect the executable:

```bash
nm telemetry_optimized
readelf -h telemetry_optimized
readelf -S telemetry_optimized
```

## 8. Final deliverable

Your README must contain:

1. Protocol design.
2. Bit-position diagram.
3. Derivation of masks.
4. Packing and unpacking equations.
5. Boundary-test table.
6. Sanitizer output.
7. GDB investigation notes.
8. Assembly investigation.
9. Compiler version and flags.
10. Known limitations.

**Don't move to Module 02 until the project passes its tests and you can explain the implementation without looking at the source.**

---

# 2. Your toolchain schedule

Here is how I want you to distribute your tools this week.

| Tool | When | What you'll learn |
|---|---|---|
| GCC | Every day | Translation and warnings |
| Make | Day 7 | Reproducible multi-file build |
| clangd | Every day | Diagnostics, navigation and type information |
| Neovim | Every day | Primary editing environment |
| GDB | Days 5 and 7 | Step debugging, registers and stack inspection |
| codelldb | Optional Days 5 and 7 | Visual DAP debugging after checking configuration |
| ASan/UBSan | Days 2 and 7 | Runtime safety checks |
| Valgrind | Later, Module 04 | Uninitialized memory and heap diagnostics |
| `objdump` | Days 2, 3, 6 and 7 | Generated assembly |
| `nm` | Day 7 | Symbol inspection |
| `readelf` | Day 7 | ELF investigation |
| `strace` | Later, Module 07 | System-call tracing |
| `perf` | Later, CPU/performance modules | Hardware performance investigation |
| CLion | Days 5 and 7 | Alternative navigation and debugging environment |

Your manual already has dedicated laboratories for GDB, sanitizers and ELF analysis. Use those when we reach the corresponding subjects. HANDMANUAL

Don't use `strace` and `perf` just for the sake of using them. We need meaningful experiments: `strace` becomes valuable when the program interacts with the kernel, and `perf` becomes valuable when we have computational workloads worth profiling.

---

# 3. Your weekly completion scoreboard

Copy this into a file called:

`personal_work/module_01_week/PROGRESS.md`

```markdown
# Module 01 — Weekly Progress

## Day 1 — Integer Types
- [ ] Read theory
- [ ] Complete paper exercises
- [ ] Write types.c
- [ ] Compile with strict flags
- [ ] Inspect executable
- [ ] Write report

## Day 2 — Two's Complement
- [ ] Derive negative representations
- [ ] Complete binary additions
- [ ] Implement binary printer
- [ ] Test unsigned wraparound
- [ ] Investigate signed overflow with UBSan
- [ ] Write report

## Day 3 — IEEE 754
- [ ] Decode binary32 manually
- [ ] Study binary64
- [ ] Investigate 0.1 + 0.2
- [ ] Investigate precision and ULP
- [ ] Implement floating-point experiments
- [ ] Write report

## Day 4 — Operators
- [ ] Study precedence
- [ ] Draw expression trees
- [ ] Study associativity
- [ ] Study sequencing
- [ ] Identify undefined expressions
- [ ] Compile and inspect examples

## Day 5 — Type Conversions
- [ ] Study integer promotions
- [ ] Study usual arithmetic conversions
- [ ] Solve 20 expressions manually
- [ ] Compile with conversion warnings
- [ ] Debug conversion examples using GDB
- [ ] Write report

## Day 6 — Bitwise Operations
- [ ] Derive bitwise truth tables
- [ ] Implement flags
- [ ] Implement masks
- [ ] Implement field extraction
- [ ] Investigate assembly
- [ ] Write report

## Day 7 — Telemetry Capstone
- [ ] Derive protocol layout
- [ ] Derive masks
- [ ] Implement packing
- [ ] Implement extraction
- [ ] Implement boundary tests
- [ ] Complete 10,000-input tests
- [ ] Complete sanitizer testing
- [ ] Debug using GDB
- [ ] Inspect assembly
- [ ] Inspect ELF and symbols
- [ ] Write README
```

---

# 4. What I expect from you at the end of the week

Don't report back with just:

> I finished everything.

I want evidence.

Send me:

**1. Your `PROGRESS.md`.**

**2. Your Day 7 source code and Makefile.**

**3. Your paper calculations**, especially the two's-complement, IEEE 754 and expression-tree exercises.

**4. Your compiler and sanitizer results.**

**5. One assembly investigation** where you explain how a particular C expression became x86-64 instructions.

I'll review those, identify mistakes, and give you a Module 01 assessment.

### Your actual target

By November 26, you should be able to take an unfamiliar expression such as:

```c
unsigned int x = 10;
int y = -5;

unsigned long z = (x + y) * 2u + (sizeof(x) << 2);
```

And independently determine:

- The type of every subexpression.
- Every integer promotion.
- Every usual arithmetic conversion.
- Every intermediate value.
- The final type.
- Whether undefined behavior is possible.
- How the compiler is likely to translate it on x86-64.

That is the standard I want you working toward.

**One week. One module. One capstone. No skipping the paper calculations.**

# TARGETED MD FILES

1. [~/dev/Prog-Lang/C-lab/personal_work/preprep/preprep_test1/gpt_explaination.md]
2. [~/dev/Prog-Lang/C-lab/personal_work/module_01_week/gpt_module01_topics_expl.md]
