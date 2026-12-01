/*
 * ref_cache_ladder.c — Contiguous mmap Arena Cache-Hierarchy Latency Probe
 *
 * Allocates a single contiguous anonymous virtual-memory arena via `mmap(2)`
 * (zero fragmented `malloc`!) and builds a pseudo-random Sattolo pointer-chasing
 * cycle of 64-byte cache-line nodes so hardware stream prefetchers cannot cheat.
 *
 * Run pinned to Golden Cove P-core (48 KiB L1d) vs Gracemont E-core (32 KiB L1d):
 *   taskset -c 0 ./build/ref_cache_ladder
 *   taskset -c 8 ./build/ref_cache_ladder
 */

#include "c99_flightcheck.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>

typedef struct cache_line_node {
    uint32_t next_idx;
    unsigned char pad[HOST_CACHE_LINE_BYTES - sizeof(uint32_t)];
} cache_line_node_t;

C99_STATIC_ASSERT(sizeof(cache_line_node_t) == 64U, node_is_exact_cache_line);

static uint64_t mono_ns(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0U;
    }
    return ((uint64_t)ts.tv_sec * UINT64_C(1000000000)) + (uint64_t)ts.tv_nsec;
}

static uint32_t next_rng(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    *state = x;
    return x;
}

/* Sattolo's algorithm: builds a single cyclic permutation over `count` cache lines */
static void build_single_cycle(cache_line_node_t *arena, uint32_t count)
{
    uint32_t i;
    uint32_t seed = UINT32_C(0xC0FFEE42);

    for (i = 0U; i < count; ++i) {
        arena[i].next_idx = i;
    }
    for (i = count - 1U; i > 0U; --i) {
        uint32_t j = next_rng(&seed) % i; /* Strictly 0 <= j < i -> single cycle! */
        uint32_t tmp = arena[i].next_idx;
        arena[i].next_idx = arena[j].next_idx;
        arena[j].next_idx = tmp;
    }
}

static double measure_working_set(cache_line_node_t *arena, size_t bytes, uint32_t steps)
{
    uint32_t lines = (uint32_t)(bytes / sizeof(cache_line_node_t));
    uint32_t idx = 0U;
    uint32_t k;
    uint64_t t0, t1;

    build_single_cycle(arena, lines);

    /* Warm up active working set */
    for (k = 0U; k < lines * 2U; ++k) {
        idx = arena[idx].next_idx;
    }

    t0 = mono_ns();
    for (k = 0U; k < steps; ++k) {
        idx = arena[idx].next_idx;
    }
    t1 = mono_ns();

    /* Prevent dead-code elimination of `idx` */
    if (idx == UINT32_MAX) {
        putchar('!');
    }
    return (double)(t1 - t0) / (double)steps;
}

int main(int argc, char *argv[])
{
    static const size_t sizes_kib[] = {16U, 40U, 256U, 1024U, 4096U, 24576U};
    static const char *labels[] = {
        "16 KiB  (Fits P & E L1d)",
        "40 KiB  (Fits P 48K L1d; Spills E 32K!)",
        "256 KiB (L2 Hit)",
        "1 MiB   (Fits P 1.25M / E 2M L2)",
        "4 MiB   (Shared 12M L3 Hit)",
        "24 MiB  (Spills 12M L3 -> DRAM!)"
    };
    size_t max_bytes = 24576U * 1024U;
    uint32_t steps = (argc > 1 && argv[1][0] == 'q') ? 200000U : 2000000U;
    cache_line_node_t *arena;
    size_t i;

    arena = (cache_line_node_t *)mmap(NULL, max_bytes,
                                      PROT_READ | PROT_WRITE,
                                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (arena == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    printf("[CACHE LADDER] 64B Cache-Line Pointer Chase (%u dependent loads/tier)\n", steps);
    for (i = 0U; i < C99_ARRAY_LEN(sizes_kib); ++i) {
        size_t sz = (argc > 1 && argv[1][0] == 'q' && i >= 3U)
                        ? (sizes_kib[2] * 1024U)
                        : (sizes_kib[i] * 1024U);
        double ns = measure_working_set(arena, sz, steps);
        printf("  %-40s : %6.2f ns / dependent load\n", labels[i], ns);
    }

    (void)munmap(arena, max_bytes);
    return 0;
}
