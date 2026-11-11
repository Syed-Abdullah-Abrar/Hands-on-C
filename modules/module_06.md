# Module 06: Structures, Unions & Dynamic Memory Management

---

## Authoritative References
- Brian W. Kernighan & Dennis M. Ritchie, *The C Programming Language* (2nd Edition - ANSI C):
  - Chapter 6: Structures (§6.1–§6.9)
  - Chapter 8: The UNIX System Interface (§8.7 A Storage Allocator)
- ISO/IEC 9899:1999 (C99 Standard Specification):
  - §6.7.2.1 Structure and union specifiers (Alignment, padding, bitfields)
  - §7.20.3 Memory management functions (`malloc`, `calloc`, `realloc`, `free`)

---

## 1. First-Principles Theory & Memory Layout

### 1.1 Hardware Natural Alignment & Structure Padding Rules

Modern CPU architectures transfer data across memory buses in 32-bit or 64-bit words. To prevent multiple memory bus cycles and unaligned access penalties, hardware enforces **natural alignment**: an object of primitive size $k$ bytes must reside at a memory address divisible by $k$ ($\text{Address} \pmod k == 0$).

#### Compiler Padding Rules (C99 §6.7.2.1):
1. **Member Offset Rule**: Each member begins at an offset from struct base that is a multiple of the member's alignment requirement.
2. **Internal Padding**: The compiler inserts unused padding bytes between members to satisfy alignment.
3. **Trailing Padding**: The total `sizeof(struct)` is padded up to the nearest multiple of the **largest alignment requirement** among all members, ensuring elements in an array of that struct remain properly aligned.

```
 Case A: Sub-optimal Member Ordering
 struct S_Bad {
     char   a;      // 1 byte  at offset 0
     // [3 padding bytes at offsets 1, 2, 3]
     int    b;      // 4 bytes at offsets 4..7
     char   c;      // 1 byte  at offset 8
     // [3 trailing padding bytes at offsets 9, 10, 11]
 }; // Total sizeof = 12 bytes! (6 bytes wasted = 50% overhead)

 Memory Layout:
  Offset: 0   1   2   3   4   5   6   7   8   9  10  11
         +---+---+---+---+---+---+---+---+---+---+---+---+
 Byte:   | a |  Padding  |   b (4 bytes) | c |  Padding  |
         +---+---+---+---+---+---+---+---+---+---+---+---+

 Case B: Optimal Member Ordering (Sorted by descending alignment)
 struct S_Good {
     int    b;      // 4 bytes at offsets 0..3
     char   a;      // 1 byte  at offset 4
     char   c;      // 1 byte  at offset 5
     // [2 trailing padding bytes at offsets 6, 7]
 }; // Total sizeof = 8 bytes! (33% memory footprint reduction)

 Memory Layout:
  Offset: 0   1   2   3   4   5   6   7
         +---+---+---+---+---+---+---+---+
 Byte:   |   b (4 bytes) | a | c |Pad Pad|
         +---+---+---+---+---+---+---+---+
```

---

### 1.2 Union Memory Overlay & Type Punning

In a `union`, all declared members share the exact same starting memory address (offset 0). The memory allocated equals the size of the largest member, rounded up to satisfy the strictest alignment requirement among all members.

```
 union DataWord {
     uint32_t value;     // 4 bytes, alignment 4
     uint8_t  bytes[4];  // 4 bytes, alignment 1
 };

 Memory Overlay on Little-Endian x86_64 (Storing 0x12345678):
  Offset:     0          1          2          3
           +----------+----------+----------+----------+
  value:   |   0x78   |   0x56   |   0x34   |   0x12   |
           +----------+----------+----------+----------+
  bytes:   | bytes[0] | bytes[1] | bytes[2] | bytes[3] |
           +----------+----------+----------+----------+
```

**Type Punning in C99**:
In ISO C99 §6.5.2.3, reading a union member different from the one most recently written to is well-defined and serves as the standard mechanism for low-level bit inspection.

---

### 1.3 Heap Chunk Header & Free List Architecture (K&R §8.7)

Dynamic memory allocators manage the heap by prefixing each allocated payload with a metadata **Header**:

```
 Allocated / Free Block Architecture:
 +---------------------------------------------------------------+
 | Header Unit (union header):                                   |
 |   - union header *next;  // 8 bytes: pointer to next free chunk|
 |   - unsigned size;       // 8 bytes: block size in header units|
 +---------------------------------------------------------------+ <--- Pointer returned by malloc()
 | User Payload Area:                                            |
 |   Available size: (size - 1) * sizeof(Header) bytes          |
 |                                                               |
 +---------------------------------------------------------------+
```

The union structure ensures that the header matches the strictest hardware alignment requirement (`max_align_t`), guaranteeing that any user pointer returned by `malloc()` is properly aligned for all data types.

---

## 2. K&R Idiomatic Code Analysis

### Snippet 1: Array of Structures for Keyword Counting (K&R §6.3)

```c
#include <stdio.h>

struct key {
    char *word;
    int count;
} keytab[] = {
    { "auto", 0 },
    { "break", 0 },
    { "case", 0 },
    { "char", 0 }
};

#define NKEYS (sizeof(keytab) / sizeof(keytab[0]))
```

#### Line-by-Line Execution Analysis:
1. `struct key`:
   - `char *word`: 8 bytes on 64-bit systems.
   - `int count`: 4 bytes.
   - Trailing padding: 4 bytes to round up to 8-byte alignment.
   - Total `sizeof(struct key)` = 16 bytes.
2. `sizeof(keytab)`:
   Evaluates at compile time to the total size in bytes of the entire table: $4 \times 16 = 64$ bytes.
3. `sizeof(keytab[0])`:
   Evaluates to 16 bytes.
4. `NKEYS`:
   Evaluates to $64 / 16 = 4$. This compile-time calculation prevents off-by-one errors when table entries are added or removed.

---

### Snippet 2: Canonical Self-Referential Binary Tree (K&R §6.5)

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct tnode {
    char *word;
    int count;
    struct tnode *left;
    struct tnode *right;
};

struct tnode *addtree(struct tnode *p, const char *w) {
    if (p == NULL) {
        p = malloc(sizeof(struct tnode));
        if (!p) return NULL;
        p->word = malloc(strlen(w) + 1);
        if (p->word) strcpy(p->word, w);
        p->count = 1;
        p->left = p->right = NULL;
    } else {
        int cond = strcmp(w, p->word);
        if (cond == 0) {
            p->count++;
        } else if (cond < 0) {
            p->left = addtree(p->left, w);
        } else {
            p->right = addtree(p->right, w);
        }
    }
    return p;
}
```

#### Line-by-Line Execution Analysis:
1. **Self-Reference Rule**: A struct cannot contain an instance of itself as a direct value (which would demand infinite memory), but it CAN contain pointers to its own type (`struct tnode *left`).
2. **Memory Footprint**: On x86_64:
   - `char *word` (8 bytes) at offset 0.
   - `int count` (4 bytes) at offset 8.
   - 4 padding bytes at offset 12..15.
   - `struct tnode *left` (8 bytes) at offset 16..23.
   - `struct tnode *right` (8 bytes) at offset 24..31.
   - Total `sizeof(struct tnode)` = 32 bytes.

---

## 3. Compiler & Assembly View

### Struct Member Access via Base + Displacement

```c
struct Point3D {
    int x;
    int y;
    int z;
};

int read_z(const struct Point3D *p) {
    return p->z;
}
```

#### x86_64 Assembly Translation (`gcc -std=c99 -O1 -S`):
```assembly
read_z:
    # Pointer p passed in %rdi
    movl    8(%rdi), %eax       # Offset of z is exactly 8 bytes from %rdi base
    ret                         # Return value in %eax
```

**Mechanical Analysis**:
The compiler computes member offsets during AST construction. Member access `p->z` translates into a single base-displacement memory load `8(%rdi)` with zero runtime overhead.

---

### Passing Small Structures by Value (System V AMD64 ABI)

If a structure's total size is $\le 16$ bytes, the System V AMD64 ABI packs the struct directly into CPU registers rather than pushing it onto the memory stack:

```c
struct Pair {
    long first;
    int second;
}; /* 16 bytes total: 8 bytes + 4 bytes + 4 bytes padding */

int sum_pair(struct Pair p) {
    return (int)p.first + p.second;
}
```

#### Assembly Translation (`gcc -std=c99 -O2 -S`):
```assembly
sum_pair:
    # First 8 bytes of struct p passed in %rdi (p.first)
    # Next 8 bytes of struct p passed in %rsi (p.second)
    movl    %esi, %eax          # Extract second (lower 32 bits of %rsi)
    addl    %edi, %eax          # Add lower 32 bits of first (%rdi)
    ret                         # Return sum in %eax
```

---

## 4. The GATE Trap Playbook

### Trap 6.1: Direct Equality Comparison on Structures
```c
struct Point { int x, y; };
struct Point p1 = {1, 2}, p2 = {1, 2};
if (p1 == p2) { /* COMPILE-TIME ERROR! */ }
```
- **Root Cause**: The equality operator `==` is NOT defined for structure types in C (ISO C99 §6.5.9). Structures may contain internal padding bytes containing indeterminate garbage values. Bitwise comparison (`memcmp`) could fail even if all members match; therefore, ISO C explicitly prohibits `==` on structures.
- **Remediation**: Compare members individually: `if (p1.x == p2.x && p1.y == p2.y)`.

---

### Trap 6.2: Incomplete Struct Type in Self-Reference
```c
struct Node {
    int data;
    struct Node next; /* COMPILE ERROR: Field has incomplete type! */
};
```
- **Root Cause**: A structure cannot contain an object of its own type because its size would be undefined and infinite.
- **Remediation**: Must use a pointer to the incomplete type: `struct Node *next;`.

---

### Trap 6.3: Signed Bit-Field Two's Complement Overflow
```c
struct Flag {
    int val : 3; /* Signed 3-bit integer: range [-4, +3] */
};
struct Flag f;
f.val = 7; /* Binary 111 */
printf("%d\n", f.val);
```
- **Observed Behavior**: Prints `-1`, NOT `7`!
- **Root Cause**: In Two's complement 3-bit signed integers, bit 2 is the negative sign bit:
  $$\text{Value}(111_2) = -1 \times 2^2 + 1 \times 2^1 + 1 \times 2^0 = -4 + 2 + 1 = -1$$
- **Remediation**: Use `unsigned int val : 3;` if non-negative values are required.

---

### Trap 6.4: The `realloc` Assignment Memory Leak Trap
```c
void *p = malloc(1024);
p = realloc(p, 4096); /* VULNERABILITY! */
```
- **Root Cause**: If `realloc` fails due to insufficient heap space, it returns `NULL`, but the original 1024-byte block remains allocated. Assigning `NULL` directly to `p` destroys the only reference to the block, causing an undetectable memory leak.
- **Remediation**:
  ```c
  void *tmp = realloc(p, 4096);
  if (!tmp) { /* Handle error; original p remains valid */ }
  else { p = tmp; }
  ```

---

### Trap 6.5: Struct Padding with Double Alignment on 32-bit vs 64-bit Systems
```c
struct Layout {
    char   c;
    double d;
    int    i;
};
```
- **On 64-bit Linux (x86_64)**: `double` requires 8-byte natural alignment.
  - `c` at offset 0, 7 pad bytes, `d` at offsets 8..15, `i` at offsets 16..19, 4 trailing pad bytes. Total = **24 bytes**.
- **On 32-bit Linux (x86 System V)**: `double` only requires 4-byte alignment inside structs!
  - `c` at offset 0, 3 pad bytes, `d` at offsets 4..11, `i` at offsets 12..15. Total = **16 bytes**.

---

### Trap 6.6: Use-After-Free & Double Free
```c
int *p = malloc(sizeof(int));
free(p);
*p = 42;    /* Use-After-Free: Undefined Behavior */
free(p);    /* Double Free: Heap metadata corruption */
```
- **Remediation**: Set pointers to `NULL` immediately upon deallocation: `free(p); p = NULL;`. Calling `free(NULL)` is guaranteed safe and a no-op in ISO C99.

---

### Trap 6.7: Typedef vs `#define` Pointer Traps
```c
#define PTR_D int *
typedef int * PTR_T;

PTR_D a, b; /* Expands to: int * a, b; -> 'a' is int*, 'b' is plain int! */
PTR_T c, d; /* Both 'c' and 'd' are int* */
```

---

## 5. K&R Hands-On Exercises (Compilable C99)

### Exercise 6.1: Struct Padding & Memory Offset Analyzer

**Objective**: Compute exact member offsets, internal padding gaps, and total footprint using the standard `offsetof` macro.

```c
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

struct TestLayout {
    char     c1;
    uint32_t i1;
    char     c2;
    uint64_t d1;
};

int main(void) {
    printf("Total sizeof(TestLayout): %zu bytes\n", sizeof(struct TestLayout));
    printf("Offset c1: %zu\n", offsetof(struct TestLayout, c1));
    printf("Offset i1: %zu (Padding before: %zu bytes)\n",
           offsetof(struct TestLayout, i1),
           offsetof(struct TestLayout, i1) - (offsetof(struct TestLayout, c1) + sizeof(char)));
    printf("Offset c2: %zu\n", offsetof(struct TestLayout, c2));
    printf("Offset d1: %zu (Padding before: %zu bytes)\n",
           offsetof(struct TestLayout, d1),
           offsetof(struct TestLayout, d1) - (offsetof(struct TestLayout, c2) + sizeof(char)));
    return 0;
}
```

---

### Exercise 6.2: Tagged Union Abstract Syntax Tree (AST) Evaluator

**Objective**: Implement an expression tree using tagged unions and recursive evaluation without memory leaks.

```c
#include <stdio.h>
#include <stdlib.h>

typedef enum { NODE_NUM, NODE_BINOP } NodeType;

typedef struct ASTNode {
    NodeType type;
    union {
        double num_val;
        struct {
            char op;
            struct ASTNode *left;
            struct ASTNode *right;
        } binop;
    } as;
} ASTNode;

ASTNode *create_num(double val) {
    ASTNode *n = malloc(sizeof(ASTNode));
    if (!n) return NULL;
    n->type = NODE_NUM;
    n->as.num_val = val;
    return n;
}

ASTNode *create_binop(char op, ASTNode *left, ASTNode *right) {
    ASTNode *n = malloc(sizeof(ASTNode));
    if (!n) return NULL;
    n->type = NODE_BINOP;
    n->as.binop.op = op;
    n->as.binop.left = left;
    n->as.binop.right = right;
    return n;
}

double eval_ast(const ASTNode *node) {
    if (!node) return 0.0;
    if (node->type == NODE_NUM) return node->as.num_val;
    double l = eval_ast(node->as.binop.left);
    double r = eval_ast(node->as.binop.right);
    switch (node->as.binop.op) {
        case '+': return l + r;
        case '-': return l - r;
        case '*': return l * r;
        case '/': return (r != 0.0) ? (l / r) : 0.0;
        default: return 0.0;
    }
}

void free_ast(ASTNode *node) {
    if (!node) return;
    if (node->type == NODE_BINOP) {
        free_ast(node->as.binop.left);
        free_ast(node->as.binop.right);
    }
    free(node);
}

int main(void) {
    /* Construct AST for: (5 + 3) * 2 */
    ASTNode *ast = create_binop('*',
                       create_binop('+', create_num(5.0), create_num(3.0)),
                       create_num(2.0));
    if (!ast) return 1;

    printf("Evaluated AST: %f\n", eval_ast(ast));
    free_ast(ast);
    return 0;
}
```

---

### Exercise 6.3: Strict C99 Memory Arena Allocator

**Objective**: Implement an efficient, cache-friendly Memory Arena that provides $O(1)$ allocation and instantaneous whole-arena deallocation.

```c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#define ARENA_ALIGNMENT (sizeof(void *))

typedef struct {
    uint8_t *buffer;
    size_t capacity;
    size_t offset;
} MemoryArena;

MemoryArena arena_create(size_t cap) {
    MemoryArena a;
    a.buffer = malloc(cap);
    a.capacity = cap;
    a.offset = 0;
    return a;
}

void *arena_alloc(MemoryArena *a, size_t bytes) {
    size_t aligned_offset = (a->offset + (ARENA_ALIGNMENT - 1)) & ~(ARENA_ALIGNMENT - 1);
    if (aligned_offset + bytes > a->capacity) {
        return NULL; /* Out of arena memory */
    }
    void *ptr = &a->buffer[aligned_offset];
    a->offset = aligned_offset + bytes;
    return ptr;
}

void arena_reset(MemoryArena *a) {
    a->offset = 0; /* O(1) instantaneous deallocation */
}

void arena_destroy(MemoryArena *a) {
    free(a->buffer);
    a->buffer = NULL;
    a->capacity = a->offset = 0;
}

int main(void) {
    MemoryArena arena = arena_create(1024);
    if (!arena.buffer) return 1;

    int *arr = arena_alloc(&arena, 10 * sizeof(int));
    for (int i = 0; i < 10; i++) arr[i] = i * i;
    printf("arr[9] = %d, arena used = %zu bytes\n", arr[9], arena.offset);

    arena_reset(&arena);
    printf("After reset: arena used = %zu bytes\n", arena.offset);

    arena_destroy(&arena);
    return 0;
}
```

---

## 6. GATE CSE Mock Problem Set

### Problem 1 (NAT - 2 Marks)
**Question**: What is `sizeof(struct S3)` on a 64-bit Linux architecture where `char` is 1 byte, `int` is 4 bytes, and `double` is 8 bytes with natural alignment?
```c
struct S3 {
    char a;
    double d;
    int b;
};
```

#### Mechanical Execution Trace:
1. Member `char a`: size 1, alignment 1 $\rightarrow$ placed at offset 0.
2. Member `double d`: size 8, alignment 8 $\rightarrow$ must reside at an offset divisible by 8.
   - Next available offset is 1. Requires 7 padding bytes (offsets 1 through 7).
   - `d` occupies offsets 8 through 15.
3. Member `int b`: size 4, alignment 4 $\rightarrow$ placed at offset 16 (divisible by 4).
   - Occupies offsets 16 through 19.
4. Trailing Padding:
   - Current total size is 20 bytes.
   - Largest alignment requirement is 8 (`double`).
   - Total struct size must be an integer multiple of 8 $\rightarrow$ rounded up to 24.
   - Requires 4 trailing padding bytes (offsets 20 through 23).
5. `sizeof(struct S3) = 24`.

**Verified Answer**: `24`

---

### Problem 2 (NAT - 2 Marks)
**Question**: Consider the following program executed on a Little-Endian 32-bit integer system:
```c
#include <stdio.h>
#include <stdint.h>
union Data {
    uint32_t val;
    uint8_t bytes[4];
};
int main(void) {
    union Data d;
    d.val = 0x12345678U;
    printf("%d\n", d.bytes[0] + d.bytes[3]);
    return 0;
}
```
What is the decimal value printed?

#### Mechanical Execution Trace:
1. Hexadecimal constant: `0x12345678`.
2. Little-Endian memory layout:
   - `bytes[0]` (lowest address): `0x78` = $120$ decimal.
   - `bytes[1]`: `0x56` = $86$ decimal.
   - `bytes[2]`: `0x34` = $52$ decimal.
   - `bytes[3]` (highest address): `0x12` = $18$ decimal.
3. Sum: `d.bytes[0] + d.bytes[3]` = $120 + 18 = 138$.

**Verified Answer**: `138`

---

### Problem 3 (MCQ - 2 Marks)
**Question**: Consider the bit-field declaration:
```c
#include <stdio.h>
struct BitField {
    unsigned int a : 3;
    int c : 3;
};
int main(void) {
    struct BitField bf;
    bf.a = 7;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverflow"
    bf.c = 7;
#pragma GCC diagnostic pop
    printf("%u %d\n", bf.a, bf.c);
    return 0;
}
```
What does this program print?
- (A) `7 7`
- (B) `7 -1`
- (C) `-1 -1`
- (D) `Compilation error`

#### Mechanical Execution Trace:
1. `bf.a` is `unsigned int : 3`. Bit pattern `111` represents unsigned value $2^2 + 2^1 + 2^0 = 7$.
2. `bf.c` is `int : 3` (signed). Bit pattern `111` sets the sign bit (bit 2).
   - In 3-bit Two's complement: $-2^2 + 2^1 + 2^0 = -4 + 2 + 1 = -1$.
3. When passed to variadic `printf` with `%d`, it undergoes sign extension to 32-bit `-1`.
4. Output sequence: `7 -1`.

**Verified Answer**: `(B) 7 -1`

---

### Problem 4 (NAT - 2 Marks)
**Question**: Consider the binary tree node creation sequence:
```c
#include <stdio.h>
struct Node {
    int val;
    struct Node *left, *right;
};
int main(void) {
    struct Node n1 = {10, NULL, NULL};
    struct Node n2 = {20, NULL, NULL};
    struct Node n3 = {30, NULL, NULL};
    n1.left = &n2;
    n1.right = &n3;
    n2.right = &n3;
    int res = n1.left->right->val + n1.right->val;
    printf("%d\n", res);
    return 0;
}
```
What integer is printed?

#### Mechanical Execution Trace:
1. `n1.left` points to `n2`.
2. `n2.right` points to `n3`.
3. `n1.left->right->val` accesses `n3.val = 30`.
4. `n1.right->val` accesses `n3.val = 30`.
5. Sum: $30 + 30 = 60$.

**Verified Answer**: `60`

---

### Problem 5 (MCQ - 2 Marks)
**Question**: Which of the following statements about C dynamic memory management is INCORRECT?
- (A) `calloc(n, size)` initializes all allocated bytes to zero.
- (B) Calling `free(NULL)` results in undefined behavior.
- (C) `realloc(ptr, 0)` is implementation-defined in C99 and may free the pointer.
- (D) Memory allocated with `malloc` is guaranteed to be suitably aligned for any basic type.

#### Mechanical Trace:
- (A) is correct: `calloc` explicitly zeroes allocated memory.
- (B) is INCORRECT: ISO C99 §7.20.3.2 explicitly guarantees: "If ptr is a null pointer, no action occurs." It is safe and valid.
- (C) is correct: ISO C99 §7.20.3.1 states behavior is implementation-defined when size is 0.
- (D) is correct: `malloc` guarantees alignment suitable for `max_align_t`.

**Verified Answer**: `(B)`
