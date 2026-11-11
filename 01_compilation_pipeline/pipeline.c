/*
 * pipeline.c — Demonstration of the 4 C Compilation Stages
 *
 * This program demonstrates:
 *   1. Preprocessing: Macro expansion, conditional compilation, stringification
 *   2. Compilation: Compiler optimizations (-O0 vs -O2), stack vs register usage
 *   3. Assembly: Relocatable ELF object file generation with unresolved symbols
 *   4. Linking: Symbol resolution and execution via standard C library runtime
 *
 * Standard: ISO C99 (-std=c99 -Wall -Wextra -Werror -pedantic)
 */

#include <stdio.h>

#define LAB_STAGE_NAME PIPELINE_DEMO
#define STRINGIFY_INTERNAL(x) #x
#define STRINGIFY(x) STRINGIFY_INTERNAL(x)

#define SQUARE(x) ((x) * (x))
#define ARRAY_CAPACITY 64

#ifdef ENABLE_VERBOSE_LOGS
#define LOG_MESSAGE(msg) printf("[LOG] %s\n", (msg))
#else
#define LOG_MESSAGE(msg) ((void)0)
#endif

/* Function prototypes */
int sum_squares(int n);
int dead_code_elimination(int x);
int constant_folding(void);
int main(void);

/*
 * Calculates sum of squares from 1 to n: sum = 1^2 + 2^2 + ... + n^2
 * Under -O0: Repeated memory access to stack variables (%rbp offsets).
 * Under -O2: Loop unrolling and register usage (%eax, %edx, %ecx).
 */
int sum_squares(int n)
{
    int accumulator = 0;
    for (int i = 1; i <= n; ++i) {
        accumulator += SQUARE(i);
    }
    return accumulator;
}

/*
 * Demonstrates dead code elimination:
 * The condition (x * 0 != 0) is mathematically impossible.
 * Under -O0: Branch instruction is generated.
 * Under -O2: The dead branch is completely eliminated from assembly.
 */
int dead_code_elimination(int x)
{
    if ((x * 0) != 0) {
        return 999999; /* Dead code branch */
    }
    return x * 2;
}

/*
 * Demonstrates constant folding:
 * Under -O0: Multiplication instructions are emitted.
 * Under -O2: Computed directly at compile time into literal 720.
 */
int constant_folding(void)
{
    const int a = 2 * 3 * 4 * 5 * 6;
    return a;
}

int main(void)
{
    LOG_MESSAGE("Executing compilation pipeline demonstration");

    const int n = 10;
    const int sum = sum_squares(n);
    const int folded = constant_folding();
    const int doubled = dead_code_elimination(21);

    printf("Module: %s\n", STRINGIFY(LAB_STAGE_NAME));
    printf("Capacity: %d\n", ARRAY_CAPACITY);
    printf("Sum of squares (1..%d) = %d\n", n, sum);
    printf("Constant folded value = %d\n", folded);
    printf("Dead code elimination test = %d\n", doubled);

    return 0;
}
