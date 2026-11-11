#ifndef VECTOR_H
#define VECTOR_H

#include <stddef.h>

/*
 * Vector — Dynamic array for integer elements.
 * Adheres to ISO C99 standards with strict bounds checking
 * and explicit memory management.
 */
typedef struct {
    int *data;
    size_t size;
    size_t capacity;
} Vector;

/* Error status codes */
#define VECTOR_SUCCESS           0
#define VECTOR_ERR_NULL         -1
#define VECTOR_ERR_NOMEM        -2
#define VECTOR_ERR_OUT_OF_BOUNDS -3

/* Public Function Prototypes */
int vector_init(Vector *v, size_t initial_capacity);
int vector_push(Vector *v, int value);
int vector_pop(Vector *v, int *out_value);
int vector_get(const Vector *v, size_t index, int *out_value);
int vector_set(Vector *v, size_t index, int value);
size_t vector_size(const Vector *v);
size_t vector_capacity(const Vector *v);
void vector_free(Vector *v);

#endif /* VECTOR_H */
