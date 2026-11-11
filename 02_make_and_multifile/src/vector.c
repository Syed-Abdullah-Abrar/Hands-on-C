/*
 * vector.c — Dynamic Vector Implementation
 *
 * Demonstrates:
 *   - Translation unit scoping and static helper functions (internal linkage)
 *   - Dynamic heap memory management using malloc, realloc, and free
 *   - Zero undefined behavior with boundary validation and NULL checks
 *
 * Standard: ISO C99 (-std=c99 -Wall -Wextra -Werror -pedantic)
 */

#include "vector.h"
#include <stdlib.h>
#include <stdint.h>

#define VECTOR_DEFAULT_CAPACITY 8
#define VECTOR_GROWTH_FACTOR    2

/* Private static helper with internal linkage */
static int vector_grow(Vector *v);

static int vector_grow(Vector *v)
{
    size_t new_capacity;
    if (v->capacity == 0) {
        new_capacity = VECTOR_DEFAULT_CAPACITY;
    } else {
        if (v->capacity > SIZE_MAX / VECTOR_GROWTH_FACTOR) {
            return VECTOR_ERR_NOMEM; /* Prevent arithmetic overflow on size_t */
        }
        new_capacity = v->capacity * VECTOR_GROWTH_FACTOR;
    }

    if (new_capacity > SIZE_MAX / sizeof(int)) {
        return VECTOR_ERR_NOMEM;
    }

    int *new_data = (int *)realloc(v->data, new_capacity * sizeof(int));
    if (new_data == NULL) {
        return VECTOR_ERR_NOMEM;
    }

    v->data = new_data;
    v->capacity = new_capacity;
    return VECTOR_SUCCESS;
}

int vector_init(Vector *v, size_t initial_capacity)
{
    if (v == NULL) {
        return VECTOR_ERR_NULL;
    }

    v->size = 0;
    if (initial_capacity == 0) {
        v->data = NULL;
        v->capacity = 0;
        return VECTOR_SUCCESS;
    }

    if (initial_capacity > SIZE_MAX / sizeof(int)) {
        return VECTOR_ERR_NOMEM;
    }

    v->data = (int *)malloc(initial_capacity * sizeof(int));
    if (v->data == NULL) {
        v->capacity = 0;
        return VECTOR_ERR_NOMEM;
    }

    v->capacity = initial_capacity;
    return VECTOR_SUCCESS;
}

int vector_push(Vector *v, int value)
{
    if (v == NULL) {
        return VECTOR_ERR_NULL;
    }

    if (v->size >= v->capacity) {
        int status = vector_grow(v);
        if (status != VECTOR_SUCCESS) {
            return status;
        }
    }

    v->data[v->size] = value;
    v->size++;
    return VECTOR_SUCCESS;
}

int vector_pop(Vector *v, int *out_value)
{
    if (v == NULL) {
        return VECTOR_ERR_NULL;
    }

    if (v->size == 0) {
        return VECTOR_ERR_OUT_OF_BOUNDS;
    }

    v->size--;
    if (out_value != NULL) {
        *out_value = v->data[v->size];
    }

    return VECTOR_SUCCESS;
}

int vector_get(const Vector *v, size_t index, int *out_value)
{
    if (v == NULL || out_value == NULL) {
        return VECTOR_ERR_NULL;
    }

    if (index >= v->size) {
        return VECTOR_ERR_OUT_OF_BOUNDS;
    }

    *out_value = v->data[index];
    return VECTOR_SUCCESS;
}

int vector_set(Vector *v, size_t index, int value)
{
    if (v == NULL) {
        return VECTOR_ERR_NULL;
    }

    if (index >= v->size) {
        return VECTOR_ERR_OUT_OF_BOUNDS;
    }

    v->data[index] = value;
    return VECTOR_SUCCESS;
}

size_t vector_size(const Vector *v)
{
    return (v != NULL) ? v->size : 0;
}

size_t vector_capacity(const Vector *v)
{
    return (v != NULL) ? v->capacity : 0;
}

void vector_free(Vector *v)
{
    if (v != NULL) {
        free(v->data);
        v->data = NULL;
        v->size = 0;
        v->capacity = 0;
    }
}
