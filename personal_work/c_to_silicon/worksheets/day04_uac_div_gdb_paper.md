# Day 04 Paper Gauntlet: Integer Promotions, Usual Arithmetic Conversions & Division Bias

**Rule:** Apply the deterministic 4-step UAC algorithm from `docs/05_C99_STANDARD_TRAPS_GATE.md` to every row before running `ref_uac_mechanics` or `gdb`.

---

## Part A: 20 Mixed-Type Expression Table (LP64 Host: `int=32b`, `long=64b`, `size_t=64b`)

For each expression, state: (1) Promoted LHS type, (2) Promoted RHS type, (3) Common UAC type, (4) Result value.

| # | Expression | LHS After Promo | RHS After Promo | Common UAC Type | Result Value |
|---:|:---|:---|:---|:---|:---|
| 1 | `-1 < 1U` | | | | |
| 2 | `-1 < 1UL` | | | | |
| 3 | `(long)-1 < (unsigned int)1` *(LP64)* | | | | |
| 4 | `(long)-1 < (unsigned int)1` *(ILP32 / Win64!)* | | | | |
| 5 | `(unsigned char)250 + (unsigned char)10` | | | | |
| 6 | `(uint8_t)0 - (uint8_t)1` | | | | |
| 7 | `~(uint8_t)0xFF == 0` | | | | |
| 8 | `sizeof(int) - 5 > 0` | | | | |
| 9 | `(int)sizeof(int) - 5 > 0` | | | | |
| 10 | `-5 + 2U > 0` | | | | |
| 11 | `5 / 2` | | | | |
| 12 | `(double)(5 / 2)` | | | | |
| 13 | `5.0 / 2` | | | | |
| 14 | `-7 / 3` | | | | |
| 15 | `-7 % 3` | | | | |
| 16 | `7 % -3` | | | | |
| 17 | `(int8_t)-16 >> 2` *(x86-64)* | | | | |
| 18 | `(uint8_t)(int8_t)-16 >> 2` | | | | |
| 19 | `(unsigned int)-1 + 1U` | | | | |
| 20 | `(10U - 20U) / 2U` | | | | |

---

## Part B: Compiler Strength-Reduction Proof for Signed Division by $2^k$

1. Evaluate arithmetic right shift `(-7) >> 2` in 32-bit two's complement (`-7 = 0xFFFFFFF9`):
   - `0xFFFFFFF9 >>a 2` = `0x________` = decimal `____`.
   - Compare with C99 `-7 / 4` = `____`. Why do they disagree?

2. Now add the bias `(2^2 - 1) = 3` whenever `x < 0` *before* shifting:
   - Compute `((-7) + 3) >>a 2` = `(-4) >>a 2` = `____`.
   - Compute `((-8) + 3) >>a 2` = `(-5) >>a 2` = `____`.
   - Write the branchless x86-64 instruction sequence that computes `bias = (x < 0) ? 3 : 0` using `movl`, `sarl $31`, and `shrl $30` (or `leal 3(%rdi)` + `cmovns`):
