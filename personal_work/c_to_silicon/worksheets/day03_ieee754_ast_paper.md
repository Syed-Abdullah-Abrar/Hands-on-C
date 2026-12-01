# Day 03 Paper Gauntlet: IEEE 754 Binary32/Binary64 Lattice, AST & Sequence Points

**Rule:** Solve completely on paper before compiling `day03_ieee754_and_ast`.

---

## Part A: IEEE 754 Bit-Level Decoding & ULP Spacing

1. Decode these 32-bit `binary32` patterns (`s` = 1b, `E` = 8b with bias `127`, `m` = 23b):
   - `0 10000000 00000000000000000000000` (`0x40000000`) $\rightarrow$ $s=$_, $E=$_, $e=$_, $1.m=$____, Decimal = ______
   - `0 10000000 01000000000000000000000` (`0x40200000`) $\rightarrow$ $s=$_, $E=$_, $e=$_, $1.m=$____, Decimal = ______
   - `1 10000001 10000000000000000000000` (`0xC0C00000`) $\rightarrow$ $s=$_, $E=$_, $e=$_, $1.m=$____, Decimal = ______
   - `0 01111111 10000000000000000000000` (`0x3FC00000`) $\rightarrow$ $s=$_, $E=$_, $e=$_, $1.m=$____, Decimal = ______
   - `0 00000000 00000000000000000000001` (`0x00000001`) $\rightarrow$ Subnormal! Power of 2 = ______

2. Decode the 64-bit `binary64` hex value `0x3FF8000000000000` (`s` = 1b, `E` = 11b with bias `1023`, `m` = 52b):
   - Answer:

3. **Repeating Fraction & ULP Proofs**:
   - Multiply $0.1_{10}$ repeatedly by $2$ to derive its infinite periodic base-2 representation:
   - Compute $\text{ULP}(2^{24})$ in `binary32` and explain why `16777216.0f + 1.0f == 16777216.0f` while `16777216.0f + 2.0f == 16777218.0f` and `16777218.0f + 1.0f == 16777220.0f` (ties-to-even!):

---

## Part B: 20 Expression AST Parse Trees & Sequence-Point Proofs

4. Add explicit parentheses showing the exact ISO C99 parse tree (`man 7 operator`) and evaluate:
   1. `2 + 3 * 4` $\rightarrow$
   2. `20 - 5 - 3` $\rightarrow$
   3. `20 / 5 * 2` $\rightarrow$
   4. `2 << 1 + 2` $\rightarrow$
   5. `6 & 1 == 0` $\rightarrow$
   6. `1 || 0 && 0` $\rightarrow$
   7. `3 < 2 < 1` $\rightarrow$
   8. `10 < 20 == 30 > 20` $\rightarrow$
   9. `c = getchar() != EOF` $\rightarrow$
   10. `a ? b : c ? d : e` $\rightarrow$
   11. `a = b += c = 4` (start `a=1, b=2, c=3`) $\rightarrow$
   12. `x = (1, 2, 3)` vs `x = 1, 2, 3` $\rightarrow$
   13. `*p++` vs `(*p)++` $\rightarrow$
   14. `~0U >> 1` vs `~0 >> 1` $\rightarrow$

5. **Sequencing Classification (`Defined`, `Unspecified Order`, or `Undefined Behavior`)**:
   Cite ISO C99 §6.5p2 and Annex C for each:
   15. `int p = 1, q = 0, r = -1; int val = p++ && ++q || r++;` (also compute `val + p + q + r`) $\rightarrow$
   16. `i = i++;` $\rightarrow$
   17. `i++ + i++` $\rightarrow$
   18. `a[i] = i++;` $\rightarrow$
   19. `f(i++, i++)` $\rightarrow$
   20. `f() + g()` (where `f` prints `"A"` and `g` prints `"B"`) $\rightarrow$
