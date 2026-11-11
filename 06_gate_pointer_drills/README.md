# Lab 06: GATE CSE Pointer & Systems Memory Drills Gauntlet

This laboratory implements a rigorous, test-driven gauntlet of 10 fundamental pointer and systems memory mechanics frequently examined in IIT GATE CSE and encountered in low-level systems programming.

**Reference Standards**:
- Brian W. Kernighan & Dennis M. Ritchie: *The C Programming Language* (2nd Edition, ANSI C):
  - Chapter 5: Pointers and Arrays (§5.1–§5.12)
  - Chapter 6: Structures (§6.4, §6.8, §6.9)
  - Chapter 8: The UNIX System Interface (§8.7 Dynamic Storage Allocation)
- ISO C99 Standard (`ISO/IEC 9899:1999`):
  - §6.2.5 (Types), §6.3.2.1 (Array & Function Decay), §6.5.2.1 (Array Subscripting), §6.5.6 (Additive Operators / Address Arithmetic), §6.7.2.1 (Structure and Union Specifiers).
- System V AMD64 ABI:
  - Natural alignment boundaries, memory layout, and 64-bit address space mechanics.

---

## 1. Gauntlet Architecture & Pedagogical Map

```
 +-----------------------------------------------------------------------------------------+
 |                                  gauntlet.c Executable                                  |
 +-----------------------------------------------------------------------------------------+
 |  Drill 01: Pointer Arithmetic & Scaling              (K&R §5.3, §5.4 | ptrdiff_t)       |
 |  Drill 02: Endianness Detection                      (K&R §6.8       | Union vs Cast)   |
 |  Drill 03: Struct Padding & Natural Alignment        (K&R §6.4, §6.9 | offsetof & ABI)  |
 |  Drill 04: Generic Pointer Swapping                  (K&R §5.2, §5.11| void ** Indir)   |
 |  Drill 05: Function Pointer Dispatch Table           (K&R §5.11      | Table Dispatch)  |
 |  Drill 06: 2D Array Row-Major Flattening             (K&R §5.7, §5.8 | Row Continuity)  |
 |  Drill 07: Dynamic Reallocation Simulation           (K&R §5.4, §8.7 | Geometric Growth)|
 |  Drill 08: Pointer State Machine Tokenizer           (K&R §5.5       | Re-entrant strtok)
 |  Drill 09: Array of Pointers vs Pointer to Array     (K&R §5.6, §5.7 | Scaling Traps)   |
 |  Drill 10: Complex Declaration Evaluation            (K&R §5.12      | Right-Left Rule) |
 +-----------------------------------------------------------------------------------------+
```

Every drill in `gauntlet.c` executes genuine low-level memory operations, asserts mechanical invariances using `<assert.h>`, and guarantees zero memory leaks under AddressSanitizer and UndefinedBehaviorSanitizer.

---

## 2. In-Depth Analysis of the 10 Drills

### Drill 01: Pointer Arithmetic & Scaling
- **K&R Correspondence**: §5.3 (Pointers and Arrays), §5.4 (Address Arithmetic).
- **First Principles**:
  In C, pointers are typed addresses. When an integer offset $k$ is added to a pointer `p` of type `T*`, the hardware address advances by:
  $$\text{Address}(p + k) = \text{Address}(p) + k \times \text{sizeof}(T)$$
  Subtracting two pointers of the same type `p2 - p1` computes the distance in elements between them:
  $$p2 - p1 = \frac{\text{Address}(p2) - \text{Address}(p1)}{\text{sizeof}(T)}$$
  The resulting signed integer type is `ptrdiff_t` (defined in `<stddef.h>`).
- **Array Subscript Commutativity Trap**:
  In C99 §6.5.2.1, the array subscript expression `E1[E2]` is defined strictly as identical to `(*((E1) + (E2)))`. Because addition is commutative:
  $$\text{arr}[i] \iff *(\text{arr} + i) \iff *(i + \text{arr}) \iff i[\text{arr}]$$
- **Verification in Drill 01**:
  - Evaluates `arr[3] == *(arr + 3) == 3[arr] == 40`.
  - Asserts typed distance `p2 - p1 == 3` while byte distance `(uintptr_t)p2 - (uintptr_t)p1 == 3 * sizeof(int)`.
  - Contrasts `sizeof(double)` (8-byte scaling) vs `sizeof(char)` (1-byte scaling).

---

### Drill 02: Endianness Detection (Union vs Pointer Cast)
- **K&R Correspondence**: §6.8 (Unions), §5.1 (Pointers and Addresses).
- **First Principles**:
  Endianness dictates how multibyte scalar values are ordered across sequential memory bytes:
  - **Little-Endian (x86_64)**: Least Significant Byte (LSB) stored at the lowest memory address.
  - **Big-Endian (Network Order)**: Most Significant Byte (MSB) stored at the lowest memory address.

```
 Value: 0x01020304 (32-bit uint32_t)
 High Byte (MSB): 0x01, Low Byte (LSB): 0x04

 Address:           base+0   base+1   base+2   base+3
 Little-Endian:    [ 0x04 ] [ 0x03 ] [ 0x02 ] [ 0x01 ]  <-- x86_64
 Big-Endian:       [ 0x01 ] [ 0x02 ] [ 0x03 ] [ 0x04 ]
```

- **Dual Detection Strategies**:
  1. *Union Overlay*:
     ```c
     union { uint32_t val; uint8_t bytes[4]; } u = { .val = 0x01020304 };
     ```
  2. *Pointer Cast*:
     ```c
     uint32_t val = 0x01020304;
     uint8_t lsb = *(const uint8_t *)&val;
     ```
- **Verification in Drill 02**:
  Asserts both union and pointer cast agree, verifying that `bytes[0] == 0x04` on the host x86_64 CPU.

---

### Drill 03: Struct Padding & Natural Alignment Calculation
- **K&R Correspondence**: §6.4 (Pointers to Structures), §6.9 (Bit-fields).
- **First Principles**:
  Hardware architectures enforce or optimize memory accesses aligned to natural data boundaries:
  - A $k$-byte data type must reside at an address where $\text{address} \pmod k == 0$.
  - Compilers insert padding bytes between members to satisfy alignment.
  - Total struct size is rounded up to a multiple of the largest member's alignment.

```
 struct LayoutTrap (Unoptimized):
 +--------+-------------------+-------------------+--------+-------------------+-------------------+
 | a (1B) | Pad (3 Bytes)     | b (4B int)        | c (1B) | Pad (7 Bytes)     | d (8B double)     |
 +--------+-------------------+-------------------+--------+-------------------+-------------------+
 0        1                   4                   8        9                  16                  24
 Total Size: 24 Bytes (10 Bytes Wasted Padding)

 struct LayoutOptimized (Reordered descending):
 +-------------------+-------------------+--------+--------+-------------------+
 | d (8B double)     | b (4B int)        | a (1B) | c (1B) | Trailing Pad (2B) |
 +-------------------+-------------------+--------+--------+-------------------+
 0                   8                  12       13       14                  16
 Total Size: 16 Bytes (8 Bytes Saved!)
```

- **Verification in Drill 03**:
  Calculates member offsets dynamically using raw pointer arithmetic (`&trap.b - &trap.a`), cross-validates against standard `offsetof()`, and proves that ordering members by descending alignment shrinks struct size by 33%.

---

### Drill 04: Generic Pointer Swapping (`void **`)
- **K&R Correspondence**: §5.2 (Pointers and Function Arguments), §5.11 (Pointers to Functions).
- **First Principles**:
  In C, all function arguments are passed strictly by value. To modify an integer variable `int x` in the caller, one must pass `int *px`.
  By direct mathematical induction:
  To modify a pointer variable `T *p` in the caller, one must pass its address: `T **pp`.
  A generic pointer swapper receives two `void **` addresses and exchanges the `void *` pointers they reference:

```c
void swap_ptrs(void **a, void **b) {
    void *temp = *a;
    *a = *b;
    *b = temp;
}
```

- **Verification in Drill 04**:
  - Tests swapping string literal pointers (`const char *`): verifies pointer targets are exchanged without copying string contents.
  - Tests swapping integer pointers (`int *`): verifies pointed-to addresses and dereferenced values swap correctly.
  - Verifies self-swap edge cases (`swap_ptrs(&p, &p)`).

---

### Drill 05: Function Pointer Dispatch Table
- **K&R Correspondence**: §5.11 (Pointers to Functions).
- **First Principles**:
  Functions reside in the `.text` segment. A function's identifier without parentheses evaluates to the entry point memory address of its instructions.
  An array of function pointers constitutes a dispatch table, enabling $O(1)$ table-driven execution:

```c
typedef int (*binary_op_fn)(int, int);

binary_op_fn dispatch_table[4] = {
    op_add,  /* Index 0 */
    op_sub,  /* Index 1 */
    op_mul,  /* Index 2 */
    op_div   /* Index 3 */
};
```

- **Verification in Drill 05**:
  - Dispatches operations via array indexing: `dispatch_table[op](x, y)`.
  - Dispatches operations via pointer arithmetic traversal: `(*curr_op++)(x, y)`.
  - Verifies defensive division-by-zero bounds handling.

---

### Drill 06: 2D Array Row-Major Flattening
- **K&R Correspondence**: §5.7 (Multi-dimensional Arrays), §5.8 (Initialization of Pointer Arrays).
- **First Principles**:
  In C, multidimensional arrays are guaranteed to be contiguous in memory in **row-major** order. For an array `T matrix[ROWS][COLS]`:
  $$\text{Offset}(r, c) = (r \times \text{COLS} + c) \times \text{sizeof}(T)$$

```
 matrix[3][4] memory layout:
 +----+----+----+----+----+----+----+----+----+----+----+----+
 | 1  | 2  | 3  | 4  | 5  | 6  | 7  | 8  | 9  | 10 | 11 | 12 |
 +----+----+----+----+----+----+----+----+----+----+----+----+
  Row 0: [0][0]..[0][3]  Row 1: [1][0]..[1][3]  Row 2: [2][0]..[2][3]
```

- **Verification in Drill 06**:
  - Verifies memory continuity across row boundaries: `&matrix[0][3] + 1 == &matrix[1][0]`.
  - Asserts that dereferencing via flat pointer `*(flat + r * COLS + c)` identically matches `matrix[r][c]`.
  - Validates row pointer decay: `matrix` decays to `int (*)[4]`, so `(row_ptr + 1)` jumps an entire row of 16 bytes.

---

### Drill 07: Dynamic Reallocation Simulation
- **K&R Correspondence**: §5.4 (Address Arithmetic), §8.7 (Example - A Storage Allocator).
- **First Principles**:
  Geometric resizing (doubling capacity from $C$ to $2C$) amortizes dynamic insertion to $O(1)$ time complexity:
  1. Allocate new buffer: `malloc(new_cap * sizeof(T))`.
  2. Copy elements from old buffer via pointer iteration: `*dst++ = *src++`.
  3. Cleanse old buffer memory (`memset`) to prevent information disclosure.
  4. Deallocate old buffer: `free(old_ptr)`.
  5. Re-bind pointer to new heap block.
- **Verification in Drill 07**:
  - Scales buffer from capacity 4 $\rightarrow$ 8 $\rightarrow$ 16.
  - Verifies all elements are preserved across geometric resize operations.
  - Guarantees complete deallocation with zero memory leaks.

---

### Drill 08: Pointer State Machine Tokenizer (`my_strtok_r`)
- **K&R Correspondence**: §5.5 (Character Pointers and Functions).
- **First Principles**:
  Standard `strtok` relies on non-thread-safe internal static state. A re-entrant tokenizer (`strtok_r`) uses an external state pointer (`char **saveptr`):
  1. If `str != NULL`, initialize `curr = str`. If `str == NULL`, resume from `curr = *saveptr`.
  2. Skip leading delimiter bytes.
  3. Mark start of token: `token_start = curr`.
  4. Advance pointer until encountering the next delimiter byte or `'\0'`.
  5. In-place string mutation: write `'\0'` at the delimiter boundary and store `curr + 1` in `*saveptr`.
- **Verification in Drill 08**:
  - Tests standard tokenization on `"GATE,CSE,SYSTEMS,2027"`.
  - Verifies multiple consecutive, leading, and trailing delimiters: `":::hello;;;world::;foo;;"`.
  - Verifies delimiter-only strings gracefully return `NULL`.

---

### Drill 09: Array of Pointers vs Pointer to an Array
- **K&R Correspondence**: §5.6 (Pointer Arrays), §5.7 (Multi-dimensional Arrays).
- **The Classical GATE Trap**:

| Construct | Syntax | Type | `sizeof` (on x86_64) | Arithmetic `+ 1` Step Size |
|---|---|---|---|---|
| **Array of Pointers** | `int *arr[5]` | Array of 5 pointers to `int` | $5 \times 8 = 40$ Bytes | Advances by `sizeof(int*)` = 8 Bytes |
| **Pointer to Array** | `int (*ptr)[5]` | Pointer to an array of 5 `int`s | $1 \times 8 = 8$ Bytes | Advances by `5 * sizeof(int)` = 20 Bytes! |

```
 Array of Pointers: int *arr[5]
 arr -> [ ptr0 | ptr1 | ptr2 | ptr3 | ptr4 ]  (5 x 8 = 40 bytes)
          |       |       |       |       |
          v       v       v       v       v
         int     int     int     int     int

 Pointer to Array: int (*ptr)[5]
 ptr -> [ int | int | int | int | int ]       (ptr is 8 bytes, *ptr is 20 bytes)
```

- **Verification in Drill 09**:
  - Asserts `sizeof(arr) == 40` and `(arr + 1) - arr == 8` bytes.
  - Asserts `sizeof(ptr) == 8`, `sizeof(*ptr) == 20`, and `(ptr + 1) - ptr == 20` bytes.
  - Demonstrates that `ptr + 1` jumps the entire 5-element array in a single arithmetic step.

---

### Drill 10: Complex Declaration Evaluation & Simulation
- **K&R Correspondence**: §5.12 (Complicated Declarations).
- **First Principles**:
  C declarations are parsed using the **Right-Left / Clockwise Rule**:
  1. Start at the identifier.
  2. Look right: if `(` or `[`, parse parameter list or array dimension.
  3. Look left: if `*`, parse pointer.
  4. If enclosed in parentheses `(...)`, evaluate inner expression first.

- **Evaluating the Target Declaration**:
  ```c
  int (*(*get_raw_op_array(void))[3])(int)
  ```
  1. `get_raw_op_array(void)`: is a function taking `void` returning...
  2. `*`: a pointer to...
  3. `[3]`: an array of 3...
  4. `*`: pointers to...
  5. `(int)`: functions taking `int` and returning...
  6. `int`: `int`.

- **Verification in Drill 10**:
  - Evaluates mathematical transformations ($x^2$, $x^3$, $-x$) through the raw function pointer signature.
  - Validates function pointer variables holding this complex signature.
  - Verifies exact type and layout compatibility with equivalent `typedef` constructs.

---

## 3. Build & Test Instructions

### Compilation via Makefile
The lab Makefile enforces strict ISO C99 standards:
```bash
# Standard compilation with full warnings
make all

# Clean build artifacts
make clean

# Compile with AddressSanitizer and UndefinedBehaviorSanitizer
make sanitize

# Execute full automated test suite
make test
```

### Direct Automated Test Runner
```bash
bash test.sh
```

### Expected Output
```
==================================================================
GATE CSE C Systems Lab: Pointer & Memory Drills Gauntlet
==================================================================
[PASS] Drill 01: Pointer Arithmetic & Scaling
[PASS] Drill 02: Endianness Detection (Host: Little-Endian)
[PASS] Drill 03: Struct Padding & Natural Alignment
[PASS] Drill 04: Generic Pointer Swapping (void **)
[PASS] Drill 05: Function Pointer Dispatch Table
[PASS] Drill 06: 2D Array Row-Major Flattening
[PASS] Drill 07: Dynamic Reallocation Simulation
[PASS] Drill 08: Pointer State Machine Tokenizer
[PASS] Drill 09: Array of Pointers vs Pointer to Array
[PASS] Drill 10: Complex Declaration Evaluation
==================================================================
All 10 Pointer Drills Passed with Zero Errors!
==================================================================
```
