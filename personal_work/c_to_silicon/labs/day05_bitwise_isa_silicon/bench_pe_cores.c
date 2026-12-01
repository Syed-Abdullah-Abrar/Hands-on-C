/*
 * bench_pe_cores.c — Hybrid Alder Lake P-Core vs E-Core Bitwise Microbenchmark
 *
 * Pin to Golden Cove P-core (CPU 0) vs Gracemont E-core (CPU 8):
 *   taskset -c 0 ./build/bench_pe_generic
 *   taskset -c 8 ./build/bench_pe_generic
 *   taskset -c 0 ./build/bench_pe_alderlake
 *   taskset -c 8 ./build/bench_pe_alderlake
 */

#include "c99_flightcheck.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static uint64_t now_ns(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0U;
    }
    return ((uint64_t)ts.tv_sec * UINT64_C(1000000000)) + (uint64_t)ts.tv_nsec;
}

static uint32_t popcount_kernighan(uint32_t x)
{
    uint32_t c = 0U;
    while (x != 0U) {
        x &= (x - 1U);
        c++;
    }
    return c;
}

int main(int argc, char *argv[])
{
    uint64_t iters = UINT64_C(10000000);
    uint32_t state = UINT32_C(0x9E3779B9);
    uint64_t sink = 0U;
    uint64_t t0, t1, i;
    double elapsed_ms, ns_per_op;

    if (argc > 1) {
        unsigned long parsed = strtoul(argv[1], NULL, 10);
        if (parsed > 0UL) {
            iters = (uint64_t)parsed;
        }
    }

    /* Warm-up pass to stabilize CPU frequency & L1i cache */
    for (i = 0U; i < 250000U; ++i) {
        state ^= state << 13U;
        state ^= state >> 17U;
        state ^= state << 5U;
        sink += popcount_kernighan(state);
    }

    t0 = now_ns();
    for (i = 0U; i < iters; ++i) {
        state ^= state << 13U;
        state ^= state >> 17U;
        state ^= state << 5U;
        sink += popcount_kernighan(state);
    }
    t1 = now_ns();

    elapsed_ms = (double)(t1 - t0) / 1e6;
    ns_per_op = (double)(t1 - t0) / (double)iters;

    printf("[BENCH] iters=%" PRIu64 " | time=%.2f ms | %.3f ns/iter | checksum=%" PRIu64 "\n",
           iters, elapsed_ms, ns_per_op, sink);

    return (sink > 0U) ? 0 : 1;
}
