# Module 02: Control Flow & The Execution Stack

---

## Authoritative References
- Brian W. Kernighan & Dennis M. Ritchie, *The C Programming Language* (2nd Edition - ANSI C):
  - Chapter 3: Control Flow (§3.1–§3.8)
- ISO/IEC 9899:1999 (C99 Standard Specification):
  - §6.8 Statements and blocks
  - §6.8.4 Selection statements (`if`, `switch`)
  - §6.8.5 Iteration statements (`while`, `do`, `for`)
  - §6.8.6 Jump statements (`goto`, `continue`, `break`, `return`)

---

## 1. First-Principles Theory & Memory Layout

### 1.1 The Execution Stack & Activation Record Anatomy

In the System V AMD64 ABI on Linux x86_64, the program execution stack grows **downward** (from higher virtual memory addresses toward lower addresses). Each active function invocation instantiates an **Activation Record** (stack frame) delimited by the Stack Pointer register (`%rsp`) and optionally the Base Frame Pointer register (`%rbp`).

```
 Higher Virtual Memory Addresses
 +-----------------------------------------------------------+
 | Caller's Stack Frame                                      |
 |   - Incoming Arguments 7..N (if function takes > 6 args)  |
 +-----------------------------------------------------------+ <--- 16-byte aligned before 'call'
 | Return Address (Pushed automatically by 'call' opcode)    | [8 bytes: %rsp + 8]
 +-----------------------------------------------------------+
 | Saved Frame Pointer %rbp (Pushed by 'pushq %rbp')         | [8 bytes: %rsp points here]
 +-----------------------------------------------------------+ <--- Current %rbp
 | Callee-Saved Registers (%rbx, %r12, %r13, %r14, %r15)     |
 +-----------------------------------------------------------+
 | Local Automatic Variables & Compiler Temporaries          |
 | (Allocated by 'subq $N, %rsp')                            |
 +-----------------------------------------------------------+
 | Parameter Spill Area / Outgoing Arguments Area            |
 +-----------------------------------------------------------+ <--- Current %rsp
 Lower Virtual Memory Addresses
```

#### Invariants of the x86_64 Stack Frame:
1. **16-Byte Alignment Constraint**: The System V AMD64 ABI strictly dictates that immediately before any `call` instruction executes, `%rsp` must be a multiple of 16 ($(\%rsp) \pmod{16} == 0$). The `call` instruction pushes an 8-byte return address, so upon entry into the function prologue, `%rsp \pmod{16} == 8`.
2. **The Red Zone**: A 128-byte region beyond the current `%rsp` (from `%rsp - 1` down to `%rsp - 128`) is reserved as the "Red Zone". Signal handlers and interrupts do not clobber this region. Leaf functions (functions that invoke no other functions) can allocate local variables in this zone without altering `%rsp`.

---

### 1.2 Multiway Jump Table Architecture for `switch` Statements

When a `switch` construct contains dense integer case values, optimizing compilers avoid a sequential cascade of linear comparisons ($O(N)$) and binary search trees ($O(\log N)$). Instead, the compiler synthesizes an indirect **Jump Table** stored in the read-only data section (`.rodata`), achieving $O(1)$ dispatch time.

```
 Case Value: [0, 1, 2, 3] -> Scaled Index Lookup
 
 Read-Only Data Section (.rodata):
  .L_JUMPTABLE:
    .quad .L_CASE0   (Virtual Address of Case 0 code block)
    .quad .L_CASE1   (Virtual Address of Case 1 code block)
    .quad .L_CASE2   (Virtual Address of Case 2 code block)
    .quad .L_CASE3   (Virtual Address of Case 3 code block)

 Execution Mechanics:
  1. Range Check: Compare input integer against table bounds.
     If (unsigned)input > 3, execute 'jmp .L_DEFAULT'.
  2. Indirect Jump: jmp *.L_JUMPTABLE(,%rdi,8)
     Fetches target address in one memory cycle and loads instruction pointer %rip.
```

---

### 1.3 Branch Prediction & Loop Inversion

Modern pipelined superscalar processors execute instructions speculatively. A branch predictor anticipates whether conditional jumps (`je`, `jne`, `jl`, `jge`) will be taken:
- **Misprediction Penalty**: If the CPU predicts incorrectly, all speculatively fetched and decoded instructions in the pipeline must be flushed, wasting 15–20 CPU clock cycles.
- **Loop Inversion Optimization**: Compilers transform a top-tested `while (cond) { body }` into a bottom-tested conditional branch with an initial unconditional jump. This eliminates one branch instruction per loop iteration.

---

## 2. K&R Idiomatic Code Analysis

### Snippet 1: K&R Binary Search Invariant (K&R §3.3)

```c
int binsearch(int x, int v[], int n) {
    int low, high, mid;
    low = 0;
    high = n - 1;
    while (low <= high) {
        mid = (low + high) / 2;
        if (x < v[mid])
            high = mid - 1;
        else if (x > v[mid])
            low = mid + 1;
        else
            return mid; /* Match found */
    }
    return -1; /* No match */
}
```

#### Line-by-Line Execution Analysis:
1. `mid = (low + high) / 2;`:
   - In standard 32-bit signed integers, if `low + high` exceeds `INT_MAX` ($2,147,483,647$), integer overflow occurs, resulting in **Undefined Behavior** in C99.
   - The overflow-safe invariant form is: `mid = low + (high - low) / 2;`.
2. Two Branch Comparisons Inside Loop:
   - In each iteration, the traditional K&R version evaluates `x < v[mid]`, and if false, executes `x > v[mid]`.
   - On modern pipelined hardware, having two conditional branches inside the tight loop increases branch misprediction penalties. Exercise 2.2 illustrates the optimized single-comparison version.

---

### Snippet 2: The Two's Complement `INT_MIN` Trap in `itoa` (K&R §3.6)

```c
void itoa(int n, char s[]) {
    int i, sign;
    if ((sign = n) < 0)
        n = -n; /* FAILS FOR INT_MIN! */
    i = 0;
    do {
        s[i++] = n % 10 + '0';
    } while ((n /= 10) > 0);
    if (sign < 0)
        s[i++] = '-';
    s[i] = '\0';
    reverse(s);
}
```

#### Line-by-Line Execution Analysis:
1. In 32-bit Two's complement arithmetic:
   $$\text{INT\_MIN} = -2,147,483,648 \quad (0\text{x}80000000)$$
   $$\text{INT\_MAX} = +2,147,483,647 \quad (0\text{x}7FFFFFFF)$$
2. When `n = INT_MIN`, evaluating `-n` attempts to compute $+2,147,483,648$, which cannot be represented as a 32-bit signed integer.
3. In ISO C99 §6.5, signed integer overflow causes **Undefined Behavior**. On x86_64, the hardware instruction `negl %eax` leaves `0x80000000` unchanged (still negative). The subsequent loop condition `(n /= 10) > 0` fails on the first iteration, corrupting output.

---

### Snippet 3: Duff's Device (Loop Unrolling via `switch` Fall-Through)

```c
void duff_copy(int *to, const int *from, int count) {
    int n = (count + 7) / 8;
    switch (count % 8) {
        case 0: do { *to++ = *from++;
        case 7:      *to++ = *from++;
        case 6:      *to++ = *from++;
        case 5:      *to++ = *from++;
        case 4:      *to++ = *from++;
        case 3:      *to++ = *from++;
        case 2:      *to++ = *from++;
        case 1:      *to++ = *from++;
                } while (--n > 0);
    }
}
```

#### Line-by-Line Execution Analysis:
1. **Grammar Legality (ISO C99 §6.8.4.2)**: In C grammar, a `case` label can appear prefixing any sub-statement within the switch body, including inside nested compound statements and loops.
2. **Execution Flow**:
   - The initial `switch (count % 8)` jumps directly to the entry point matching the residual count ($1 \dots 7$, or $0$).
   - Execution falls through all subsequent case labels until reaching the bottom of the `do-while` loop.
   - For all subsequent iterations, it executes all 8 sequential copies continuously, reducing loop branch overhead by a factor of 8.

---

## 3. Compiler & Assembly View

### Conditional Branch vs Conditional Move (`cmov`)

```c
int max(int a, int b) {
    return (a > b) ? a : b;
}
```

#### x86_64 Assembly Translation (`gcc -std=c99 -O2 -S`):

```assembly
max:
    # a in %edi, b in %esi
    cmpl    %esi, %edi          # Compare b with a (computes %edi - %esi)
    movl    %esi, %eax          # Assume b is larger: %eax = b
    cmovge  %edi, %eax          # If a >= b (Condition codes: SF == OF), move a into %eax
    ret                         # Return in %eax
```

**Mechanical Analysis**:
- The compiler emits `cmovge` (Conditional Move Greater or Equal) instead of a conditional jump (`jle`/`jg`).
- `cmov` avoids pipeline flushes because it contains no branches; the CPU executes instruction flow linearly regardless of operand values.

---

### Loop Inversion Transformation

Source construct:
```c
int sum_loop(int n) {
    int sum = 0, i = 0;
    while (i < n) {
        sum += i;
        i++;
    }
    return sum;
}
```

#### x86_64 Assembly Transformation:
```assembly
sum_loop:
    xorl    %eax, %eax          # sum = 0
    xorl    %edx, %edx          # i = 0
    jmp     .L_TEST             # Initial jump to loop boundary condition
.L_BODY:
    addl    %edx, %eax          # sum += i
    incl    %edx                # i++
.L_TEST:
    cmpl    %edi, %edx          # Compare i (%edx) with n (%edi)
    jl      .L_BODY             # Branch back if i < n
    ret                         # Return sum in %eax
```

**Mechanical Invariant**:
By placing the test at the bottom of the loop body, each completed iteration performs only a single conditional jump (`jl`) rather than both an unconditional jump and a conditional check.

---

## 4. The GATE Trap Playbook

### Trap 2.1: Dangling Else Association
```c
int x = 5, y = 10, res = 0;
if (x > 0)
    if (y < 5)
        res = 1;
else
    res = 2;
```
- **Observed Behavior**: `res` evaluates to `2`.
- **Root Cause**: ISO C99 §6.8.4.1 dictates that an `else` binds lexically to the **nearest preceding open `if`** that does not already possess an `else`.
- **Execution Trace**:
  - The `else` belongs to `if (y < 5)`, not `if (x > 0)`.
  - `x > 0` ($5 > 0$) is true $\rightarrow$ enters outer `if`.
  - `y < 5` ($10 < 5$) is false $\rightarrow$ executes matching `else`: `res = 2`.
- **Remediation**: Always enclose nested selection bodies in explicit braces `{}`.

---

### Trap 2.2: Cascading Fall-Through in `switch`
```c
int k = 2, total = 0;
switch (k) {
    default: total += 10;
    case 1:  total += 20; break;
    case 2:  total += 30;
    case 3:  total += 40; break;
    case 4:  total += 50;
}
```
- **Observed Behavior**: `total` evaluates to `70`.
- **Root Cause**: `switch` labels are entry addresses. When a matching label is reached, execution proceeds sequentially through all subsequent statements until an explicit `break` or block termination.
- **Execution Trace**:
  - `k = 2` jumps directly to `case 2`.
  - `total += 30` ($30$).
  - Missing `break` $\rightarrow$ falls through into `case 3`.
  - `total += 40` ($30 + 40 = 70$).
  - Encounters `break` $\rightarrow$ terminates switch.
  - Notice `default` and `case 1` are completely ignored because they precede the matching entry label.

---

### Trap 2.3: Case Label Bypassing Initialization
```c
switch (x) {
    case 1:
        int val = 10; /* Illegal without braces in C99 */
        break;
    case 2:
        val = 20;
        break;
}
```
- **Root Cause**: Jumping to `case 2` bypasses the declaration initialization of `val`. In ISO C99 §6.8.4.2, declaring variables immediately following a case label without an enclosing sub-block `{}` produces a compile-time error.

---

### Trap 2.4: The Stray Semicolon Loop Trap
```c
int i, sum = 0;
for (i = 0; i < 5; i++);
{
    sum += i;
}
```
- **Observed Behavior**: `sum` evaluates to `5`.
- **Root Cause**: The semicolon `;` immediately terminating `for(...)` constitutes an empty (null) statement representing the entire loop body.
- **Execution Trace**:
  - The null loop executes 5 times, incrementing `i` from 0 to 5.
  - Loop terminates with `i = 5`.
  - The compound block `{ sum += i; }` is not part of the loop; it executes once with `i = 5`, setting `sum = 5`.

---

### Trap 2.5: Unsigned Decrement Termination Trap
```c
unsigned int u;
for (u = 5; u >= 0; u--) {
    printf("%u ", u);
}
```
- **Observed Behavior**: Infinite loop printing `5 4 3 2 1 0 4294967295 ...`.
- **Root Cause**: An `unsigned int` is non-negative by definition.
- **Execution Trace**: When `u = 0`, `u--` wraps modulo $2^{32}$ to `4294967295` (`UINT_MAX`). The condition `u >= 0` is permanently true.

---

### Trap 2.6: Floating-Point Rounding Loop Failure
```c
for (double d = 0.0; d != 1.0; d += 0.1) {
    /* ... */
}
```
- **Observed Behavior**: Infinite loop.
- **Root Cause**: In binary IEEE 754 floating point, $0.1$ is a recurring fraction ($0.0001100110011..._2$). Cumulative rounding errors cause `d` to skip exact equality with `1.0` (e.g. evaluating from $0.9999999999999999$ to $1.0999999999999999$).
- **Remediation**: Use integer loop indices or inequality bounds: `for (int i = 0; i < 10; i++) { double d = i * 0.1; }`.

---

### Trap 2.7: `continue` in `for` vs `while` Loops
```c
/* Case A: while loop */
int i = 0;
while (i < 5) {
    if (i == 2) continue;
    i++;
}

/* Case B: for loop */
for (int j = 0; j < 5; j++) {
    if (j == 2) continue;
}
```
- **Root Cause**:
  - In a `for` statement (C99 §6.8.6.2), `continue` passes control directly to the **iteration/increment expression** (`j++`).
  - In a `while` statement, `continue` jumps directly to the **controlling condition** (`i < 5`), bypassing `i++`. Case A becomes an infinite loop once `i == 2`.

---

## 5. K&R Hands-On Exercises (Compilable C99)

### Exercise 2.1: Robust `safe_itoa` for Two's Complement `INT_MIN`

**Objective**: Implement an `itoa` function that converts any 32-bit signed integer into decimal ASCII representation without triggering signed integer overflow on `INT_MIN`.

```c
#include <stdio.h>
#include <string.h>
#include <limits.h>

static void reverse(char s[]) {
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

/* safe_itoa: converts any signed 32-bit integer to string without overflow */
void safe_itoa(int n, char s[]) {
    int i = 0;
    int sign = n;
    unsigned int un;

    /* Prevent -INT_MIN overflow by computing unsigned magnitude */
    if (sign < 0) {
        un = (unsigned int)(-(n + 1)) + 1U;
    } else {
        un = (unsigned int)n;
    }

    do {
        s[i++] = (char)((un % 10U) + '0');
    } while ((un /= 10U) > 0U);

    if (sign < 0) {
        s[i++] = '-';
    }
    s[i] = '\0';
    reverse(s);
}

int main(void) {
    char buf[32];
    safe_itoa(INT_MIN, buf);
    printf("INT_MIN string: %s\n", buf);

    safe_itoa(INT_MAX, buf);
    printf("INT_MAX string: %s\n", buf);

    safe_itoa(0, buf);
    printf("Zero string:    %s\n", buf);
    return 0;
}
```

---

### Exercise 2.2: Single-Comparison Binary Search (K&R Ex 3-1)

**Objective**: Optimize the canonical binary search algorithm by evaluating only one comparison inside the tight loop, deferring the equality test until after loop termination.

```c
#include <stdio.h>

/* binsearch_opt: performs 1 comparison per iteration */
int binsearch_opt(int x, const int v[], int n) {
    int low = 0;
    int high = n - 1;

    while (low < high) {
        int mid = low + (high - low) / 2;
        if (x <= v[mid]) {
            high = mid;
        } else {
            low = mid + 1;
        }
    }

    return (n > 0 && v[low] == x) ? low : -1;
}

int main(void) {
    int arr[] = {2, 4, 6, 8, 10, 12, 14, 16};
    int n = (int)(sizeof(arr) / sizeof(arr[0]));

    int idx1 = binsearch_opt(10, arr, n);
    printf("Index of 10: %d\n", idx1);

    int idx2 = binsearch_opt(7, arr, n);
    printf("Index of 7:  %d\n", idx2);
    return 0;
}
```

---

### Exercise 2.3: Shorthand Range Expander `expand(s1, s2)` (K&R Ex 3-3)

**Objective**: Expand shorthand notation such as `a-z`, `A-Z`, and `0-9` from string `s1` into the full character sequences `abc...z` in string `s2`.

```c
#include <stdio.h>
#include <ctype.h>

void expand(const char s1[], char s2[]) {
    int i = 0;
    int j = 0;

    while (s1[i] != '\0') {
        if (s1[i] == '-' && i > 0 && s1[i + 1] != '\0') {
            char start = s1[i - 1];
            char end = s1[i + 1];

            if ((islower((unsigned char)start) && islower((unsigned char)end) && start < end) ||
                (isupper((unsigned char)start) && isupper((unsigned char)end) && start < end) ||
                (isdigit((unsigned char)start) && isdigit((unsigned char)end) && start < end)) {
                for (char c = (char)(start + 1); c < end; c++) {
                    s2[j++] = c;
                }
                i++; /* Skip '-' character */
                continue;
            }
        }
        s2[j++] = s1[i++];
    }
    s2[j] = '\0';
}

int main(void) {
    char out1[256];
    expand("a-e0-4", out1);
    printf("Expanded 'a-e0-4': %s\n", out1);

    char out2[256];
    expand("-a-c-z-", out2);
    printf("Expanded '-a-c-z-': %s\n", out2);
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
    int count = 0, i = 0;
    while (++i < 10) {
        if (i % 3 == 0) continue;
        if (i > 7) break;
        count += i;
    }
    printf("%d\n", count);
    return 0;
}
```
What is the numerical integer printed to standard output?

#### Mechanical Execution Trace:
- Loop test `++i < 10`: increments `i` before checking upper limit.
  - Iteration 1: `i = 1` ($1 < 10$). $1 \pmod 3 \neq 0$, $1 \ngtr 7$. `count += 1` $\rightarrow$ `count = 1`.
  - Iteration 2: `i = 2` ($2 < 10$). $2 \pmod 3 \neq 0$, $2 \ngtr 7$. `count += 2` $\rightarrow$ `count = 3`.
  - Iteration 3: `i = 3` ($3 < 10$). $3 \pmod 3 == 0$ $\rightarrow$ `continue`. Skipped.
  - Iteration 4: `i = 4` ($4 < 10$). $4 \pmod 3 \neq 0$, $4 \ngtr 7$. `count += 4` $\rightarrow$ `count = 7`.
  - Iteration 5: `i = 5` ($5 < 10$). $5 \pmod 3 \neq 0$, $5 \ngtr 7$. `count += 5` $\rightarrow$ `count = 12`.
  - Iteration 6: `i = 6` ($6 < 10$). $6 \pmod 3 == 0$ $\rightarrow$ `continue`. Skipped.
  - Iteration 7: `i = 7` ($7 < 10$). $7 \pmod 3 \neq 0$, $7 \ngtr 7$. `count += 7` $\rightarrow$ `count = 19`.
  - Iteration 8: `i = 8` ($8 < 10$). $8 \pmod 3 \neq 0$. Test `i > 7` ($8 > 7$) evaluates to true $\rightarrow$ `break`!
- Loop exits immediately. `count = 19`.

**Verified Answer**: `19`

---

### Problem 2 (NAT - 2 Marks)
**Question**: What is the value printed by the following program?
```c
#include <stdio.h>
int main(void) {
    int k = 2, total = 0;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
    switch (k) {
        default: total += 10;
        case 1:  total += 20; break;
        case 2:  total += 30;
        case 3:  total += 40; break;
        case 4:  total += 50;
    }
#pragma GCC diagnostic pop
    printf("%d\n", total);
    return 0;
}
```

#### Mechanical Execution Trace:
1. `switch (k)` with `k = 2` matches `case 2`.
2. `total += 30` ($30$).
3. No `break` statement exists at end of `case 2` $\rightarrow$ execution falls through to `case 3`.
4. `case 3`: `total += 40` ($30 + 40 = 70$).
5. `break` statement encountered $\rightarrow$ exits the switch body.
6. Value printed is `70`.

**Verified Answer**: `70`

---

### Problem 3 (NAT - 2 Marks)
**Question**: Consider the nested loop structure:
```c
#include <stdio.h>
int main(void) {
    int sum = 0;
    for (int a = 1; a <= 4; a++) {
        for (int b = a; b <= 4; b += 2) {
            sum += (a * b);
        }
    }
    printf("%d\n", sum);
    return 0;
}
```
What is the final integer value of `sum`?

#### Mechanical Execution Trace:
- $a = 1$: $b \in \{1, 3\}$.
  - $b = 1$: $1 \times 1 = 1$
  - $b = 3$: $1 \times 3 = 3$
  - Partial sum contribution = $4$.
- $a = 2$: $b \in \{2, 4\}$.
  - $b = 2$: $2 \times 2 = 4$
  - $b = 4$: $2 \times 4 = 8$
  - Partial sum contribution = $12$.
- $a = 3$: $b \in \{3\}$.
  - $b = 3$: $3 \times 3 = 9$
  - Partial sum contribution = $9$.
- $a = 4$: $b \in \{4\}$.
  - $b = 4$: $4 \times 4 = 16$
  - Partial sum contribution = $16$.
- Total sum: $4 + 12 + 9 + 16 = 41$.

**Verified Answer**: `41`

---

### Problem 4 (MCQ - 2 Marks)
**Question**: Consider the following C snippet:
```c
#include <stdio.h>
int main(void) {
    int x = 5, y = 10, res = 0;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdangling-else"
    if (x > 0)
        if (y < 5)
            res = 1;
    else
        res = 2;
#pragma GCC diagnostic pop
    printf("%d\n", res);
    return 0;
}
```
What is the output printed?
- (A) `0`
- (B) `1`
- (C) `2`
- (D) `Compilation error due to missing braces`

#### Mechanical Execution Trace:
1. C Grammar Rule: `else` attaches to the inner `if (y < 5)`.
2. Outer condition `x > 0` ($5 > 0$) is true $\rightarrow$ control passes to inner conditional.
3. Inner condition `y < 5` ($10 < 5$) is false $\rightarrow$ inner `else` branch executes.
4. `res` is assigned `2`.

**Verified Answer**: `(C) 2`

---

### Problem 5 (NAT - 2 Marks)
**Question**: How many times does the while loop body execute in the following program?
```c
#include <stdio.h>
int main(void) {
    unsigned int u = 4, iterations = 0;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"
    while (u >= 0) {
        iterations++;
        if (u == 0) break;
        u--;
    }
#pragma GCC diagnostic pop
    printf("%d\n", iterations);
    return 0;
}
```

#### Mechanical Execution Trace:
- Iteration 1: `u = 4 >= 0` (true). `iterations = 1`. `u != 0`. `u` becomes 3.
- Iteration 2: `u = 3 >= 0` (true). `iterations = 2`. `u != 0`. `u` becomes 2.
- Iteration 3: `u = 2 >= 0` (true). `iterations = 3`. `u != 0`. `u` becomes 1.
- Iteration 4: `u = 1 >= 0` (true). `iterations = 4`. `u != 0`. `u` becomes 0.
- Iteration 5: `u = 0 >= 0` (true). `iterations = 5`. `u == 0` is true $\rightarrow$ triggers `break`!
- The loop terminates via the explicit `break` before `u--` can wrap around. Total iterations = `5`.

**Verified Answer**: `5`
