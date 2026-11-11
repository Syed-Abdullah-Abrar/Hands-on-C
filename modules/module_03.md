# Module 03: Functions, Program Structure & Recursion

---

## Authoritative References
- Brian W. Kernighan & Dennis M. Ritchie, *The C Programming Language* (2nd Edition - ANSI C):
  - Chapter 4: Functions and Program Structure (§4.1–§4.11)
- ISO/IEC 9899:1999 (C99 Standard Specification):
  - §6.2.1 Scopes of identifiers
  - §6.2.2 Linkages of identifiers
  - §6.2.4 Storage durations of objects
  - §6.9 External definitions
  - §6.10 Preprocessing directives

---

## 1. First-Principles Theory & Memory Layout

### 1.1 Scope, Storage Duration (Lifetime), and Linkage

In ISO C99, every identifier possesses three orthogonal properties:
1. **Scope**: The lexical region of source code where the identifier is visible (`block`, `function`, `function prototype`, or `file`).
2. **Storage Duration (Lifetime)**: The period during program execution where memory is allocated for the object:
   - *Automatic*: Allocated on stack frame entry; destroyed on frame exit.
   - *Static*: Allocated at program startup in `.data` (initialized) or `.bss` (zero-initialized); persists for entire program run.
   - *Allocated*: Dynamic heap lifetime managed explicitly via `malloc` and `free`.
3. **Linkage**: Determines whether independent references across different scopes or translation units resolve to the same underlying entity:
   - *No Linkage*: Block-scope local variables and formal function parameters.
   - *Internal Linkage*: File-scope identifiers declared with the `static` specifier. Visible strictly within the current translation unit (`.c` file).
   - *External Linkage*: Identifiers declared at file scope without `static`, or declared with `extern`. Resolvable across multiple translation units by the linker.

```
 Identifier Property Matrix:
 +--------------------+-----------+------------------+-----------------------+
 | Declaration        | Scope     | Storage Duration | Linkage               |
 +--------------------+-----------+------------------+-----------------------+
 | int global_var;    | File      | Static (.data)   | External (Global)     |
 | static int s_file; | File      | Static (.bss)    | Internal (Module-only)|
 | void func(void) {  |           |                  |                       |
 |   int auto_var;    | Block     | Automatic (Stack)| None                  |
 |   static int s_loc;| Block     | Static (.bss)    | None                  |
 |   extern int ext_v;| Block     | Static (.data)   | External              |
 | }                  |           |                  |                       |
 +--------------------+-----------+------------------+-----------------------+
```

---

### 1.2 System V AMD64 Calling Convention & Register Allocation

Under the System V AMD64 ABI on Linux x86_64, parameter passing and return mechanics are optimized to minimize memory bus transactions:

```
 Integer / Pointer Register Passing:
   Argument 1: %rdi
   Argument 2: %rsi
   Argument 3: %rdx
   Argument 4: %rcx
   Argument 5: %r8
   Argument 6: %r9
   Argument 7+: Pushed onto execution stack in reverse order (%rsp + 0, %rsp + 8, ...)

 Return Values:
   Integer / Pointer: %rax (and %rdx if returning a 128-bit structure)
   Floating Point:    %xmm0

 Register Preservation Responsibilities:
   Callee-Saved (Preserved across calls):
     %rbx, %rsp, %rbp, %r12, %r13, %r14, %r15
     (The called function must restore these registers before returning)
   Caller-Saved (Clobbered across calls):
     %rax, %rdi, %rsi, %rdx, %rcx, %r8, %r9, %r10, %r11
     (The calling function must spill these registers if values are needed post-call)
```

---

### 1.3 Recursion Activation Tree & Call Stack Evolution

When a function executes recursive calls, each active invocation instantiates an isolated stack frame preserving its parameters, local state, and return address.

```
 Recursive Function Activation Tree for fib(3):
 
                   fib(3)
                  /      \
             fib(2)       fib(1) -> returns 1
            /      \
       fib(1)      fib(0)
       (ret 1)     (ret 0)

 Stack Memory Growth During Deepest Nesting (fib(1) child of fib(2)):
 Higher Addresses
 +-------------------------------------------------------+
 | Frame: main()                                         |
 +-------------------------------------------------------+
 | Frame: fib(3)  [n = 3, ret addr into main]            |
 +-------------------------------------------------------+
 | Frame: fib(2)  [n = 2, ret addr into fib(3)]          |
 +-------------------------------------------------------+
 | Frame: fib(1)  [n = 1, ret addr into fib(2)]          | <--- %rsp (Base case)
 +-------------------------------------------------------+
 Lower Addresses (Stack grows downward)
```

**Mechanical Unwinding Phase**:
As each base case evaluates, control pops frames upward, restoring caller-saved registers and accumulating intermediate values into `%rax`.

---

## 2. K&R Idiomatic Code Analysis

### Snippet 1: Reverse Polish Notation Stack Module (K&R §4.3)

```c
#include <stdio.h>

#define MAXVAL 100

static int sp = 0;
static double val[MAXVAL];

void push(double f) {
    if (sp < MAXVAL) {
        val[sp++] = f;
    } else {
        printf("error: stack full, can't push %g\n", f);
    }
}

double pop(void) {
    if (sp > 0) {
        return val[--sp];
    } else {
        printf("error: stack empty\n");
        return 0.0;
    }
}
```

#### Line-by-Line Execution Analysis:
1. `static int sp = 0;` and `static double val[MAXVAL];`:
   - Declared at file scope with `static`. They have **internal linkage**.
   - No external translation unit can access or modify `sp` or `val` directly, enforcing information hiding and data encapsulation in pure C.
2. In `push`:
   `val[sp++] = f;` stores `f` at index `sp`, then post-increments `sp` by 1.
3. In `pop`:
   `return val[--sp];` pre-decrements `sp` by 1, then retrieves the element now at the top of the stack.

---

### Snippet 2: Recursive Digit Printing (K&R §4.10)

```c
#include <stdio.h>

void printd(int n) {
    if (n < 0) {
        putchar('-');
        n = -n;
    }
    if (n / 10) {
        printd(n / 10);
    }
    putchar(n % 10 + '0');
}
```

#### Step-by-Step Execution Trace for `printd(123)`:
1. `printd(123)`:
   - `123 < 0` is false.
   - `123 / 10 = 12` (non-zero) $\rightarrow$ calls `printd(12)`.
2. `printd(12)`:
   - `12 / 10 = 1` (non-zero) $\rightarrow$ calls `printd(1)`.
3. `printd(1)`:
   - `1 / 10 = 0` (zero) $\rightarrow$ conditional skipped.
   - Executes: `putchar(1 % 10 + '0')` $\rightarrow$ prints character `'1'`.
   - Frame `printd(1)` pops; returns to `printd(12)`.
4. Resume `printd(12)`:
   - Executes: `putchar(12 % 10 + '0')` $\rightarrow$ prints character `'2'`.
   - Frame `printd(12)` pops; returns to `printd(123)`.
5. Resume `printd(123)`:
   - Executes: `putchar(123 % 10 + '0')` $\rightarrow$ prints character `'3'`.
   - Frame `printd(123)` pops. Output sequence: `123`.

---

### Snippet 3: Preprocessor Stringification & Token Pasting (K&R §4.11)

```c
#define STR(x) #x
#define CONCAT(a, b) a##b

int CONCAT(var, 1) = 42;
printf("%s = %d\n", STR(var1), var1);
```

#### Line-by-Line Execution Analysis:
1. `#` (Stringizing Operator): Wraps the macro argument text in quotation marks `"..."`. `STR(var1)` expands to `"var1"`.
2. `##` (Token Pasting Operator): Merges two adjacent tokens into a single lexical token during preprocessing. `CONCAT(var, 1)` expands to the valid identifier token `var1`.

---

## 3. Compiler & Assembly View

### Function Prologue, Epilogue, and Stack Alignment

Consider a standard C function:
```c
int compute_sum(int a, int b) {
    int sum = a + b;
    return sum * 2;
}
```

#### x86_64 Assembly Translation (`gcc -std=c99 -O0 -S`):
```assembly
compute_sum:
    # Prologue: Establish activation frame
    pushq   %rbp                # Save caller frame pointer on stack (subtracts 8 from %rsp)
    movq    %rsp, %rbp          # Set %rbp to current top of stack
    movl    %edi, -20(%rbp)     # Spill parameter a (%edi) into local stack frame
    movl    %esi, -24(%rbp)     # Spill parameter b (%esi) into local stack frame
    
    # Body
    movl    -20(%rbp), %edx
    addl    -24(%rbp), %edx     # %edx = a + b
    movl    %edx, -4(%rbp)      # sum = %edx
    movl    -4(%rbp), %eax      # Load sum into %eax
    addl    %eax, %eax          # sum * 2
    
    # Epilogue: Teardown activation frame
    popq    %rbp                # Restore caller's base frame pointer
    ret                         # Pop return address and jump
```

---

### Tail Call Optimization (TCO)

When the final statement of a function is a recursive call returning the recursive result directly, the compiler transforms the recursion into an unconditional jump loop, executing in $O(1)$ stack space.

```c
uint64_t tail_factorial(uint32_t n, uint64_t acc) {
    if (n <= 1) return acc;
    return tail_factorial(n - 1, n * acc); /* Pure tail call */
}
```

#### Assembly Translation (`gcc -std=c99 -O2 -S`):
```assembly
tail_factorial:
    # n in %edi, acc in %rsi
.L_LOOP:
    cmpl    $1, %edi
    jbe     .L_BASE             # If n <= 1, branch to base return
    imull   %edi, %esi          # acc = n * acc
    decl    %edi                # n = n - 1
    jmp     .L_LOOP             # Unconditional jump: REPLACES 'call' INSTRUCTION!
.L_BASE:
    movq    %rsi, %rax          # Move accumulated result to return register %rax
    ret
```

---

## 4. The GATE Trap Playbook

### Trap 3.1: Static Local Accumulator Across Invocations
```c
int fun(int n) {
    static int x = 0;
    if (n <= 0) return 1;
    if (n > 3) {
        x = n;
        return fun(n - 2) + 2;
    }
    return fun(n - 1) + x;
}
```
- **Root Cause**: `static int x` resides in the `.bss` section, initialized once before `main()` executes. It does NOT get re-initialized on recursive re-entry.
- **Trace for `fun(5)`**:
  - `fun(5)`: `n = 5 > 3` $\rightarrow$ `x = 5`. Returns `fun(3) + 2`.
  - `fun(3)`: `n = 3 <= 3` $\rightarrow$ returns `fun(2) + x`.
  - `fun(2)`: returns `fun(1) + x`.
  - `fun(1)`: returns `fun(0) + x`.
  - `fun(0)`: `n = 0 <= 0` $\rightarrow$ returns `1`.
  - Notice `x` remained `5` across calls $3, 2, 1$.
  - `fun(1) = 1 + 5 = 6`.
  - `fun(2) = 6 + 5 = 11`.
  - `fun(3) = 11 + 5 = 16`.
  - `fun(5) = 16 + 2 = 18`.

---

### Trap 3.2: Macro Operator Precedence Vulnerability
```c
#define SQUARE(x) x * x
int res = SQUARE(2 + 3);
```
- **Observed Behavior**: `res` evaluates to `11`, NOT `25`.
- **Root Cause**: Macros perform pure lexical token substitution before parsing.
- **Execution Trace**:
  - `SQUARE(2 + 3)` expands to: `2 + 3 * 2 + 3`.
  - Multiplication binds tighter than addition: `2 + (3 * 2) + 3 = 2 + 6 + 3 = 11`.
- **Remediation**: Wrap macro parameters and body in parentheses: `#define SQUARE(x) ((x) * (x))`.

---

### Trap 3.3: Macro Argument Multiple Evaluation
```c
#define MAX(a, b) ((a) > (b) ? (a) : (b))
int x = 5, y = 2;
int m = MAX(x++, y++);
```
- **Observed Behavior**: `m = 6`, `x = 7`, `y = 3`.
- **Root Cause**: Macro expands to `((x++) > (y++) ? (x++) : (y++))`.
  - Condition `x++ > y++` evaluates `5 > 2` (true). `x` becomes 6, `y` becomes 3.
  - Ternary selects `x++`: evaluates to 6, then increments `x` to 7.
- **Remediation**: Never pass expressions with side-effects (`++`, `--`) to preprocessor macros.

---

### Trap 3.4: Returning Pointer to Automatic Stack Variable
```c
int *create_array(void) {
    int buf[10];
    for (int i = 0; i < 10; i++) buf[i] = i;
    return buf; /* DANGER: Dangling Pointer! */
}
```
- **Root Cause**: `buf` has automatic storage duration. When `create_array` returns, its stack frame is popped. Any dereference in the caller attempts to read destroyed stack memory (**Undefined Behavior**).

---

### Trap 3.5: Identifier Shadowing in Nested Lexical Blocks
```c
int a = 10;
void test(void) {
    int a = 20;
    {
        int a = 30;
        printf("%d ", a);
    }
    printf("%d\n", a);
}
```
- **Observed Behavior**: Prints `30 20`.
- **Root Cause**: In C99 §6.2.1, inner block declarations shadow identical identifier names in outer enclosing scopes until the inner block exits.

---

### Trap 3.6: Unsequenced Argument Evaluation in Function Calls
```c
void print_two(int a, int b);
int i = 1;
print_two(i++, i++);
```
- **Root Cause**: In ISO C99 §6.5.2.2 and C11 §6.5.2.2, the evaluation order of function arguments is **unspecified**. Passing `i++` multiple times without an intervening sequence point produces **Undefined Behavior**.

---

### Trap 3.7: Linkage Conflict (`static` vs `extern`)
```c
extern int val;
static int val = 10; /* Compilation error in ISO C99 §6.2.2 */
```
- **Root Cause**: ISO C99 §6.2.2 specifies that if an identifier is declared with `extern` followed by `static` within the same translation unit, conflicting linkage produces a compile-time error.

---

## 5. K&R Hands-On Exercises (Compilable C99)

### Exercise 3.1: Recursive Descent Arithmetic Expression Evaluator

**Objective**: Implement a recursive descent parser capable of evaluating integer arithmetic expressions containing `+`, `-`, `*`, `/`, and nested parentheses without dynamic memory allocation.

```c
#include <stdio.h>
#include <ctype.h>

static const char *expr;

static int parse_expression(void);

static int parse_factor(void) {
    while (isspace((unsigned char)*expr)) expr++;
    if (*expr == '(') {
        expr++; /* Consume '(' */
        int val = parse_expression();
        if (*expr == ')') expr++; /* Consume ')' */
        return val;
    }
    int val = 0;
    while (isdigit((unsigned char)*expr)) {
        val = val * 10 + (*expr - '0');
        expr++;
    }
    return val;
}

static int parse_term(void) {
    int val = parse_factor();
    while (1) {
        while (isspace((unsigned char)*expr)) expr++;
        if (*expr == '*') {
            expr++;
            val *= parse_factor();
        } else if (*expr == '/') {
            expr++;
            int divisor = parse_factor();
            val = (divisor != 0) ? (val / divisor) : 0;
        } else {
            break;
        }
    }
    return val;
}

static int parse_expression(void) {
    int val = parse_term();
    while (1) {
        while (isspace((unsigned char)*expr)) expr++;
        if (*expr == '+') {
            expr++;
            val += parse_term();
        } else if (*expr == '-') {
            expr++;
            val -= parse_term();
        } else {
            break;
        }
    }
    return val;
}

int evaluate_expression(const char *s) {
    expr = s;
    return parse_expression();
}

int main(void) {
    const char *test = "3 + 4 * (2 + 1) - 5";
    int res = evaluate_expression(test);
    printf("Result of '%s' = %d\n", test, res);
    return 0;
}
```

---

### Exercise 3.2: Re-entrant String Tokenizer (`safe_strtok`)

**Objective**: Implement a re-entrant, thread-safe string tokenizer similar to POSIX `strtok_r`, maintaining state via an explicit caller pointer rather than internal static memory.

```c
#include <stdio.h>
#include <string.h>

char *safe_strtok(char *str, const char *delim, char **saveptr) {
    char *start;
    if (str != NULL) {
        *saveptr = str;
    }
    if (*saveptr == NULL) {
        return NULL;
    }

    /* Skip leading delimiters */
    while (**saveptr && strchr(delim, **saveptr)) {
        (*saveptr)++;
    }

    if (**saveptr == '\0') {
        *saveptr = NULL;
        return NULL;
    }

    start = *saveptr;
    while (**saveptr && !strchr(delim, **saveptr)) {
        (*saveptr)++;
    }

    if (**saveptr != '\0') {
        **saveptr = '\0';
        (*saveptr)++;
    } else {
        *saveptr = NULL;
    }
    return start;
}

int main(void) {
    char line[] = "GATE,CSE,2026,AIR_1";
    char *save = NULL;
    char *tok = safe_strtok(line, ",", &save);
    while (tok) {
        printf("Token: %s\n", tok);
        tok = safe_strtok(NULL, ",", &save);
    }
    return 0;
}
```

---

### Exercise 3.3: Tail-Recursive Fibonacci with Accumulators

**Objective**: Implement an optimized Fibonacci function utilizing tail recursion and dual accumulators, ensuring execution in constant $O(1)$ stack space under compiler optimization.

```c
#include <stdio.h>
#include <stdint.h>

static uint64_t fib_tail(int n, uint64_t a, uint64_t b) {
    if (n == 0) return a;
    if (n == 1) return b;
    return fib_tail(n - 1, b, a + b); /* Tail call position */
}

uint64_t fibonacci(int n) {
    return fib_tail(n, 0ULL, 1ULL);
}

int main(void) {
    for (int i = 0; i <= 10; i++) {
        printf("Fib(%d) = %lu\n", i, (unsigned long)fibonacci(i));
    }
    return 0;
}
```

---

## 6. GATE CSE Mock Problem Set

### Problem 1 (NAT - 2 Marks)
**Question**: Consider the following C program:
```c
#include <stdio.h>
int fun(int n) {
    static int x = 0;
    if (n <= 0) return 1;
    if (n > 3) {
        x = n;
        return fun(n - 2) + 2;
    }
    return fun(n - 1) + x;
}
int main(void) {
    printf("%d\n", fun(5));
    return 0;
}
```
What decimal integer is printed to standard output?

#### Mechanical Execution Trace:
1. `static int x` resides in `.bss`, initialized to 0 once at program startup.
2. Call `fun(5)`:
   - `n = 5 > 3` $\rightarrow$ `x = 5`.
   - Returns `fun(3) + 2`.
3. Call `fun(3)`:
   - `n = 3 <= 3` $\rightarrow$ returns `fun(2) + x`.
4. Call `fun(2)`:
   - `n = 2 <= 3` $\rightarrow$ returns `fun(1) + x`.
5. Call `fun(1)`:
   - `n = 1 <= 3` $\rightarrow$ returns `fun(0) + x`.
6. Call `fun(0)`:
   - `n = 0 <= 0` $\rightarrow$ returns `1`.
7. Unwind phase:
   - `x` retains value `5` throughout frames $3, 2, 1$.
   - `fun(1) = 1 + 5 = 6`.
   - `fun(2) = 6 + 5 = 11`.
   - `fun(3) = 11 + 5 = 16`.
   - `fun(5) = 16 + 2 = 18`.

**Verified Answer**: `18`

---

### Problem 2 (NAT - 2 Marks)
**Question**: Consider the recursive function:
```c
#include <stdio.h>
int f(int n) {
    if (n <= 0) return 0;
    return (n % 10) + f(n / 10) * 2;
}
int main(void) {
    printf("%d\n", f(235));
    return 0;
}
```
What is the numerical output of this program?

#### Mechanical Execution Trace:
- `f(235) = (235 % 10) + f(23) * 2 = 5 + 2 * f(23)`
- `f(23)  = (23 % 10) + f(2) * 2  = 3 + 2 * f(2)`
- `f(2)   = (2 % 10) + f(0) * 2   = 2 + 2 * f(0)`
- `f(0)   = 0` (base case)
- Backward substitution:
  - `f(2) = 2 + 2 * 0 = 2`
  - `f(23) = 3 + 2 * 2 = 7`
  - `f(235) = 5 + 2 * 7 = 19`

**Verified Answer**: `19`

---

### Problem 3 (MCQ - 2 Marks)
**Question**: What does the following program print?
```c
#include <stdio.h>
#define MULT(x, y) x * y
int main(void) {
    int m = MULT(2 + 3, 4 + 1);
    printf("%d\n", m);
    return 0;
}
```
- (A) `25`
- (B) `15`
- (C) `20`
- (D) `19`

#### Mechanical Execution Trace:
1. Macro replaces tokens textually: `MULT(2 + 3, 4 + 1)` $\rightarrow$ `2 + 3 * 4 + 1`.
2. Multiplication has higher precedence than addition:
   - `3 * 4 = 12`.
   - `2 + 12 + 1 = 15`.

**Verified Answer**: `(B) 15`

---

### Problem 4 (NAT - 2 Marks)
**Question**: Consider the following recursive program:
```c
#include <stdio.h>
static int count = 0;
void tree(int n) {
    count++;
    if (n > 1) {
        tree(n - 1);
        tree(n - 2);
    }
}
int main(void) {
    tree(4);
    printf("%d\n", count);
    return 0;
}
```
What is the final value of `count` printed?

#### Mechanical Execution Trace:
Let $C(n)$ be the total calls made to `tree(n)`:
- If $n \le 1$: $C(0) = 1, C(1) = 1$.
- If $n > 1$: $C(n) = 1 + C(n - 1) + C(n - 2)$.
- Compute bottom-up:
  - $C(2) = 1 + C(1) + C(0) = 1 + 1 + 1 = 3$.
  - $C(3) = 1 + C(2) + C(1) = 1 + 3 + 1 = 5$.
  - $C(4) = 1 + C(3) + C(2) = 1 + 5 + 3 = 9$.

**Verified Answer**: `9`

---

### Problem 5 (MCQ - 2 Marks)
**Question**: Which of the following statements regarding storage classes and linkage in ISO C99 is FALSE?
- (A) A variable declared `static` inside a function retains its value across function calls.
- (B) An identifier declared `extern` inside a function block has external linkage.
- (C) A file-scope variable declared `static` can be accessed by functions in other translation units using `extern`.
- (D) Global variables not explicitly initialized are automatically initialized to zero.

#### Mechanical Trace:
- (A) is true: block-scope static variables have static storage duration.
- (B) is true: block-scope `extern` denotes external linkage.
- (C) is FALSE: file-scope `static` restricts visibility strictly to the current translation unit (internal linkage); referencing it via `extern` in another translation unit produces a linker error.
- (D) is true: static duration objects are guaranteed zero-initialized in `.bss`.

**Verified Answer**: `(C)`
