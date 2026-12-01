/*
 * c99_flightcheck.h — Strict ISO C99 Systems Assertions & Drill Harness
 *
 * Standard: ISO/IEC 9899:1999 (-std=c99 -Wall -Wextra -Werror -pedantic)
 * Zero GNU extensions required; safe across GCC, Clang, and freestanding builds.
 */

#ifndef C_TO_SILICON_C99_FLIGHTCHECK_H
#define C_TO_SILICON_C99_FLIGHTCHECK_H

#include <stddef.h>
#include <stdint.h>

/* ==========================================================================
 * 1. Architectural & Compile-Time Invariants (Strict ISO C99)
 * ========================================================================== */

/* Verified L1d/L1i/L2/L3 cache line size on Intel Core i5-12450H (Alder Lake) */
#define HOST_CACHE_LINE_BYTES 64U

/* Two-level token concatenation (ISO C99 §6.10.3.3 prescan idiom) */
#define C99_CAT_RAW(a, b) a##b
#define C99_CAT(a, b)     C99_CAT_RAW(a, b)

/* Two-level stringification (ISO C99 §6.10.3.2 prescan idiom) */
#define C99_STR_RAW(x) #x
#define C99_STR(x)     C99_STR_RAW(x)

/*
 * Portable ISO C99 compile-time assertion.
 * ISO C11 introduced _Static_assert; in strict C99, a negative array bound
 * is a constraint violation (§6.7.5.2p1) requiring a compiler diagnostic.
 */
#define C99_STATIC_ASSERT(cond, name) \
    typedef char C99_CAT(c99_static_assert_, name)[(cond) ? 1 : -1]

/* Array element count (only pass true arrays, never decayed pointers!) */
#define C99_ARRAY_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

/* Explicit unused-parameter marker for stub drills under -Wextra -Werror */
#define C99_UNUSED(x) ((void)(x))

/* Sentinel returned by unimplemented student drill stubs */
#define C99_DRILL_UNIMPLEMENTED (-999999)

/* ==========================================================================
 * 2. Hosted Test & Drill Reporting Helpers (Excluded in Freestanding Mode)
 * ========================================================================== */
#if defined(__STDC_HOSTED__) && (__STDC_HOSTED__ == 1)
#include <stdio.h>

typedef struct {
    unsigned passed;
    unsigned failed;
    unsigned pending;
    int strict_mode; /* Non-zero when STRICT_DRILLS=1 */
} c99_drill_suite_t;

static inline void c99_suite_init(c99_drill_suite_t *s, int strict_mode)
{
    if (s == NULL) {
        return;
    }
    s->passed = 0U;
    s->failed = 0U;
    s->pending = 0U;
    s->strict_mode = strict_mode;
}

static inline void c99_drill_record(c99_drill_suite_t *s,
                                    const char *drill_id,
                                    int is_implemented,
                                    int condition_ok,
                                    const char *detail)
{
    if (s == NULL) {
        return;
    }
    if (!is_implemented) {
        s->pending++;
        printf("  [PENDING] %-28s (%s)\n", drill_id, detail);
        return;
    }
    if (condition_ok) {
        s->passed++;
        printf("  [PASS]    %-28s\n", drill_id);
    } else {
        s->failed++;
        fprintf(stderr, "  [FAIL]    %-28s -> %s\n", drill_id, detail);
    }
}

static inline int c99_suite_finish(const c99_drill_suite_t *s, const char *day_label)
{
    if (s == NULL) {
        return 1;
    }
    printf("------------------------------------------------------------\n");
    printf("%s Summary: %u passed | %u failed | %u pending\n",
           day_label, s->passed, s->failed, s->pending);
    if (s->failed > 0U) {
        return 1;
    }
    if (s->strict_mode && s->pending > 0U) {
        fprintf(stderr,
                "[STRICT MODE] %u drill(s) still PENDING in %s.\n",
                s->pending, day_label);
        return 2;
    }
    return 0;
}
#endif /* __STDC_HOSTED__ */

#endif /* C_TO_SILICON_C99_FLIGHTCHECK_H */
