#include <stdio.h>

/* 1. Object-like macros */
#define MAX_SIZE 100
#define PI 3.14159

/* 2. Function-like macros */
#define SQUARE(x) ((x) * (x))
#define ADD(a, b) ((a) + (b))

/* 3. Stringification */
#define TO_STRING(x) #x

/* 4. Token pasting */
#define JOIN(a, b) a##b

/* 5. Conditional compilation */
#define DEBUG 1

int main(void)
{
    /* Object-like macros */
    printf("MAX_SIZE: %d\n", MAX_SIZE);
    printf("PI: %.5f\n", PI);

    /* Function-like macros */
    printf("SQUARE(5): %d\n", SQUARE(5));
    printf("ADD(10, 20): %d\n", ADD(10, 20));

    /* Stringification */
    printf("Stringification: %s\n", TO_STRING(Hello));

    /* Token pasting */
    int sensor1 = 42;
    printf("Token pasting: %d\n", JOIN(sensor, 1));

    /* Conditional compilation */
#if DEBUG
    printf("Debug mode enabled\n");
#else
    printf("Debug mode disabled\n");
#endif

    return 0;
}
