# Day 05 Paper Gauntlet: Bitwise Ring Identities, Shift UB & Multi-ISA Mapping

**Rule:** Derive on paper before running `./scripts/isa_compare.sh`.

---

## Part A: Bitwise Ring Identities over $\mathbb{Z}/2^w\mathbb{Z}$

Let `x` be a non-zero $w$-bit unsigned integer whose binary representation ends with a `1` at bit $k$ followed by $k$ trailing zeros:
$$x = \underbrace{A}_{w-1-k\text{ bits}} \, 1 \, \underbrace{00\dots0}_{k\text{ bits}}$$

1. Write the exact binary structure of `x - 1` and deduce:
   - `x & (x - 1)` = ______________________ *(x86 BMI1 instruction: `________`)*
   - `x ^ (x - 1)` = ______________________ *(x86 BMI1 instruction: `________`)*
   - `x | (x - 1)` = ______________________

2. Write the exact binary structure of `~x + 1U` (`-x` in unsigned $\bmod\, 2^w$) and deduce:
   - `x & (~x + 1U)` = ____________________ *(x86 BMI1 instruction: `________`)*

3. Why does `(x & (x - 1)) == 0` return `true` for `x == 0`, and what exact boolean expression tests **$x$ is a power of two** across all `uint32_t` values?
   - Formula:

---

## Part B: ISO C99 Shift Undefined Behavior Audit (`§6.5.7`)

Classify each expression on a 32-bit-`int`, 64-bit-`long` LP64 C99 platform as **Defined**, **Implementation-Defined**, or **Undefined Behavior (UB)**:

1. `1 << 31`         $\rightarrow$
2. `1U << 31`        $\rightarrow$
3. `1U << 32`        $\rightarrow$
4. `1 << 40ULL`      $\rightarrow$
5. `UINT64_C(1) << 40` $\rightarrow$
6. `(-1) << 1`       $\rightarrow$
7. `(-8) >> 1`       $\rightarrow$
8. Naive rotation `(x >> r) | (x << (32U - r))` when `r == 0` $\rightarrow$
9. Masked rotation `(x >> (r & 31U)) | (x << ((-r) & 31U))` when `r == 0` $\rightarrow$

---

## Part C: Cross-ISA Register & Instruction Prediction

Consider:
```c
uint32_t select_or_pack(uint32_t a, uint32_t b) {
    return (a > b) ? (a & (a - 1U)) : (b >> 3U);
}
```
Predict for each target:
1. **x86-64 (`-march=alderlake`)**: Which registers hold `a`, `b`, and return value? Which comparison flag (`CF` vs `OF`) tests unsigned `a > b`? Which BMI1 instruction computes `a & (a - 1U)`?
2. **AArch64**: Which 32-bit registers hold `a`, `b`, and return value? Which conditional-select instruction avoids branching?
3. **RISC-V 64**: Which registers hold `a`, `b`, and return value? Does RISC-V have a `cmov`/`csel` in base `RV64I`, or does it emit a branch (`bleu` / `bgeu`)?
