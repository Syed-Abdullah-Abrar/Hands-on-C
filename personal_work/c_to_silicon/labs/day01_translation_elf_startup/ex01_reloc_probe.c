/*
 * ex01_reloc_probe.c — Day 01 Hands-On Drills (ELF Relocations & Auxv Scanning)
 *
 * Pure kernel functions at top compile cleanly in BOTH hosted mode and
 * 4-ISA freestanding mode (`clang --target={x86_64,aarch64,riscv64} -ffreestanding`).
 */

#include "c99_flightcheck.h"
#include <limits.h>

typedef struct {
    uint64_t a_type;
    uint64_t a_val;
} mini_auxv_t;

/* Function prototypes */
int ex01_eval_reloc_pc32(uint64_t sym_s, int64_t addend_a, uint64_t place_p, int32_t *out_disp);
int ex01_clamp_u32(uint32_t val, uint32_t lo, uint32_t hi, uint32_t *out_clamped);
int ex01_find_auxv_val(const mini_auxv_t *vec, uint64_t key, uint64_t *out_val);

/*
 * TODO(Day 01, Drill 1.1): Implement x86-64 R_X86_64_PC32 / R_X86_64_PLT32 math.
 *
 * Formula (System V AMD64 psABI §4.4):
 *   result = S + A - P
 *
 * Contract:
 *   1. If `out_disp == NULL`, return -1.
 *   2. Compute the exact signed displacement without signed integer overflow
 *      (Hint: compute in unsigned 64-bit modular arithmetic and reinterpret, OR
 *      check bounds carefully, then verify the signed 64-bit displacement fits
 *      within `[INT32_MIN, INT32_MAX]`).
 *   3. If out of 32-bit signed range (relocation truncated to fit!), return -1.
 *   4. Store `(int32_t)disp` in `*out_disp` and return 0.
 */
int ex01_eval_reloc_pc32(uint64_t sym_s, int64_t addend_a, uint64_t place_p, int32_t *out_disp)
{
    C99_UNUSED(sym_s);
    C99_UNUSED(addend_a);
    C99_UNUSED(place_p);
    C99_UNUSED(out_disp);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 01, Drill 1.2): Implement single-evaluation bounds-checked u32 clamp.
 *
 * Contract:
 *   1. If `out_clamped == NULL` or `lo > hi`, return -1.
 *   2. Clamp `val` into `[lo, hi]`, write to `*out_clamped`, and return 0.
 *   Inspect with `./scripts/isa_compare.sh` after implementing to see `cmov` / `csel`!
 */
int ex01_clamp_u32(uint32_t val, uint32_t lo, uint32_t hi, uint32_t *out_clamped)
{
    C99_UNUSED(val);
    C99_UNUSED(lo);
    C99_UNUSED(hi);
    C99_UNUSED(out_clamped);
    return C99_DRILL_UNIMPLEMENTED;
}

/*
 * TODO(Day 01, Drill 1.3): Scan an ELF Auxiliary Vector (`AT_NULL == 0` terminated).
 *
 * Contract:
 *   1. If `vec == NULL` or `out_val == NULL` or `key == 0U`, return -1.
 *   2. Walk `vec[0], vec[1], ...` until `vec[i].a_type == 0U` (`AT_NULL`).
 *   3. If `vec[i].a_type == key`, store `vec[i].a_val` in `*out_val` and return 0.
 *   4. If `AT_NULL` is reached without finding `key`, return -1.
 */
int ex01_find_auxv_val(const mini_auxv_t *vec, uint64_t key, uint64_t *out_val)
{
    C99_UNUSED(vec);
    C99_UNUSED(key);
    C99_UNUSED(out_val);
    return C99_DRILL_UNIMPLEMENTED;
}

#if defined(__STDC_HOSTED__) && (__STDC_HOSTED__ == 1)
#include <stdlib.h>

int main(int argc, char *argv[])
{
    int strict = (argc > 1 && argv[1][0] == '1');
    c99_drill_suite_t suite;
    int32_t disp = 0;
    uint32_t clamped = 0U;
    uint64_t aux_out = 0U;
    const mini_auxv_t sample_auxv[] = {
        {3U, 0x400040ULL}, /* AT_PHDR */
        {6U, 4096ULL},     /* AT_PAGESZ */
        {9U, 0x401000ULL}, /* AT_ENTRY */
        {0U, 0ULL}         /* AT_NULL */
    };

    c99_suite_init(&suite, strict);

    /* Test Drill 1.1 */
    {
        int rc = ex01_eval_reloc_pc32(0x401185ULL, -4, 0x401121ULL, &disp);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int ok = (rc == 0 && disp == 0x60) &&
                 (ex01_eval_reloc_pc32(0x500000000ULL, -4, 0x401000ULL, &disp) == -1) &&
                 (ex01_eval_reloc_pc32(0x401000ULL, 0, 0x401000ULL, NULL) == -1);
        c99_drill_record(&suite, "Day01.1_reloc_pc32", impl, ok,
                         "Implement S + A - P with INT32 bounds check");
    }

    /* Test Drill 1.2 */
    {
        int rc = ex01_clamp_u32(250U, 10U, 100U, &clamped);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        uint32_t c2 = 0U;
        int ok = (rc == 0 && clamped == 100U) &&
                 (ex01_clamp_u32(5U, 10U, 100U, &c2) == 0 && c2 == 10U) &&
                 (ex01_clamp_u32(50U, 100U, 10U, &c2) == -1) &&
                 (ex01_clamp_u32(50U, 10U, 100U, NULL) == -1);
        c99_drill_record(&suite, "Day01.2_clamp_u32", impl, ok,
                         "Implement single-eval clamp + invalid range check");
    }

    /* Test Drill 1.3 */
    {
        int rc = ex01_find_auxv_val(sample_auxv, 6U, &aux_out);
        int impl = (rc != C99_DRILL_UNIMPLEMENTED);
        int ok = (rc == 0 && aux_out == 4096ULL) &&
                 (ex01_find_auxv_val(sample_auxv, 99U, &aux_out) == -1) &&
                 (ex01_find_auxv_val(sample_auxv, 0U, &aux_out) == -1) &&
                 (ex01_find_auxv_val(NULL, 6U, &aux_out) == -1);
        c99_drill_record(&suite, "Day01.3_find_auxv_val", impl, ok,
                         "Scan Elf64_auxv_t array until AT_NULL");
    }

    return c99_suite_finish(&suite, "Day 01 (Pipeline, ELF & Startup)");
}
#endif /* __STDC_HOSTED__ */
