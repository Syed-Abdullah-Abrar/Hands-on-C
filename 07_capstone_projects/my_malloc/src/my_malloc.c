#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "my_malloc.h"

#include <sys/mman.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>

#define ARENA_CHUNK_SIZE (64 * 1024)  /* 64 KiB default expansion unit */
#define MAX_ARENAS 2048

typedef struct {
    void*  addr;
    size_t size;
} arena_record_t;

static arena_record_t g_arenas[MAX_ARENAS];
static size_t g_num_arenas = 0;
static size_t g_total_heap_bytes = 0;

static block_header_t base;
static block_header_t* freep = NULL;

static block_header_t* morecore(size_t total_size);
static int is_in_free_list(const block_header_t* target);

static int is_in_free_list(const block_header_t* target) {
    if (freep == NULL || target == NULL || target == &base) {
        return 0;
    }
    block_header_t* curr = freep->s.next;
    block_header_t* start = curr;
    do {
        if (curr == target && curr->s.is_free) {
            return 1;
        }
        curr = curr->s.next;
    } while (curr != start);
    return 0;
}

static block_header_t* morecore(size_t total_size) {
    if (g_num_arenas >= MAX_ARENAS) {
        errno = ENOMEM;
        return NULL;
    }

    size_t chunk_bytes = ARENA_CHUNK_SIZE;
    if (total_size > chunk_bytes) {
        chunk_bytes = ((total_size + ARENA_CHUNK_SIZE - 1) / ARENA_CHUNK_SIZE) * ARENA_CHUNK_SIZE;
    }

    void* p = mmap(NULL, chunk_bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) {
        errno = ENOMEM;
        return NULL;
    }

    g_arenas[g_num_arenas].addr = p;
    g_arenas[g_num_arenas].size = chunk_bytes;
    g_num_arenas++;
    g_total_heap_bytes += chunk_bytes;

    block_header_t* bp = (block_header_t*)p;
    bp->s.size = chunk_bytes;
    bp->s.is_free = 0;
    bp->s.next = NULL;
    bp->s.prev = NULL;

    my_free((void*)(bp + 1));
    return freep;
}

void* my_malloc(size_t size) {
    if (size == 0) {
        return NULL;
    }

    if (size > (SIZE_MAX - HEADER_SIZE - ALIGNMENT)) {
        errno = ENOMEM;
        return NULL;
    }

    size_t aligned_size = ALIGN(size);
    size_t required_total = HEADER_SIZE + aligned_size;

    if (freep == NULL) {
        base.s.next = &base;
        base.s.prev = &base;
        base.s.size = 0;
        base.s.is_free = 0;
        freep = &base;
    }

    block_header_t* curr = freep->s.next;
    block_header_t* start = curr;
    int looped_once = 0;

    while (1) {
        if (curr != &base && curr->s.is_free && curr->s.size >= required_total) {
            size_t excess = curr->s.size - required_total;
            if (excess >= MIN_BLOCK_SIZE) {
                block_header_t* remainder = (block_header_t*)((char*)curr + required_total);
                remainder->s.size = excess;
                remainder->s.is_free = 1;
                remainder->s.next = curr->s.next;
                remainder->s.prev = curr->s.prev;
                curr->s.prev->s.next = remainder;
                curr->s.next->s.prev = remainder;
                freep = remainder;
                curr->s.size = required_total;
            } else {
                curr->s.prev->s.next = curr->s.next;
                curr->s.next->s.prev = curr->s.prev;
                freep = curr->s.prev;
            }
            curr->s.is_free = 0;
            curr->s.next = NULL;
            curr->s.prev = NULL;
            return (void*)(curr + 1);
        }

        curr = curr->s.next;
        if (curr == start) {
            if (looped_once) {
                errno = ENOMEM;
                return NULL;
            }
            block_header_t* new_freep = morecore(required_total);
            if (new_freep == NULL) {
                errno = ENOMEM;
                return NULL;
            }
            looped_once = 1;
            curr = freep;
            start = curr;
        }
    }
}

void my_free(void* ptr) {
    if (ptr == NULL) {
        return;
    }

    block_header_t* bp = ((block_header_t*)ptr) - 1;
    if (bp->s.is_free != 0) {
        return; /* Double-free protection */
    }
    bp->s.is_free = 1;

    if (freep == NULL) {
        base.s.next = &base;
        base.s.prev = &base;
        base.s.size = 0;
        base.s.is_free = 0;
        freep = &base;
    }

    block_header_t* p = freep;
    for (; !(bp > p && bp < p->s.next); p = p->s.next) {
        if (p >= p->s.next && (bp > p || bp < p->s.next)) {
            break;
        }
    }

    /* Coalesce forward with upper neighbor */
    if ((p->s.next != &base) && ((char*)bp + bp->s.size == (char*)p->s.next)) {
        block_header_t* upper = p->s.next;
        bp->s.size += upper->s.size;
        bp->s.next = upper->s.next;
        bp->s.next->s.prev = bp;
    } else {
        bp->s.next = p->s.next;
        p->s.next->s.prev = bp;
    }

    /* Coalesce backward with lower neighbor */
    if ((p != &base) && ((char*)p + p->s.size == (char*)bp)) {
        p->s.size += bp->s.size;
        p->s.next = bp->s.next;
        bp->s.next->s.prev = p;
        bp = p;
    } else {
        p->s.next = bp;
        bp->s.prev = p;
    }

    freep = bp->s.prev;
}

void* my_realloc(void* ptr, size_t size) {
    if (ptr == NULL) {
        return my_malloc(size);
    }
    if (size == 0) {
        my_free(ptr);
        return NULL;
    }

    if (size > (SIZE_MAX - HEADER_SIZE - ALIGNMENT)) {
        errno = ENOMEM;
        return NULL;
    }

    block_header_t* header = ((block_header_t*)ptr) - 1;
    size_t current_payload = header->s.size - HEADER_SIZE;
    size_t needed_payload = ALIGN(size);
    size_t needed_total = HEADER_SIZE + needed_payload;

    /* Case A: Shrinking or identical size */
    if (needed_total <= header->s.size) {
        size_t excess = header->s.size - needed_total;
        if (excess >= MIN_BLOCK_SIZE) {
            header->s.size = needed_total;
            block_header_t* remainder = (block_header_t*)((char*)header + needed_total);
            remainder->s.size = excess;
            remainder->s.is_free = 0;
            remainder->s.next = NULL;
            remainder->s.prev = NULL;
            my_free((void*)(remainder + 1));
        }
        return ptr;
    }

    /* Case B: Expanding in-place into contiguous upper free block */
    block_header_t* successor = (block_header_t*)((char*)header + header->s.size);
    if (is_in_free_list(successor) && (header->s.size + successor->s.size >= needed_total)) {
        /* Unlink successor from free list */
        successor->s.prev->s.next = successor->s.next;
        successor->s.next->s.prev = successor->s.prev;
        if (freep == successor) {
            freep = successor->s.prev;
        }

        size_t combined = header->s.size + successor->s.size;
        size_t excess = combined - needed_total;
        if (excess >= MIN_BLOCK_SIZE) {
            header->s.size = needed_total;
            block_header_t* remainder = (block_header_t*)((char*)header + needed_total);
            remainder->s.size = excess;
            remainder->s.is_free = 0;
            remainder->s.next = NULL;
            remainder->s.prev = NULL;
            my_free((void*)(remainder + 1));
        } else {
            header->s.size = combined;
        }
        return ptr;
    }

    /* Case C: Out-of-place reallocation */
    void* new_ptr = my_malloc(size);
    if (new_ptr == NULL) {
        return NULL;
    }
    size_t copy_size = (current_payload < size) ? current_payload : size;
    memcpy(new_ptr, ptr, copy_size);
    my_free(ptr);
    return new_ptr;
}

size_t my_malloc_get_free_chunk_count(void) {
    if (freep == NULL) {
        return 0;
    }
    size_t count = 0;
    block_header_t* curr = freep->s.next;
    block_header_t* start = curr;
    do {
        if (curr != &base && curr->s.is_free) {
            count++;
        }
        curr = curr->s.next;
    } while (curr != start);
    return count;
}

size_t my_malloc_get_total_heap_bytes(void) {
    return g_total_heap_bytes;
}

void my_malloc_reset(void) {
    for (size_t i = 0; i < g_num_arenas; i++) {
        munmap(g_arenas[i].addr, g_arenas[i].size);
    }
    g_num_arenas = 0;
    g_total_heap_bytes = 0;
    base.s.next = &base;
    base.s.prev = &base;
    base.s.size = 0;
    base.s.is_free = 0;
    freep = NULL;
}
