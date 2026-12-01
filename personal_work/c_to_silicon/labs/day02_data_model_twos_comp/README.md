# Day 02 Lab: Data Models, Object Bytes, Endianness & $\mathbb{Z}/2^w\mathbb{Z}$ vs. Signed Overflow

## 1. Mandatory Offline Readings Before Coding
1. **Starter-Pack Manuals**: [02_UNIVERSAL_ISA_ABI_MANUAL.md](../../docs/02_UNIVERSAL_ISA_ABI_MANUAL.md) (§1–§2) & [05_C99_STANDARD_TRAPS_GATE.md](../../docs/05_C99_STANDARD_TRAPS_GATE.md) (§1–§2).
2. **Textbooks & C-Lab References**: K&R2 §1.1–§1.4 & §2.1–§2.2; CS:APP3e §2.1–§2.3; `../../../../modules/module_01.md` (§1.1–§1.2, Ex 1.2 & Ex 1.3).
3. **Manpages & System Headers**:
   ```bash
   man 7 ascii
   nvim -R /usr/include/stdint.h
   nvim -R /usr/lib/gcc/x86_64-linux-gnu/15/include/limits.h
   ```
4. **Paper Gauntlet**: Complete [day02_types_twos_comp_paper.md](../../worksheets/day02_types_twos_comp_paper.md) before compiling.

---

## 2. Reference Dissection Experiments

```bash
make all && make test
```

### Experiment 2A: Object Representation, Alignment & Endianness (`ref_object_bytes`)
```bash
./build/ref_object_bytes
```
Observe the raw little-endian byte layout (`78 56 34 12` for `0x12345678`) inspected legally via `const unsigned char *` (ISO C99 §6.5p7).

### Experiment 2B: Watching `-O2` Delete a Signed-Overflow Check (`ref_ub_vrp_trap`)
`ref_ub_vrp_trap.c` compiles **twice**: once at `-O0` (`ref_ub_vrp_O0`) and once at `-O2` (`ref_ub_vrp_O2`):
```bash
./build/ref_ub_vrp_O0
./build/ref_ub_vrp_O2
objdump -d -M intel --disassemble=overflow_check_bad_ub ./build/ref_ub_vrp_O0
objdump -d -M intel --disassemble=overflow_check_bad_ub ./build/ref_ub_vrp_O2
```
At `-O0`, hardware `add eax, 1` wraps `INT_MAX` (`0x7fffffff`) to `INT_MIN` (`0x80000000`), returning `1`. At `-O2`, GCC's Value-Range Propagation proves `(x + 1) < x` is unreachable in valid C99 and compiles the entire function to `xor eax, eax; ret` (`0`)!

---

## 3. Hands-On Student Coding Drills (`ex02_twos_comp_codec.c`)

Implement all four `TODO` drills in `ex02_twos_comp_codec.c`:
1. **`ex02_bswap32`**: Reverse 4 bytes using shifts and masks—then run `../../scripts/isa_compare.sh ex02_twos_comp_codec.c ex02_bswap32` and verify Clang emits a **single `bswapl %eax` on x86-64 and `rev w0, w0` on AArch64**!
2. **`ex02_safe_abs_i32`**: Return the exact `uint32_t` magnitude $|x|$ for **every** `int32_t` including `INT32_MIN` (`-2147483648` $\rightarrow$ `2147483648U`) with zero UB!
3. **`ex02_add_i32_checked`**: Check mathematical preconditions **before** adding `a + b` so UBSan never traps.
4. **`ex02_itob`**: Bounds-checked K&R Ex 3-5 integer-to-base-`[2..36]` string converter handling `INT_MIN` safely.

Verify with:
```bash
make check-drills && make sanitize && make valgrind && make isa
```
