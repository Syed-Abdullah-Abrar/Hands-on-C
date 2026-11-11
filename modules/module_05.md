# Module 05: Advanced Pointers & Complex Declarations

---

## Authoritative References
- Brian W. Kernighan & Dennis M. Ritchie, *The C Programming Language* (2nd Edition - ANSI C):
  - Chapter 5: Pointers and Arrays (§5.7–§5.12)
- ISO/IEC 9899:1999 (C99 Standard Specification):
  - §6.7.5 Declarators
  - §6.7.5.1 Pointer declarators
  - §6.7.5.2 Array declarators
  - §6.7.5.3 Function declarators (including function pointers)
  - §6.7.6 Type names

---

## 1. First-Principles Theory & Memory Layout

### 1.1 Multidimensional Arrays vs Arrays of Pointers

In ISO C99, true multidimensional arrays are flattened into a single contiguous block of memory allocated in **Row-Major Order**:

```
 2D Contiguous Array: int M[2][3] starting at base address 0x3000
 Offset:     0      4      8     12     16     20  (bytes)
          +------+------+------+------+------+------+
 Element: |M[0][0|M[0][1|M[0][2|M[1][0|M[1][1|M[1][2|
          +------+------+------+------+------+------+
 Address: 0x3000 0x3004 0x3008 0x300C 0x3010 0x3014

 Mapping Formula for 2D Array M[R][C]:
   Address(M[i][j]) = Base + (i * C + j) * sizeof(Type)

 Type Hierarchy:
   Type of M:       int [2][3]
   Type of M[i]:    int [3] (decays to int *)
   Type of &M:      int (*)[2][3]
```

#### Contrast: Array of Pointers (Ragged / Jagged Array) `int *P[2]`:
An array of pointers occupies 16 bytes on 64-bit platforms (two 8-byte pointer variables). Each pointer can reference an independent, non-contiguous heap or stack buffer:

```
 P[0] (0x4000) -------> [ int | int | int | int ] (Buffer A in Heap)
 P[1] (0x4008) -------> [ int | int ]             (Buffer B in Heap)
 
 Dereference Mechanics:
   P[i][j] evaluates as *(*(P + i) + j).
   1. Fetch pointer P[i] from memory (1st memory access).
   2. Fetch integer at offset j from that pointer (2nd memory access).
```

---

### 1.2 The Clockwise / Spiral Rule for Complex C Declarations

To parse any complex C declaration without ambiguity:
1. Start at the identifier name.
2. Move clockwise (spiral) to the right: look for `[]` (array of) or `()` (function returning).
3. Upon encountering a closing parenthesis `)` or semicolon `;`, reverse direction and spiral to the left: look for `*` (pointer to) or type qualifiers (`const`, `volatile`).
4. Repeat spiraling outward through enclosing parenthesized groups until the fundamental base type is reached.

```
 Spiral Walkthrough 1: int (*p)[10]
   1. Start at 'p':        "p is a..."
   2. Right is ')', so go left to '*': "...pointer to..."
   3. Exit parens, go right to '[10]': "...array of 10..."
   4. Go left to 'int':     "...integers."
   Result: p is a pointer to an array of 10 integers.

 Spiral Walkthrough 2: int *p[10]
   1. Start at 'p':        "p is an..."
   2. Go right to '[10]':  "...array of 10..."
   3. Go left to '*':      "...pointers to..."
   4. Go left to 'int':    "...integers."
   Result: p is an array of 10 pointers to integers.

 Spiral Walkthrough 3: char (*(*x())[])()
   1. Start at 'x':        "x is a..."
   2. Right to '()':       "...function returning..."
   3. Left to '*':         "...pointer to..."
   4. Right to '[]':       "...array of..."
   5. Left to '*':         "...pointers to..."
   6. Right to '()':       "...functions returning..."
   7. Left to 'char':      "...char."
   Result: x is a function returning a pointer to an array of pointers to functions returning char.
```

---

### 1.3 Function Pointers & Dynamic Dispatch

In the C compilation model, function names represent the starting address of executable machine instructions located in the `.text` segment:
- The type of a function pointer encapsulates its parameter types and return type.
- Invocation: If `int (*op)(int, int)` points to `add`, both `(*op)(a, b)` and `op(a, b)` are semantically equivalent in C99.
- Dispatch Tables: Arrays of function pointers allow $O(1)$ polymorphic dispatch without nested switch statements.

---

## 2. K&R Idiomatic Code Analysis

### Snippet 1: Array of Pointers for Line Sorting (K&R §5.6)

```c
#include <stdio.h>

#define MAXLINES 5000
char *lineptr[MAXLINES];

void writelines(char *lineptr[], int nlines) {
    while (nlines-- > 0) {
        printf("%s\n", *lineptr++);
    }
}
```

#### Line-by-Line Execution Analysis:
1. `char *lineptr[MAXLINES];`:
   An array of 5000 pointers to `char`. Each element holds the starting memory address of an independent, variable-length text line.
2. In `writelines(char *lineptr[], int nlines)`:
   The array parameter `lineptr[]` decays into a pointer-to-pointer (`char **lineptr`).
3. `*lineptr++`:
   - Postfix `++` increments the `char **` pointer to point to the next 8-byte pointer element.
   - The unary dereference `*` retrieves the `char *` string pointer stored at the current slot.
   - `printf("%s\n", ...)` prints the string until reaching `'\0'`.

---

### Snippet 2: Generic Function Pointer Sorting (K&R §5.11)

```c
void my_qsort(void *v[], int left, int right,
              int (*comp)(const void *, const void *)) {
    int i, last;
    void swap(void *v[], int, int);

    if (left >= right) return;
    swap(v, left, (left + right) / 2);
    last = left;
    for (i = left + 1; i <= right; i++) {
        if ((*comp)(v[i], v[left]) < 0) {
            swap(v, ++last, i);
        }
    }
    swap(v, left, last);
    my_qsort(v, left, last - 1, comp);
    my_qsort(v, last + 1, right, comp);
}
```

#### Line-by-Line Execution Analysis:
1. `int (*comp)(const void *, const void *)`:
   Declares `comp` as a pointer to a comparison function returning `int` and receiving two generic `const void *` addresses.
2. `(*comp)(v[i], v[left])`:
   Calls the comparison function dynamically at runtime through its address, establishing full decoupling between sorting logic and element types.

---

## 3. Compiler & Assembly View

### Indirect Function Call via Register

```c
int execute_op(int (*operation)(int, int), int x, int y) {
    return operation(x, y);
}
```

#### x86_64 Assembly Translation (`gcc -std=c99 -O1 -S`):
```assembly
execute_op:
    # Calling convention: operation in %rdi, x in %esi, y in %edx
    movq    %rdi, %rax          # Move function pointer address to %rax
    movl    %esi, %edi          # Move 1st numeric arg x into %edi
    movl    %edx, %esi          # Move 2nd numeric arg y into %esi
    call    *%rax               # Indirect call through %rax!
    ret                         # Return value from operation is already in %eax
```

**Key Assembly Invariant**:
The `call *%rax` instruction fetches the target address from register `%rax`, pushes the return address onto the stack, and transfers `%rip` to the target function.

---

### 2D Array Row-Major Assembly Indexing

```c
int get_grid_value(int matrix[4][8], int row, int col) {
    return matrix[row][col];
}
```

#### x86_64 Assembly Translation (`gcc -std=c99 -O1 -S`):
```assembly
get_grid_value:
    # matrix in %rdi, row in %esi, col in %edx
    movslq  %esi, %rsi          # Sign-extend row index to 64 bits
    movslq  %edx, %rdx          # Sign-extend col index to 64 bits
    salq    $3, %rsi            # row * 8 (columns = 8)
    addq    %rsi, %rdx          # (row * 8) + col
    movl    (%rdi, %rdx, 4), %eax # Load 4-byte integer from Base + FlatIndex * 4
    ret
```

**Mechanical Analysis**:
The compiler computes `(row * 8) + col` using a bitwise left shift `salq $3, %rsi` (since $2^3 = 8$), followed by an addition, mapping 2D coordinates into a 1D address offset without integer multiplication.

---

## 4. The GATE Trap Playbook

### Trap 5.1: `int *p[10]` vs `int (*p)[10]`
- `int *p[10]`: Array of 10 pointers to `int`. Total memory footprint on 64-bit Linux = $10 \times 8 = 80$ bytes. `p + 1` advances by 8 bytes.
- `int (*p)[10]`: A single pointer to an array of 10 integers. Memory footprint = 8 bytes. `p + 1` advances by $10 \times \text{sizeof}(int) = 40$ bytes!

---

### Trap 5.2: Incompatible 2D Array Passing (`int **` vs `int (*)[C]`)
```c
void process_matrix(int **m);
int A[3][4];
process_matrix(A); /* COMPILER WARNING & RUNTIME CRASH! */
```
- **Root Cause**:
  - `A` decays to `int (*)[4]` (pointer to row of 4 integers).
  - `process_matrix` expects `int **` (pointer to a pointer).
  - When `process_matrix` evaluates `m[0][0]`, it treats the integer value at `A[0][0]` as a virtual pointer address and attempts to dereference it, causing an immediate **Segmentation Fault**.

---

### Trap 5.3: Function Returning Pointer vs Function Pointer
- `int *f(int)`: Function taking `int` and returning a pointer to `int` (`int *`).
- `int (*f)(int)`: Pointer variable pointing to a function taking `int` and returning `int`.

---

### Trap 5.4: Command-Line `argv` Pointer Arithmetic
```c
/* Suppose argv points to {"./prog", "alpha", "beta", NULL} */
printf("%s ", *++argv);       /* Prints "alpha" */
printf("%c ", **argv);         /* Prints 'a' */
printf("%s\n", *argv + 1);     /* Prints "lpha" */
```
- **Execution Trace**:
  - `++argv` advances `argv` from `./prog` to `argv[1]` (`"alpha"`).
  - `*argv` is pointer to `"alpha"`.
  - `**argv` dereferences first character: `'a'`.
  - `*argv + 1` advances string pointer by 1 byte: `"lpha"`.

---

### Trap 5.5: `void *` Pointer Arithmetic
```c
void *ptr = malloc(100);
ptr = ptr + 1; /* ILLEGAL IN STRICT ISO C99! */
```
- **Root Cause**: In ISO C99 §6.5.6, addition is defined only on pointers to complete object types. `void` is an incomplete type with no size. (GNU GCC permits it as an extension treating `sizeof(void) == 1`, but strict `-pedantic` flags produce a compiler error).
- **Remediation**: Cast to `char *` or `uint8_t *` before arithmetic: `(char *)ptr + 1`.

---

### Trap 5.6: `const` Pointer Qualifiers
- `const int *p`: Pointer to constant `int`. The integer value is read-only; pointer `p` can be reassigned.
- `int * const p`: Constant pointer to `int`. The integer value can be modified; pointer `p` cannot be reassigned.
- `const int * const p`: Constant pointer to constant `int`. Neither can be modified.

---

### Trap 5.7: Multidimensional Array Incomplete Parameter Bounds
```c
void test1(int arr[][]);   /* ILLEGAL: Compiler error! */
void test2(int arr[][5]);  /* LEGAL in C99 */
```
- **Root Cause**: The compiler must know the column width ($5$) to calculate row strides: $\text{Offset} = (i \times 5 + j) \times \text{sizeof}(int)$. Omitting the second dimension makes offset calculation impossible.

---

## 5. K&R Hands-On Exercises (Compilable C99)

### Exercise 5.1: Generic In-Place Array Quicksort (`generic_sort`)

**Objective**: Implement a generic polymorphic quicksort routine operating on raw byte addresses using function pointers and dynamic element swapping.

```c
#include <stdio.h>
#include <stddef.h>

static void swap_memory(unsigned char *a, unsigned char *b, size_t size) {
    while (size--) {
        unsigned char tmp = *a;
        *a++ = *b;
        *b++ = tmp;
    }
}

void generic_sort(void *base, size_t num_elements, size_t elem_size,
                  int (*compar)(const void *, const void *)) {
    if (num_elements <= 1) return;
    unsigned char *arr = (unsigned char *)base;
    size_t last = 0;

    for (size_t i = 1; i < num_elements; i++) {
        if (compar(arr + i * elem_size, arr) < 0) {
            last++;
            swap_memory(arr + last * elem_size, arr + i * elem_size, elem_size);
        }
    }
    swap_memory(arr, arr + last * elem_size, elem_size);

    generic_sort(arr, last, elem_size, compar);
    generic_sort(arr + (last + 1) * elem_size, num_elements - last - 1, elem_size, compar);
}

static int compare_ints(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

int main(void) {
    int data[] = {42, 12, 88, 3, 99, 1};
    size_t n = sizeof(data) / sizeof(data[0]);

    generic_sort(data, n, sizeof(int), compare_ints);

    for (size_t i = 0; i < n; i++) {
        printf("%d ", data[i]);
    }
    printf("\n");
    return 0;
}
```

---

### Exercise 5.2: Declaration Type Classifier

**Objective**: Programmatically verify Spiral Rule declaration mappings for common C declarator patterns.

```c
#include <stdio.h>

typedef enum {
    TYPE_BASIC_INT,
    TYPE_PTR_INT,
    TYPE_ARR_PTR,
    TYPE_PTR_ARR,
    TYPE_FUNC_PTR
} DeclaratorKind;

const char *describe_declarator(DeclaratorKind kind, int size) {
    static char desc[128];
    switch (kind) {
        case TYPE_BASIC_INT: return "int: scalar integer";
        case TYPE_PTR_INT:   return "int *: pointer to integer";
        case TYPE_ARR_PTR:
            snprintf(desc, sizeof(desc), "int *[%d]: array of %d pointers to integer", size, size);
            return desc;
        case TYPE_PTR_ARR:
            snprintf(desc, sizeof(desc), "int (*)[%d]: pointer to array of %d integers", size, size);
            return desc;
        case TYPE_FUNC_PTR:  return "int (*)(int, int): pointer to function returning integer";
        default:             return "unknown";
    }
}

int main(void) {
    printf("%s\n", describe_declarator(TYPE_PTR_INT, 0));
    printf("%s\n", describe_declarator(TYPE_ARR_PTR, 10));
    printf("%s\n", describe_declarator(TYPE_PTR_ARR, 10));
    printf("%s\n", describe_declarator(TYPE_FUNC_PTR, 0));
    return 0;
}
```

---

### Exercise 5.3: Dynamically Allocated Contiguous 2D Matrix

**Objective**: Implement a dynamically allocated 2D matrix guaranteeing cache-friendly contiguous data layout while enabling standard `matrix[i][j]` double-subscripting syntax.

```c
#include <stdio.h>
#include <stdlib.h>

int **create_matrix_2d(size_t rows, size_t cols) {
    int **row_ptrs = malloc(rows * sizeof(int *));
    if (!row_ptrs) return NULL;

    int *data = malloc(rows * cols * sizeof(int));
    if (!data) {
        free(row_ptrs);
        return NULL;
    }

    for (size_t i = 0; i < rows; i++) {
        row_ptrs[i] = data + (i * cols);
    }
    return row_ptrs;
}

void free_matrix_2d(int **matrix) {
    if (matrix) {
        free(matrix[0]); /* Free contiguous data block */
        free(matrix);    /* Free row pointer index table */
    }
}

int main(void) {
    size_t rows = 3, cols = 4;
    int **M = create_matrix_2d(rows, cols);
    if (!M) return 1;

    for (size_t i = 0; i < rows; i++) {
        for (size_t j = 0; j < cols; j++) {
            M[i][j] = (int)(i * 10 + j);
        }
    }

    printf("M[2][3] = %d\n", M[2][3]);
    printf("Contiguous address check: M[1][0] - M[0][3] = %td\n", &M[1][0] - &M[0][3]);

    free_matrix_2d(M);
    return 0;
}
```

---

## 6. GATE CSE Mock Problem Set

### Problem 1 (NAT - 2 Marks)
**Question**: Consider a 2D integer array declared as `int M[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};`. What is the value evaluated by the expression:
`**M + *(*M + 1) + **(M + 1)`?

#### Mechanical Execution Trace:
1. `M` decays to pointer to its first row: `&M[0]` (type `int (*)[3]`).
2. Evaluation of `**M`:
   - `*M` evaluates to `M[0]` (which decays to `&M[0][0]`).
   - `**M` dereferences `&M[0][0]` $\rightarrow$ yields `M[0][0] = 1`.
3. Evaluation of `*(*M + 1)`:
   - `*M` is `&M[0][0]`.
   - `*M + 1` advances by 1 integer $\rightarrow$ `&M[0][1]`.
   - Dereferencing yields `M[0][1] = 2`.
4. Evaluation of `**(M + 1)`:
   - `M + 1` advances by 1 entire row of 3 integers $\rightarrow$ `&M[1]`.
   - `*(M + 1)` is `M[1]` (which decays to `&M[1][0]`).
   - Dereferencing yields `M[1][0] = 4`.
5. Sum: $1 + 2 + 4 = 7$.

**Verified Answer**: `7`

---

### Problem 2 (MCQ - 2 Marks)
**Question**: According to the Clockwise / Spiral rule of C declarations, what is the precise type of identifier `x` in:
`char (*(*x())[])()`?
- (A) A function returning a pointer to an array of pointers to functions returning char.
- (B) An array of functions returning pointers to char.
- (C) A pointer to a function returning an array of characters.
- (D) A function returning an array of pointers to char.

#### Mechanical Spiral Walkthrough:
1. `x()`: `x` is a function taking unspecified arguments returning...
2. `*x()`: ...a pointer to...
3. `(*x())[]`: ...an array of...
4. `*(*x())[]`: ...pointers to...
5. `(*(*x())[])()`: ...functions returning...
6. `char`: ...`char`.
- Conclusion: A function returning a pointer to an array of pointers to functions returning char.

**Verified Answer**: `(A)`

---

### Problem 3 (MCQ - 2 Marks)
**Question**: Consider the pointer operations:
```c
#include <stdio.h>
int main(void) {
    char *c[] = {"ENTER", "NEW", "POINT", "FIRST"};
    char **cp[] = {c + 3, c + 2, c + 1, c};
    char ***cpp = cp;

    printf("%s ", **++cpp);
    printf("%s ", *--*++cpp + 3);
    printf("%s ", *cpp[-2] + 3);
    printf("%s\n", cpp[-1][-1] + 1);
    return 0;
}
```
What is the exact string sequence printed to standard output?
- (A) `POINT ER ST EW`
- (B) `NEW ENTER FIRST POINT`
- (C) `POINT NEW ENTER FIRST`
- (D) `FIRST POINT NEW ENTER`

#### Mechanical Execution Trace:
1. Initial Setup:
   - `c[0]="ENTER", c[1]="NEW", c[2]="POINT", c[3]="FIRST"`.
   - `cp = {&c[3], &c[2], &c[1], &c[0]}`.
   - `cpp = &cp[0]`.
2. `**++cpp`:
   - `++cpp` advances `cpp` to `&cp[1]` (which holds `c + 2`).
   - `*cpp` is `c + 2`.
   - `**cpp` is `*(c + 2) = c[2] = "POINT"`. Output: `POINT`.
3. `*--*++cpp + 3`:
   - `++cpp` advances `cpp` to `&cp[2]` (which currently holds `c + 1`).
   - `*++cpp` accesses `cp[2]`.
   - `--*++cpp` decrements the pointer stored inside `cp[2]` from `c + 1` to `c`.
   - `*(--*++cpp)` dereferences `c` $\rightarrow$ points to `"ENTER"`.
   - `+ 3` offsets 3 characters forward: `'E','N','T' 'E','R'` $\rightarrow$ `"ER"`. Output: `ER`.
4. `*cpp[-2] + 3`:
   - Current `cpp` is at `&cp[2]`.
   - `cpp[-2]` accesses `cp[0]` (which holds `c + 3`).
   - `*cpp[-2]` is `*(c + 3) = c[3] = "FIRST"`.
   - `+ 3` offsets 3 characters forward: `'F','I','R' 'S','T'` $\rightarrow$ `"ST"`. Output: `ST`.
5. `cpp[-1][-1] + 1`:
   - Current `cpp` is at `&cp[2]`.
   - `cpp[-1]` accesses `cp[1]` (which points to `c + 2`).
   - `(c + 2)[-1]` is `*(c + 2 - 1) = c[1] = "NEW"`.
   - `+ 1` offsets 1 character forward: `'N' 'E','W'` $\rightarrow$ `"EW"`. Output: `EW`.
- Complete string printed: `POINT ER ST EW`.

**Verified Answer**: `(A) POINT ER ST EW`

---

### Problem 4 (NAT - 2 Marks)
**Question**: What integer value is printed by the following program?
```c
#include <stdio.h>
int add(int a, int b) { return a + b; }
int sub(int a, int b) { return a - b; }
int main(void) {
    int (*ops[])(int, int) = {add, sub};
    int res = ops[1](10, ops[0](3, 2));
    printf("%d\n", res);
    return 0;
}
```

#### Mechanical Execution Trace:
1. `ops[0]` is pointer to `add`. `ops[0](3, 2)` calls `add(3, 2) = 5`.
2. `ops[1]` is pointer to `sub`. `ops[1](10, 5)` calls `sub(10, 5) = 5`.
3. Output printed is `5`.

**Verified Answer**: `5`

---

### Problem 5 (NAT - 2 Marks)
**Question**: An array `A[2][3][4]` of 32-bit integers is stored in row-major order starting at memory address $1000$ (decimal). What is the starting memory address (in decimal) of element `A[1][2][3]`?

#### Mechanical Execution Trace:
1. Array Dimensions: $D_1 = 2, D_2 = 3, D_3 = 4$.
2. Size of each element: $4$ bytes.
3. Row-major 3D flattening formula:
   $$\text{Offset} = \Big(i \times (D_2 \times D_3) + j \times D_3 + k\Big)$$
4. For indices $i = 1, j = 2, k = 3$:
   $$\text{Offset} = \Big(1 \times (3 \times 4) + 2 \times 4 + 3\Big) = (12 + 8 + 3) = 23 \text{ elements}$$
5. Byte offset: $23 \times 4 = 92$ bytes.
6. Target Memory Address: $1000 + 92 = 1092$.

**Verified Answer**: `1092`
