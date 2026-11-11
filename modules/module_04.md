# Module 04: Pointers & Arrays — The Core of C

---

## Authoritative References
- Brian W. Kernighan & Dennis M. Ritchie, *The C Programming Language* (2nd Edition - ANSI C):
  - Chapter 5: Pointers and Arrays (§5.1–§5.6)
- ISO/IEC 9899:1999 (C99 Standard Specification):
  - §6.3.2.1 Lvalues, arrays, and function designators (Array decay rules)
  - §6.5.2.1 Array subscripting
  - §6.5.3.2 Address and indirection operators
  - §6.5.6 Additive operators (Pointer arithmetic and `ptrdiff_t`)

---

## 1. First-Principles Theory & Memory Layout

### 1.1 Pointers, Addresses, and Scaling Arithmetic

A pointer is a scalar object holding the virtual memory address of another variable or array element. On modern 64-bit architectures, all pointers occupy exactly 8 bytes of storage.

#### Pointer Arithmetic & Scaling Principle:
Let `T *p` be a pointer to type `T`, and `i` be an integer offset. When evaluating `p + i` or `p - i`, the address is scaled by the size of the referenced type:
$$\text{Address}(p + i) = \text{Address}(p) + \Big(i \times \text{sizeof}(T)\Big)$$

#### Pointer Subtraction & `ptrdiff_t`:
If `p1` and `p2` point to elements of the **same array object** (or one past the end), subtracting them yields the number of elements separating them, NOT the raw byte distance:
$$\text{Difference} = \frac{\text{Address}(p2) - \text{Address}(p1)}{\text{sizeof}(T)}$$
The return type of pointer subtraction is `ptrdiff_t` (defined in `<stddef.h>`), a signed integer type.

```
 Memory Layout of 32-bit Integer Array: int a[4] starting at 0x2000
 
 Byte Addr: 0x2000     0x2004     0x2008     0x200C     0x2010
            +----------+----------+----------+----------+
 Element:   |  a[0]    |  a[1]    |  a[2]    |  a[3]    | [One past end]
            +----------+----------+----------+----------+
 Value:     |    10    |    20    |    30    |    40    |
            +----------+----------+----------+----------+
 Pointers:   ^          ^                                ^
             |          |                                |
             p = &a[0]  p + 1                            &a + 1 (Skips 16 bytes!)
             (Type: int*)                                (Type: int (*)[4])
```

---

### 1.2 The Array-Pointer Equivalence Invariance

In ISO C99, an expression of array type `T[N]` automatically **decays** into a pointer to its first element (`T *`), except in three specific language contexts:
1. When passed as operand to `sizeof`: `sizeof(a)` evaluates to the total byte footprint of the entire array ($N \times \text{sizeof}(T)$).
2. When passed as operand to unary `&`: `&a` yields a pointer to the entire array of type `T (*)[N]`.
3. When initialized with a string literal: `char str[] = "text";`.

#### The Subscript Equivalence Theorem (C99 §6.5.2.1):
By standard definition:
$$a[i] \iff *(a + i) \iff *(i + a) \iff i[a]$$
Because integer addition is commutative, the syntax `i[a]` is fully valid in C and compiles to the exact same machine code as `a[i]`.

---

## 2. K&R Idiomatic Code Analysis

### Snippet 1: Canonical String Copy Loop (K&R §5.3)

```c
void strcpy(char *s, const char *t) {
    while ((*s++ = *t++) != '\0')
        ;
}
```

Or Kernighan & Ritchie's famously terse idiom:
```c
void strcpy_kr(char *s, const char *t) {
    while (*s++ = *t++)
        ;
}
```

#### Line-by-Line Execution Analysis:
1. **Operator Precedence**: Postfix increment `++` (level 2) has higher precedence than unary dereference `*` (level 3).
2. The expression `*s++` evaluates as `*(s++)`:
   - It fetches the memory address currently in `s` for dereferencing.
   - It post-increments `s` to point to the next contiguous byte.
3. **Assignment Expression Value**: In C, the assignment expression `*s = *t` evaluates to the character copied into `*s`.
4. **Loop Termination**: When the null terminator `'\0'` (numeric value `0`) is copied from `*t` into `*s`, the assignment yields `0`, which evaluates to false in the while loop test.
5. **Guarantee**: The null terminator is guaranteed to be transferred to the destination string before loop termination.

---

### Snippet 2: Pointer-based `strcmp` (K&R §5.4)

```c
int strcmp(const char *s, const char *t) {
    for ( ; *s == *t; s++, t++) {
        if (*s == '\0') {
            return 0;
        }
    }
    return *(const unsigned char *)s - *(const unsigned char *)t;
}
```

#### Line-by-Line Execution Analysis:
1. Parallel Traversal: Advances both pointers as long as the dereferenced characters match.
2. If `*s == '\0'` occurs while `*s == *t`, both strings have ended simultaneously with identical prefixes, returning `0`.
3. **Mandatory Unsigned Cast**: ISO C99 §7.21.4 dictates that all character comparisons in string library functions treat characters as `unsigned char`. If characters were left as signed on architectures where `char` is signed, characters with ASCII $\ge 128$ (e.g. `0xFF`) would evaluate to negative values ($-1$), corrupting lexicographical ordering.

---

## 3. Compiler & Assembly View

### Translating Array Subscripting into x86_64 SIB Addressing

```c
int fetch_element(const int *arr, int index) {
    return arr[index];
}
```

#### x86_64 Assembly Translation (`gcc -std=c99 -O1 -S`):
```assembly
fetch_element:
    # arr passed in %rdi (64-bit base address), index in %esi (32-bit integer)
    movslq  %esi, %rsi                  # Sign-extend 32-bit index to 64-bit in %rsi
    movl    (%rdi, %rsi, 4), %eax       # Base=%rdi, Index=%rsi, Scale=4 (sizeof(int))
    ret                                 # Return element in %eax
```

#### The Scale-Index-Base (SIB) Hardware Mechanism:
- Effective Address Formula: $\text{Base} + (\text{Index} \times \text{Scale}) + \text{Displacement}$.
- Hardware Supported Scales: $1, 2, 4, 8$ bytes (matching `char`, `short`, `int`/`float`, `long`/`double`/pointers).
- The CPU calculates the address and loads the 4-byte integer from memory in a single hardware cycle.

---

## 4. The GATE Trap Playbook

### Trap 4.1: Pointer Increment & Dereference Precedence Variations
Given `int arr[] = {10, 20, 30}; int *p = arr;`:

| Expression | Evaluation Order | Value Yielded | Resulting Pointer State | Array Contents |
|---|---|---|---|---|
| `*p++` | `*(p++)` | $10$ (original element) | `p` advances to `arr[1]` | `{10, 20, 30}` |
| `*++p` | `*(++p)` | $20$ (next element) | `p` advances to `arr[1]` | `{10, 20, 30}` |
| `++*p` | `++(*p)` | $11$ (incremented element)| `p` unchanged (`arr[0]`) | `{11, 20, 30}` |
| `(*p)++` | `(*p)++` | $10$ (original element) | `p` unchanged (`arr[0]`) | `{11, 20, 30}` |

---

### Trap 4.2: String Literal Mutation (Read-Only Segmentation Fault)
```c
char *s1 = "hello";
s1[0] = 'H'; /* CRASH: Segmentation Fault! */

char s2[] = "hello";
s2[0] = 'H'; /* Valid: Modifies stack memory */
```
- **Root Cause**:
  - `s1` points directly to the string literal stored in the `.rodata` (Read-Only Data) segment of the executable. Writing to write-protected pages triggers a hardware MMU page fault.
  - `s2[]` allocates 6 bytes on the automatic stack frame and copies the characters `"hello\0"` into writable stack memory.

---

### Trap 4.3: Array Decay and `sizeof` in Function Parameter Scope
```c
void inspect(int arr[10]) {
    printf("%zu\n", sizeof(arr));
}
```
- **Observed Output**: Prints `8` on 64-bit systems (NOT `40`).
- **Root Cause**: In C99 §6.7.5.3, any parameter declared as an array type `T[N]` is automatically adjusted by the compiler to a pointer type `T *`. `sizeof(arr)` evaluates to `sizeof(int *)` ($8$ bytes).

---

### Trap 4.4: The `&arr + 1` vs `arr + 1` Step Size Trap
```c
int a[5] = {1, 2, 3, 4, 5};
int *ptr = (int *)(&a + 1);
printf("%d\n", *(ptr - 1));
```
- **Observed Behavior**: Prints `5`.
- **Root Cause**:
  - `a` decays to `int *`. `a + 1` steps by $1 \times \text{sizeof}(int) = 4$ bytes $\rightarrow$ points to `a[1]`.
  - `&a` has type `int (*)[5]` (pointer to array of 5 ints). `&a + 1` steps by $\text{sizeof}(a) = 5 \times 4 = 20$ bytes $\rightarrow$ points immediately past the entire array.
  - Casting back to `int *ptr` and subtracting 1 shifts backward by 4 bytes, pointing to `a[4]` ($5$).

---

### Trap 4.5: Subtraction of Pointers to Different Objects
```c
int a[5], b[5];
ptrdiff_t diff = &a[3] - &b[1]; /* Undefined Behavior! */
```
- **Root Cause**: ISO C99 §6.5.6 explicitly dictates: "When two pointers are subtracted, both shall point to elements of the same array object, or one past the last element of the array object." Subtracting pointers to unrelated objects is **Undefined Behavior**.

---

### Trap 4.6: Commutative Indexing Syntax `i[a]`
```c
int arr[3] = {100, 200, 300};
printf("%d\n", 2[arr]);
```
- **Observed Behavior**: Prints `300`.
- **Root Cause**: `2[arr]` is defined as `*(2 + arr) == *(arr + 2) == arr[2]`.

---

### Trap 4.7: One-Past-The-End Pointer Bounds
```c
int arr[5];
int *p = arr + 5;   /* Valid in C99: One past the end */
*p = 10;            /* Undefined Behavior: Cannot dereference! */
int *bad = arr + 6; /* Undefined Behavior: Cannot even compute > 1-past-end! */
```

---

## 5. K&R Hands-On Exercises (Compilable C99)

### Exercise 4.1: Pointer-based `strend(s, t)` (K&R Ex 5-4)

**Objective**: Write function `strend(s, t)` that returns 1 if the string `t` occurs at the end of string `s`, and 0 otherwise, implemented entirely with pointers.

```c
#include <stdio.h>
#include <string.h>
#include <stddef.h>

int strend(const char *s, const char *t) {
    const char *s_end = s + strlen(s);
    const char *t_end = t + strlen(t);
    ptrdiff_t t_len = t_end - t;

    if (t_len > (s_end - s)) {
        return 0;
    }

    s_end -= t_len;
    while (*s_end != '\0' && *t != '\0') {
        if (*s_end++ != *t++) {
            return 0;
        }
    }
    return 1;
}

int main(void) {
    printf("strend(\"gate_cse_2026\", \"2026\"): %d\n", strend("gate_cse_2026", "2026"));
    printf("strend(\"gate_cse_2026\", \"2025\"): %d\n", strend("gate_cse_2026", "2025"));
    printf("strend(\"c\", \"c_language\"):      %d\n", strend("c", "c_language"));
    return 0;
}
```

---

### Exercise 4.2: In-Place Array Reversal using Dual Pointers

**Objective**: Reverse an integer array in place using boundary pointers without index variables.

```c
#include <stdio.h>

void reverse_int_array(int *start, int *end) {
    while (start < end) {
        int temp = *start;
        *start++ = *end;
        *end-- = temp;
    }
}

int main(void) {
    int arr[] = {10, 20, 30, 40, 50};
    int n = (int)(sizeof(arr) / sizeof(arr[0]));

    reverse_int_array(arr, arr + n - 1);

    for (int i = 0; i < n; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");
    return 0;
}
```

---

### Exercise 4.3: Overlap-Aware Memory Copy (`my_memmove`)

**Objective**: Implement `my_memmove` handling overlapping source and destination memory buffers safely.

```c
#include <stdio.h>
#include <stddef.h>

void *my_memmove(void *dest, const void *src, size_t n) {
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;

    if (d == s || n == 0) {
        return dest;
    }

    if (d < s) {
        /* Forward copy: safe when dest is before src */
        for (size_t i = 0; i < n; i++) {
            d[i] = s[i];
        }
    } else {
        /* Backward copy: safe when dest overlaps after src */
        for (size_t i = n; i > 0; i--) {
            d[i - 1] = s[i - 1];
        }
    }
    return dest;
}

int main(void) {
    char str[] = "1234567890";
    /* Shift overlapping region right by 2 bytes */
    my_memmove(str + 2, str, 6);
    printf("Overlapped result: %s\n", str);
    return 0;
}
```

---

## 6. GATE CSE Mock Problem Set

### Problem 1 (NAT - 2 Marks)
**Question**: What is the final value of `*p + v1 + v2 + v3 + v4` after executing the following program?
```c
#include <stdio.h>
int main(void) {
    int arr[] = {10, 20, 30, 40, 50};
    int *p = arr;
    int v1 = *p++;
    int v2 = *++p;
    int v3 = ++*p;
    int v4 = (*p)++;
    printf("%d\n", *p + v1 + v2 + v3 + v4);
    return 0;
}
```

#### Mechanical Execution Trace:
1. `arr = {10, 20, 30, 40, 50}`. `p = &arr[0]`.
2. `v1 = *p++`:
   - Evaluates current `*p` ($10$).
   - `p` post-increments to `&arr[1]`.
   - `v1 = 10`.
3. `v2 = *++p`:
   - `p` pre-increments to `&arr[2]`.
   - Evaluates `*p` (`arr[2] = 30`).
   - `v2 = 30`.
4. `v3 = ++*p`:
   - Pre-increments `arr[2]` from $30$ to $31$.
   - `v3 = 31`.
5. `v4 = (*p)++`:
   - Evaluates current `*p` ($31$).
   - Post-increments `arr[2]` from $31$ to $32$.
   - `v4 = 31`.
6. Final state of `*p` is `arr[2] = 32`.
7. Total sum: `*p + v1 + v2 + v3 + v4` = $32 + 10 + 30 + 31 + 31 = 134$.

**Verified Answer**: `134`

---

### Problem 2 (NAT - 2 Marks)
**Question**: What is the integer output printed by the following program?
```c
#include <stdio.h>
int main(void) {
    int a[5] = {1, 2, 3, 4, 5};
    int *ptr = (int *)(&a + 1);
    printf("%d\n", *(a + 1) + *(ptr - 1));
    return 0;
}
```

#### Mechanical Execution Trace:
1. `a + 1` evaluates to `&a[1]`. `*(a + 1)` yields `a[1] = 2`.
2. `&a` has type pointer to array of 5 integers (`int (*)[5]`).
3. `&a + 1` advances by $5 \times \text{sizeof}(int) = 20$ bytes, pointing immediately past `a[4]`.
4. `(int *)(&a + 1)` casts this address to `int *ptr`.
5. `ptr - 1` steps backward by $1 \times \text{sizeof}(int) = 4$ bytes, pointing to `a[4]`.
6. `*(ptr - 1)` yields `a[4] = 5`.
7. Expression sum: $2 + 5 = 7$.

**Verified Answer**: `7`

---

### Problem 3 (NAT - 2 Marks)
**Question**: Consider the following array and pointer setup:
```c
#include <stdio.h>
#include <stddef.h>
int main(void) {
    int b[10] = {0};
    int *p1 = &b[2];
    int *p2 = &b[7];
    ptrdiff_t diff = p2 - p1;
    printf("%td\n", diff);
    return 0;
}
```
What decimal integer is printed?

#### Mechanical Execution Trace:
1. `p2` points to element index 7; `p1` points to element index 2.
2. By C99 §6.5.6, pointer subtraction calculates:
   $$\text{diff} = \frac{\text{Address}(p2) - \text{Address}(p1)}{\text{sizeof}(int)} = \frac{(\text{Base} + 7 \times 4) - (\text{Base} + 2 \times 4)}{4} = \frac{28 - 8}{4} = 5$$
3. Result printed is `5`.

**Verified Answer**: `5`

---

### Problem 4 (MCQ - 2 Marks)
**Question**: Consider the following C declarations:
```c
char *p = "Gate2026";
char a[] = "Gate2026";
```
Which of the following operations will trigger Undefined Behavior (or crash) during execution?
- (A) `printf("%c", *(p + 3));`
- (B) `a[3] = 'E';`
- (C) `p[3] = 'E';`
- (D) `p = a;`

#### Mechanical Trace:
- (A) Reads byte at offset 3 from string literal in `.rodata`: valid read.
- (B) Writes into stack-allocated array `a`: valid write.
- (C) Attempts to write into read-only memory segment `.rodata` pointed to by `p`: Undefined Behavior (Segmentation Fault).
- (D) Modifies pointer `p` to point to array `a`: valid.

**Verified Answer**: `(C)`

---

### Problem 5 (NAT - 2 Marks)
**Question**: Consider the program:
```c
#include <stdio.h>
int main(void) {
    int c[] = {100, 200, 300, 400};
    int *cp = c;
    int res = 2[c] + 1[cp] + *(cp + 3);
    printf("%d\n", res);
    return 0;
}
```
What integer is printed to standard output?

#### Mechanical Execution Trace:
1. `2[c]` $\iff *(2 + c) \iff c[2] = 300$.
2. `1[cp]` $\iff *(1 + cp) \iff cp[1] = 200$.
3. `*(cp + 3)` $\iff c[3] = 400$.
4. Total sum: $300 + 200 + 400 = 900$.

**Verified Answer**: `900`
