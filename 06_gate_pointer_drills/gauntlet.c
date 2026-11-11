/* ==============================================================================
 * gauntlet.c — Comprehensive GATE CSE Pointer & Systems Memory Drills Lab
 * ==============================================================================
 * Strictly targets ISO C99 standard (-std=c99 -Wall -Wextra -Werror -pedantic).
 *
 * Implements 10 rigorous unit-tested pointer and systems memory mechanics:
 *   1. Pointer arithmetic, scaling by sizeof(T), ptrdiff_t, array commutativity.
 *   2. Endianness detection: union vs pointer cast (validates little-endian x86_64).
 *   3. Struct padding and natural alignment calculation without hardcoded offsets.
 *   4. Generic pointer swapping via void ** indirection (swap_ptrs).
 *   5. Function pointer dispatch table for arithmetic/command operations.
 *   6. 2D array row-major flattening formula: Index(r, c) = r * COLS + c.
 *   7. Dynamic array reallocation simulation: geometric buffer growth & copying.
 *   8. String tokenization pointer state machine (re-entrant my_strtok_r).
 *   9. Array of pointers (int *arr[N]) vs Pointer to an array (int (*ptr)[N]).
 *  10. Complex declaration evaluation & simulation (function returning array ptr).
 * ==============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>

/* ==============================================================================
 * Function Prototypes (Strict C99 Prototypes)
 * ============================================================================== */
void swap_ptrs(void **a, void **b);
char *my_strtok_r(char *str, const char *delim, char **saveptr);
int (*(*get_raw_op_array(void))[3])(int);

void drill_01_pointer_arithmetic(void);
void drill_02_endianness_detection(void);
void drill_03_struct_padding_alignment(void);
void drill_04_generic_pointer_swap(void);
void drill_05_function_pointer_dispatch(void);
void drill_06_2d_array_row_major_flattening(void);
void drill_07_dynamic_reallocation_simulation(void);
void drill_08_pointer_state_machine_strtok(void);
void drill_09_array_of_pointers_vs_pointer_to_array(void);
void drill_10_complex_declaration_eval(void);

/* ==============================================================================
 * Drill 01: Pointer Arithmetic & Scaling
 * ==============================================================================
 * K&R Reference: Ch 5.3 (Pointers and Arrays), Ch 5.4 (Address Arithmetic).
 * Core Mechanics:
 *   - Adding integer k to pointer p of type T* scales memory address by k * sizeof(T).
 *   - Pointer subtraction (p2 - p1) computes distance in elements, yielding ptrdiff_t.
 *   - Byte distance is (uintptr_t)p2 - (uintptr_t)p1 == (p2 - p1) * sizeof(T).
 *   - Array subscript commutativity: arr[i] == *(arr + i) == *(i + arr) == i[arr].
 * ============================================================================== */
void drill_01_pointer_arithmetic(void)
{
    int arr[5] = {10, 20, 30, 40, 50};
    int *p1 = &arr[1]; /* Points to 20 */
    int *p2 = &arr[4]; /* Points to 50 */

    /* 1. Array subscript commutativity */
    assert(*(arr + 3) == 40);
    assert(arr[3] == 40);
    assert(3[arr] == 40);
    assert(*(3 + arr) == 40);

    /* 2. Pointer subtraction yields element count (ptrdiff_t) */
    ptrdiff_t elem_diff = p2 - p1;
    assert(elem_diff == 3);

    /* 3. Address byte difference scales by sizeof(int) */
    uintptr_t addr1 = (uintptr_t)p1;
    uintptr_t addr2 = (uintptr_t)p2;
    uintptr_t byte_diff = addr2 - addr1;
    assert(byte_diff == (uintptr_t)(3 * sizeof(int)));
    assert(byte_diff == (uintptr_t)elem_diff * sizeof(int));

    /* 4. Type scaling contrast with double (8 bytes) vs char (1 byte) */
    double darr[4] = {1.5, 2.5, 3.5, 4.5};
    double *dp0 = &darr[0];
    double *dp3 = &darr[3];
    assert(dp3 - dp0 == 3);
    assert((uintptr_t)dp3 - (uintptr_t)dp0 == 3 * sizeof(double));
    assert(sizeof(double) == 8);

    char carr[8] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H'};
    char *cp0 = &carr[0];
    char *cp5 = &carr[5];
    assert(cp5 - cp0 == 5);
    assert((uintptr_t)cp5 - (uintptr_t)cp0 == 5 * sizeof(char));
    assert(sizeof(char) == 1);

    printf("[PASS] Drill 01: Pointer Arithmetic & Scaling\n");
}

/* ==============================================================================
 * Drill 02: Endianness Detection (Union vs Pointer Cast)
 * ==============================================================================
 * K&R Reference: Ch 6.8 (Unions), Ch 5.1 (Pointers and Addresses).
 * Core Mechanics:
 *   - Multi-byte scalars in memory are laid out either Least Significant Byte
 *     first (Little-Endian) or Most Significant Byte first (Big-Endian).
 *   - Union overlay inspection: uint32_t val overlaid with uint8_t bytes[4].
 *   - Pointer cast inspection: dereference (uint8_t *)&val.
 *   - On x86_64 host (System V AMD64 ABI), endianness is strictly Little-Endian.
 * ============================================================================== */
void drill_02_endianness_detection(void)
{
    /* 32-bit test pattern: MSB is 0x01, LSB is 0x04 */
    const uint32_t test_word = 0x01020304U;

    /* Method A: Union overlay inspection */
    union {
        uint32_t word;
        uint8_t bytes[4];
    } endian_union;
    endian_union.word = test_word;

    /* Method B: Pointer casting to unsigned char / uint8_t pointer */
    const uint8_t *byte_ptr = (const uint8_t *)&test_word;

    /* Both methods must observe identical memory representation */
    assert(endian_union.bytes[0] == byte_ptr[0]);
    assert(endian_union.bytes[1] == byte_ptr[1]);
    assert(endian_union.bytes[2] == byte_ptr[2]);
    assert(endian_union.bytes[3] == byte_ptr[3]);

    /* Verification on x86_64: Little-endian orders lowest significant byte at lowest address */
    bool is_little_endian = (endian_union.bytes[0] == 0x04U);
    assert(is_little_endian == true);
    assert(byte_ptr[0] == 0x04U); /* LSB */
    assert(byte_ptr[1] == 0x03U);
    assert(byte_ptr[2] == 0x02U);
    assert(byte_ptr[3] == 0x01U); /* MSB */

    printf("[PASS] Drill 02: Endianness Detection (Host: Little-Endian)\n");
}

/* ==============================================================================
 * Drill 03: Struct Padding & Natural Alignment Calculation
 * ==============================================================================
 * K&R Reference: Ch 6.4 (Pointers to Structures), Ch 6.9 (Bit-fields & Alignment).
 * Core Mechanics:
 *   - ISO C99 requires compiler to naturally align members to their alignment boundary.
 *   - Padding bytes are inserted between members to satisfy alignment.
 *   - Total struct size is padded to a multiple of its largest member alignment.
 *   - Padding is calculated dynamically from pointer addresses and verified against offsetof().
 * ============================================================================== */
struct LayoutTrap {
    char a;     /* 1 byte, natural alignment 1 */
    /* 3 bytes padding expected here */
    int b;      /* 4 bytes, natural alignment 4 */
    char c;     /* 1 byte, natural alignment 1 */
    /* 7 bytes padding expected here */
    double d;   /* 8 bytes, natural alignment 8 */
};              /* Expected total size = 24 bytes (multiple of 8) */

struct LayoutOptimized {
    double d;   /* 8 bytes, offset 0 */
    int b;      /* 4 bytes, offset 8 */
    char a;     /* 1 byte,  offset 12 */
    char c;     /* 1 byte,  offset 13 */
    /* 2 bytes trailing padding to round to multiple of 8 */
};              /* Expected total size = 16 bytes */

void drill_03_struct_padding_alignment(void)
{
    struct LayoutTrap trap;
    memset(&trap, 0, sizeof(trap));

    /* Dynamic runtime calculation of offsets using pointer arithmetic */
    uintptr_t base_addr = (uintptr_t)&trap;
    size_t offset_a = (size_t)((uintptr_t)&trap.a - base_addr);
    size_t offset_b = (size_t)((uintptr_t)&trap.b - base_addr);
    size_t offset_c = (size_t)((uintptr_t)&trap.c - base_addr);
    size_t offset_d = (size_t)((uintptr_t)&trap.d - base_addr);

    /* Verify dynamic calculation against standard offsetof() macro */
    assert(offset_a == offsetof(struct LayoutTrap, a));
    assert(offset_b == offsetof(struct LayoutTrap, b));
    assert(offset_c == offsetof(struct LayoutTrap, c));
    assert(offset_d == offsetof(struct LayoutTrap, d));

    /* Verify ABI alignment offsets on x86_64 */
    assert(offset_a == 0);
    assert(offset_b == 4);  /* 3 bytes of padding after char a */
    assert(offset_c == 8);  /* directly follows 4-byte int b */
    assert(offset_d == 16); /* 7 bytes of padding after char c for 8-byte double alignment */
    assert(sizeof(struct LayoutTrap) == 24);

    /* Dynamic calculation of internal padding */
    size_t pad_after_a = offset_b - (offset_a + sizeof(trap.a));
    size_t pad_after_c = offset_d - (offset_c + sizeof(trap.c));
    size_t trailing_pad = sizeof(struct LayoutTrap) - (offset_d + sizeof(trap.d));
    assert(pad_after_a == 3);
    assert(pad_after_c == 7);
    assert(trailing_pad == 0);
    assert(pad_after_a + pad_after_c + trailing_pad == 10); /* 10 wasted padding bytes */

    /* Optimized struct ordering (descending alignment) */
    struct LayoutOptimized opt;
    memset(&opt, 0, sizeof(opt));

    uintptr_t opt_base = (uintptr_t)&opt;
    size_t opt_offset_d = (size_t)((uintptr_t)&opt.d - opt_base);
    size_t opt_offset_b = (size_t)((uintptr_t)&opt.b - opt_base);
    size_t opt_offset_a = (size_t)((uintptr_t)&opt.a - opt_base);
    size_t opt_offset_c = (size_t)((uintptr_t)&opt.c - opt_base);

    assert(opt_offset_d == offsetof(struct LayoutOptimized, d));
    assert(opt_offset_b == offsetof(struct LayoutOptimized, b));
    assert(opt_offset_a == offsetof(struct LayoutOptimized, a));
    assert(opt_offset_c == offsetof(struct LayoutOptimized, c));

    assert(opt_offset_d == 0);
    assert(opt_offset_b == 8);
    assert(opt_offset_a == 12);
    assert(opt_offset_c == 13);
    assert(sizeof(struct LayoutOptimized) == 16);

    size_t opt_trailing_pad = sizeof(struct LayoutOptimized) - (opt_offset_c + sizeof(opt.c));
    assert(opt_trailing_pad == 2); /* 2 bytes trailing padding */
    assert(sizeof(struct LayoutTrap) - sizeof(struct LayoutOptimized) == 8); /* 8 bytes saved */

    printf("[PASS] Drill 03: Struct Padding & Natural Alignment\n");
}

/* ==============================================================================
 * Drill 04: Generic Pointer Swapping (void **)
 * ==============================================================================
 * K&R Reference: Ch 5.2 (Pointers and Function Arguments), Ch 5.11 (Pointers to Functions).
 * Core Mechanics:
 *   - In C, all arguments are passed by value.
 *   - To modify a pointer variable p in the caller, caller must pass &p (address of pointer).
 *   - A generic pointer swapper receives two `void **` addresses and swaps the `void *` values.
 * ============================================================================== */
void swap_ptrs(void **a, void **b)
{
    assert(a != NULL && b != NULL);
    void *temp = *a;
    *a = *b;
    *b = temp;
}

void drill_04_generic_pointer_swap(void)
{
    /* Test Case A: Swapping string literal pointers */
    const char *str1 = "Alpha";
    const char *str2 = "Omega";
    const char *orig_str1 = str1;
    const char *orig_str2 = str2;

    swap_ptrs((void **)&str1, (void **)&str2);

    assert(str1 == orig_str2);
    assert(str2 == orig_str1);
    assert(strcmp(str1, "Omega") == 0);
    assert(strcmp(str2, "Alpha") == 0);

    /* Test Case B: Swapping integer heap/stack pointers */
    int val_x = 100;
    int val_y = 999;
    int *px = &val_x;
    int *py = &val_y;

    swap_ptrs((void **)&px, (void **)&py);

    assert(px == &val_y);
    assert(py == &val_x);
    assert(*px == 999);
    assert(*py == 100);

    /* Test Case C: Self-swap no-op */
    swap_ptrs((void **)&px, (void **)&px);
    assert(px == &val_y);
    assert(*px == 999);

    printf("[PASS] Drill 04: Generic Pointer Swapping (void **)\n");
}

/* ==============================================================================
 * Drill 05: Function Pointer Dispatch Table
 * ==============================================================================
 * K&R Reference: Ch 5.11 (Pointers to Functions).
 * Core Mechanics:
 *   - A function name evaluates to its entry point address in the .text section.
 *   - Function pointers enable table-driven dispatch and polymorphic behaviors.
 *   - Typedef creates clean aliases for function pointer signatures.
 * ============================================================================== */
typedef int (*binary_op_fn)(int, int);

static int op_add(int a, int b) { return a + b; }
static int op_sub(int a, int b) { return a - b; }
static int op_mul(int a, int b) { return a * b; }
static int op_div(int a, int b) { return (b != 0) ? (a / b) : 0; }

void drill_05_function_pointer_dispatch(void)
{
    /* Dispatch table array holding function pointers */
    binary_op_fn dispatch_table[4] = {
        op_add,
        op_sub,
        op_mul,
        op_div
    };

    const int x = 40;
    const int y = 8;

    /* Verify dispatch via array indexing */
    assert(dispatch_table[0](x, y) == 48);
    assert(dispatch_table[1](x, y) == 32);
    assert(dispatch_table[2](x, y) == 320);
    assert(dispatch_table[3](x, y) == 5);

    /* Verify dispatch via pointer traversal */
    binary_op_fn *curr_op = dispatch_table;
    assert((*curr_op)(x, y) == 48);
    curr_op++;
    assert((*curr_op)(x, y) == 32);
    curr_op++;
    assert((*curr_op)(x, y) == 320);
    curr_op++;
    assert((*curr_op)(x, y) == 5);

    /* Verify division by zero guard */
    assert(dispatch_table[3](x, 0) == 0);

    printf("[PASS] Drill 05: Function Pointer Dispatch Table\n");
}

/* ==============================================================================
 * Drill 06: 2D Array Row-Major Flattening
 * ==============================================================================
 * K&R Reference: Ch 5.7 (Multi-dimensional Arrays), Ch 5.8 (Initialization of Pointer Arrays).
 * Core Mechanics:
 *   - In C, 2D arrays are stored in contiguous memory in row-major order.
 *   - Elements of row r and column c are located at offset: (r * COLS + c) * sizeof(T).
 *   - Verification: &matrix[r][c] == &matrix[0][0] + (r * COLS + c).
 *   - Row decay: matrix[r] decays to pointer to first element of row r (&matrix[r][0]).
 *   - The end of row r is immediately contiguous with the start of row r+1.
 * ============================================================================== */
#define MATRIX_ROWS 3
#define MATRIX_COLS 4

void drill_06_2d_array_row_major_flattening(void)
{
    int matrix[MATRIX_ROWS][MATRIX_COLS] = {
        { 1,  2,  3,  4},
        { 5,  6,  7,  8},
        { 9, 10, 11, 12}
    };

    /* Flattened base pointer to element [0][0] */
    int *flat = &matrix[0][0];

    /* 1. Verify contiguous layout across row boundaries */
    assert(&matrix[0][3] + 1 == &matrix[1][0]);
    assert(&matrix[1][3] + 1 == &matrix[2][0]);

    /* 2. Verify all elements via the row-major formula: r * COLS + c */
    for (size_t r = 0; r < MATRIX_ROWS; ++r) {
        for (size_t c = 0; c < MATRIX_COLS; ++c) {
            size_t flat_index = r * MATRIX_COLS + c;
            /* Direct indexing vs flattened pointer arithmetic */
            assert(matrix[r][c] == *(flat + flat_index));
            assert(matrix[r][c] == flat[flat_index]);
            /* Address equality check */
            assert(&matrix[r][c] == (flat + flat_index));
            /* Pointer-to-pointer dereferencing equivalences */
            assert(matrix[r][c] == *(*(matrix + r) + c));
            assert(matrix[r][c] == (*(matrix + r))[c]);
            assert(matrix[r][c] == r[matrix][c]);
        }
    }

    /* 3. Explicit check on boundary corner elements */
    assert(matrix[2][3] == 12);
    assert(*(flat + (2 * MATRIX_COLS + 3)) == 12);
    assert(flat[2 * MATRIX_COLS + 3] == 12);

    /* 4. Type scaling of array pointer arithmetic */
    /* matrix decays to pointer to array of 4 ints: int (*)[4] */
    int (*row_ptr)[MATRIX_COLS] = matrix;
    assert((uintptr_t)(row_ptr + 1) - (uintptr_t)row_ptr == MATRIX_COLS * sizeof(int));
    assert((*row_ptr)[2] == 3);
    assert((*(row_ptr + 1))[2] == 7);
    assert((*(row_ptr + 2))[2] == 11);

    printf("[PASS] Drill 06: 2D Array Row-Major Flattening\n");
}

/* ==============================================================================
 * Drill 07: Dynamic Reallocation Simulation
 * ==============================================================================
 * K&R Reference: Ch 5.4 (Address Arithmetic), Ch 8.7 (Example - A Storage Allocator).
 * Core Mechanics:
 *   - Simulates geometric growth (doubling capacity) for dynamic memory buffers.
 *   - Allocates new memory, copies existing elements via pointer loop,
 *     zeroes old buffer to prevent information leakage, frees old buffer,
 *     and updates the buffer pointer and capacity.
 *   - Exercises real heap allocation and guarantees zero memory leaks.
 * ============================================================================== */
typedef struct {
    int *data;
    size_t size;
    size_t capacity;
} DynBuffer;

static void dynbuf_init(DynBuffer *buf, size_t initial_cap)
{
    assert(buf != NULL);
    assert(initial_cap > 0);
    buf->data = (int *)malloc(initial_cap * sizeof(int));
    assert(buf->data != NULL);
    buf->size = 0;
    buf->capacity = initial_cap;
}

static void dynbuf_push(DynBuffer *buf, int val)
{
    assert(buf != NULL);
    if (buf->size >= buf->capacity) {
        size_t new_cap = buf->capacity * 2;
        int *new_data = (int *)malloc(new_cap * sizeof(int));
        assert(new_data != NULL);

        /* Genuine element copy via pointer traversal */
        int *src = buf->data;
        int *dst = new_data;
        for (size_t i = 0; i < buf->size; ++i) {
            *dst++ = *src++;
        }

        /* Cleanse stale buffer before freeing */
        memset(buf->data, 0, buf->capacity * sizeof(int));
        free(buf->data);

        buf->data = new_data;
        buf->capacity = new_cap;
    }
    buf->data[buf->size++] = val;
}

static void dynbuf_destroy(DynBuffer *buf)
{
    if (buf != NULL && buf->data != NULL) {
        memset(buf->data, 0, buf->capacity * sizeof(int));
        free(buf->data);
        buf->data = NULL;
        buf->size = 0;
        buf->capacity = 0;
    }
}

void drill_07_dynamic_reallocation_simulation(void)
{
    DynBuffer buf;
    dynbuf_init(&buf, 4);
    assert(buf.capacity == 4);
    assert(buf.size == 0);

    /* Fill initial buffer without reallocation */
    for (int i = 0; i < 4; ++i) {
        dynbuf_push(&buf, (i + 1) * 10);
    }
    assert(buf.size == 4);
    assert(buf.capacity == 4);
    for (int i = 0; i < 4; ++i) {
        assert(buf.data[i] == (i + 1) * 10);
    }

    /* 5th push triggers first geometric growth: cap 4 -> 8 */
    dynbuf_push(&buf, 50);
    assert(buf.size == 5);
    assert(buf.capacity == 8);
    assert(buf.data[4] == 50);

    /* Add elements 6, 7, 8 */
    dynbuf_push(&buf, 60);
    dynbuf_push(&buf, 70);
    dynbuf_push(&buf, 80);
    assert(buf.size == 8);
    assert(buf.capacity == 8);

    /* 9th push triggers second geometric growth: cap 8 -> 16 */
    dynbuf_push(&buf, 90);
    assert(buf.size == 9);
    assert(buf.capacity == 16);

    /* Verify all 9 elements are intact */
    for (int i = 0; i < 9; ++i) {
        assert(buf.data[i] == (i + 1) * 10);
    }

    dynbuf_destroy(&buf);
    assert(buf.data == NULL);
    assert(buf.size == 0);
    assert(buf.capacity == 0);

    printf("[PASS] Drill 07: Dynamic Reallocation Simulation\n");
}

/* ==============================================================================
 * Drill 08: Pointer State Machine Tokenizer (my_strtok_r)
 * ==============================================================================
 * K&R Reference: Ch 5.5 (Character Pointers and Functions).
 * Core Mechanics:
 *   - Re-entrant, thread-safe string tokenizer simulating strtok_r using pointer scanning.
 *   - Preserves state across calls using a caller-provided save pointer (`char **saveptr`).
 *   - Skips consecutive delimiter bytes, identifies token boundary, inserts '\0',
 *     and advances saveptr to subsequent character.
 * ============================================================================== */
static bool is_delim(char ch, const char *delim)
{
    while (*delim != '\0') {
        if (ch == *delim) {
            return true;
        }
        delim++;
    }
    return false;
}

char *my_strtok_r(char *str, const char *delim, char **saveptr)
{
    assert(delim != NULL && saveptr != NULL);

    char *curr = str;
    if (curr == NULL) {
        curr = *saveptr;
    }

    if (curr == NULL) {
        return NULL;
    }

    /* 1. Skip leading delimiters */
    while (*curr != '\0' && is_delim(*curr, delim)) {
        curr++;
    }

    /* If end of string reached with only delimiters, no token exists */
    if (*curr == '\0') {
        *saveptr = NULL;
        return NULL;
    }

    /* 2. Token start identified */
    char *token_start = curr;

    /* 3. Scan until next delimiter or null terminator */
    while (*curr != '\0' && !is_delim(*curr, delim)) {
        curr++;
    }

    if (*curr == '\0') {
        /* Token reached end of string */
        *saveptr = NULL;
    } else {
        /* Terminate token and update save pointer to next character */
        *curr = '\0';
        *saveptr = curr + 1;
    }

    return token_start;
}

void drill_08_pointer_state_machine_strtok(void)
{
    /* Test Case A: Standard comma-delimited tokens */
    char input1[] = "GATE,CSE,SYSTEMS,2027";
    char *saveptr = NULL;

    char *tok1 = my_strtok_r(input1, ",", &saveptr);
    assert(tok1 != NULL && strcmp(tok1, "GATE") == 0);
    assert(saveptr != NULL);

    char *tok2 = my_strtok_r(NULL, ",", &saveptr);
    assert(tok2 != NULL && strcmp(tok2, "CSE") == 0);
    assert(saveptr != NULL);

    char *tok3 = my_strtok_r(NULL, ",", &saveptr);
    assert(tok3 != NULL && strcmp(tok3, "SYSTEMS") == 0);
    assert(saveptr != NULL);

    char *tok4 = my_strtok_r(NULL, ",", &saveptr);
    assert(tok4 != NULL && strcmp(tok4, "2027") == 0);

    char *tok5 = my_strtok_r(NULL, ",", &saveptr);
    assert(tok5 == NULL);
    assert(saveptr == NULL);

    /* Test Case B: Multiple consecutive delimiters, leading & trailing */
    char input2[] = ":::hello;;;world::;foo;;";
    saveptr = NULL;
    const char *delims = ":;";

    char *t_a = my_strtok_r(input2, delims, &saveptr);
    assert(t_a != NULL && strcmp(t_a, "hello") == 0);

    char *t_b = my_strtok_r(NULL, delims, &saveptr);
    assert(t_b != NULL && strcmp(t_b, "world") == 0);

    char *t_c = my_strtok_r(NULL, delims, &saveptr);
    assert(t_c != NULL && strcmp(t_c, "foo") == 0);

    char *t_d = my_strtok_r(NULL, delims, &saveptr);
    assert(t_d == NULL);
    assert(saveptr == NULL);

    /* Test Case C: String containing only delimiters */
    char input3[] = ";;;;;";
    saveptr = NULL;
    char *t_empty = my_strtok_r(input3, ";", &saveptr);
    assert(t_empty == NULL);
    assert(saveptr == NULL);

    printf("[PASS] Drill 08: Pointer State Machine Tokenizer\n");
}

/* ==============================================================================
 * Drill 09: Array of Pointers vs Pointer to Array
 * ==============================================================================
 * K&R Reference: Ch 5.6 (Pointer Arrays), Ch 5.7 (Multi-dimensional Arrays).
 * Core Mechanics:
 *   - int *arr[N] is an Array of N pointers to int.
 *     sizeof(arr) == N * sizeof(int *) (40 bytes on 64-bit systems).
 *     arr + 1 advances pointer by sizeof(int *) = 8 bytes.
 *   - int (*ptr)[N] is a Pointer to an array of N ints.
 *     sizeof(ptr) == sizeof(void *) (8 bytes on 64-bit systems).
 *     sizeof(*ptr) == N * sizeof(int) (20 bytes for N=5).
 *     ptr + 1 advances pointer by N * sizeof(int) = 20 bytes!
 * ============================================================================== */
void drill_09_array_of_pointers_vs_pointer_to_array(void)
{
    /* 1. Array of Pointers: int *arr[5] */
    int v0 = 10, v1 = 20, v2 = 30, v3 = 40, v4 = 50;
    int *arr[5] = { &v0, &v1, &v2, &v3, &v4 };

    /* Verify size of pointer array */
    assert(sizeof(arr) == 5 * sizeof(int *));
    assert(sizeof(arr) == 40); /* On 64-bit platform */

    /* Verify arithmetic step size: advances by sizeof(int *) = 8 bytes */
    uintptr_t arr_addr0 = (uintptr_t)arr;
    uintptr_t arr_addr1 = (uintptr_t)(arr + 1);
    assert(arr_addr1 - arr_addr0 == sizeof(int *));
    assert(arr_addr1 - arr_addr0 == 8);

    /* Access values through array of pointers */
    assert(*arr[0] == 10);
    assert(*arr[2] == 30);
    assert(*(*(arr + 2)) == 30);
    assert(*arr[4] == 50);

    /* 2. Pointer to an Array: int (*ptr)[5] */
    int grid[5] = { 100, 200, 300, 400, 500 };
    int (*ptr)[5] = &grid;

    /* Verify size of pointer vs size of pointed-to array */
    assert(sizeof(ptr) == sizeof(void *));
    assert(sizeof(ptr) == 8); /* Pointer itself is 8 bytes */
    assert(sizeof(*ptr) == 5 * sizeof(int));
    assert(sizeof(*ptr) == 20); /* Pointed-to array is 20 bytes */

    /* Pointer arithmetic step size: ptr + 1 advances by 5 * sizeof(int) = 20 bytes! */
    uintptr_t ptr_addr0 = (uintptr_t)ptr;
    uintptr_t ptr_addr1 = (uintptr_t)(ptr + 1);
    assert(ptr_addr1 - ptr_addr0 == 5 * sizeof(int));
    assert(ptr_addr1 - ptr_addr0 == 20);

    /* Access values through pointer to array */
    assert((*ptr)[0] == 100);
    assert((*ptr)[2] == 300);
    assert(*(*ptr + 2) == 300);
    assert((*ptr)[4] == 500);

    /* Array of 2 arrays of 5 ints to demonstrate multi-element jump */
    int two_grids[2][5] = {
        {1, 2, 3, 4, 5},
        {6, 7, 8, 9, 10}
    };
    int (*p_grid)[5] = two_grids;
    assert((*p_grid)[0] == 1);
    assert((*(p_grid + 1))[0] == 6); /* Jumps entire 20-byte first array */
    assert((*(p_grid + 1))[4] == 10);

    printf("[PASS] Drill 09: Array of Pointers vs Pointer to Array\n");
}

/* ==============================================================================
 * Drill 10: Complex Declaration Evaluation & Simulation
 * ==============================================================================
 * K&R Reference: Ch 5.12 (Complicated Declarations).
 * Core Mechanics:
 *   - Evaluates complex declaration using the Right-Left rule.
 *   - Target complex signature:
 *       int (*(*get_raw_op_array(void))[3])(int)
 *     1. get_raw_op_array(void): function returning ...
 *     2. *: pointer to ...
 *     3. [3]: array of 3 ...
 *     4. *: pointers to ...
 *     5. (int): functions taking int and returning ...
 *     6. int: int!
 *   - Invokes all 3 operations through the raw returned pointer to array of function pointers.
 * ============================================================================== */
static int fn_square(int x) { return x * x; }
static int fn_cube(int x) { return x * x * x; }
static int fn_negate(int x) { return -x; }

/* The static backing array of 3 function pointers */
static int (*s_op_table[3])(int) = {
    fn_square,
    fn_cube,
    fn_negate
};

/* Raw declaration without typedefs */
int (*(*get_raw_op_array(void))[3])(int)
{
    return &s_op_table;
}

/* Equivalent clean declarations via typedef */
typedef int (*UnaryOpFn)(int);
typedef UnaryOpFn OpTable[3];
typedef OpTable *(*OpTableGetterFn)(void);

void drill_10_complex_declaration_eval(void)
{
    /* 1. Directly invoke via the raw complex function signature */
    int (*(*p_op_array)[3])(int) = get_raw_op_array();

    assert(p_op_array == &s_op_table);
    assert((*p_op_array)[0] == fn_square);
    assert((*p_op_array)[1] == fn_cube);
    assert((*p_op_array)[2] == fn_negate);

    /* 2. Execute operations through the raw complex pointer */
    assert((*p_op_array)[0](5) == 25);
    assert((*p_op_array)[1](3) == 27);
    assert((*p_op_array)[2](42) == -42);

    /* 3. Function pointer variable storing the getter function */
    int (*(*(*getter_ptr)(void))[3])(int) = get_raw_op_array;
    int (*(*p_ops_via_ptr)[3])(int) = getter_ptr();
    assert((*p_ops_via_ptr)[0](7) == 49);
    assert((*p_ops_via_ptr)[1](4) == 64);
    assert((*p_ops_via_ptr)[2](-15) == 15);

    /* 4. Semantic equivalence with typedef alias */
    OpTableGetterFn typedef_getter = get_raw_op_array;
    OpTable *typed_ops = typedef_getter();
    assert((*typed_ops)[0](6) == 36);
    assert((*typed_ops)[1](5) == 125);
    assert((*typed_ops)[2](100) == -100);

    printf("[PASS] Drill 10: Complex Declaration Evaluation\n");
}

/* ==============================================================================
 * Main Execution Entry Point
 * ============================================================================== */
int main(void)
{
    printf("==================================================================\n");
    printf("GATE CSE C Systems Lab: Pointer & Memory Drills Gauntlet\n");
    printf("==================================================================\n");

    drill_01_pointer_arithmetic();
    drill_02_endianness_detection();
    drill_03_struct_padding_alignment();
    drill_04_generic_pointer_swap();
    drill_05_function_pointer_dispatch();
    drill_06_2d_array_row_major_flattening();
    drill_07_dynamic_reallocation_simulation();
    drill_08_pointer_state_machine_strtok();
    drill_09_array_of_pointers_vs_pointer_to_array();
    drill_10_complex_declaration_eval();

    printf("==================================================================\n");
    printf("All 10 Pointer Drills Passed with Zero Errors!\n");
    printf("==================================================================\n");

    return 0;
}
