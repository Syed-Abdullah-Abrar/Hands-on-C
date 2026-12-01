# Day 03 Lab: IEEE 754 Binary32/Binary64 Lattice, Expression AST & Sequence Points

## 1. Mandatory Offline Readings Before Coding
1. **Starter-Pack Manual**: [05_C99_STANDARD_TRAPS_GATE.md](../../docs/05_C99_STANDARD_TRAPS_GATE.md) (§3–§5).
2. **Textbooks & C-Lab References**: K&R2 §2.3, §2.6, §2.8, §2.10–§2.12; CS:APP3e §2.4; `../../../../modules/module_01.md` (§1.3, §2 Snippet 1, §4 Traps 1.1, 1.3, 1.4, 1.7).
3. **Manpages & Compiler Headers**:
   ```bash
   man 7 operator
   man 3 isnan
   nvim -R /usr/lib/gcc/x86_64-linux-gnu/15/include/float.h
   ```
4. **Paper Gauntlet**: Complete [day03_ieee754_ast_paper.md](../../worksheets/day03_ieee754_ast_paper.md) before compiling.

---

## 2. Reference Dissection Experiments

```bash
make all && make test
./build/ref_ieee754_probe
```

### Dissecting Hardware `NaN` Detection Across 3 ISAs
Inspect how x86-64 SSE2 handles unordered `NaN` in `fp32_is_ordered_self`:
```bash
objdump -d -M intel --disassemble=fp32_is_ordered_self ./build/ref_ieee754_probe
../../scripts/isa_compare.sh ex03_fp_and_ast.c
```
On x86-64, `ucomiss xmm0, xmm0` sets **`ZF=1, PF=1, CF=1`** when `xmm0` is `NaN`! Therefore a simple `sete` (`ZF == 1`) would wrongly say `NaN == NaN` is true—the compiler must emit **`setnp al`** (*Set if Not Parity*, `PF == 0`)! Contrast this with RISC-V's single-instruction `feq.s a0, fa0, fa0`.

---

## 3. Hands-On Student Coding Drills (`ex03_fp_and_ast.c`)

Implement all four `TODO` drills in `ex03_fp_and_ast.c`:
1. **`ex03_float_to_bits`**: Strict-aliasing-safe bit extraction (`float` $\rightarrow$ `uint32_t`).
2. **`ex03_fp32_classify_bits`**: Pure bit-level IEEE 754 classifier (`ZERO`, `SUBNORMAL`, `NORMAL`, `INF`, `NAN`) without `<math.h>`.
3. **`ex03_fp32_ulp_distance`**: Exact ULP integer distance between finite floats (handling `-0.0f` and `+0.0f` as `0` ULPs apart, rejecting `NaN`/`Inf`).
4. **`ex03_eval_mask_eq_zero`**: Parenthesized bitwise test `(x & mask) == 0U` fixing the `==` vs `&` precedence trap.

Verify with:
```bash
make check-drills && make sanitize && make valgrind && make isa
```
