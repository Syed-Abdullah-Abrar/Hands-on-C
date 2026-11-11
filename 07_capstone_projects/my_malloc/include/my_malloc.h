#ifndef MY_MALLOC_H
#define MY_MALLOC_H

#include <stddef.h>
#include <stdint.h>

#define ALIGNMENT 16
#define ALIGN(size) (((size) + (ALIGNMENT - 1)) & ~(size_t)(ALIGNMENT - 1))

typedef union block_header {
    struct {
        size_t size;                      /* Total block size in bytes (header + payload) */
        size_t is_free;                   /* 1 = Free, 0 = Allocated */
        union block_header* next;         /* Pointer to next block in circular list */
        union block_header* prev;         /* Pointer to prev block in circular list */
    } s;
    long double _align_ld;
    uint8_t     _pad[32];                 /* Exactly 32 bytes on 64-bit architectures */
} block_header_t;

#define HEADER_SIZE sizeof(block_header_t)
#define MIN_BLOCK_SIZE (HEADER_SIZE + ALIGNMENT)  /* 32 + 16 = 48 bytes */

void*  my_malloc(size_t size);
void   my_free(void* ptr);
void*  my_realloc(void* ptr, size_t size);

/* Inspection & Debug API for unit testing */
size_t my_malloc_get_free_chunk_count(void);
size_t my_malloc_get_total_heap_bytes(void);
void   my_malloc_reset(void);             /* For test isolation */

#endif /* MY_MALLOC_H */
