# 02 — Universal Assembly & ABI Manual (Expandable to Any Machine)

To understand assembly **in general**—so you can move effortlessly from your Intel x86-64 laptop to an ARM64 server/SoC, a RISC-V core, or a bare-metal microcontroller—never memorize instructions in isolation. Every Instruction Set Architecture (ISA) and Platform ABI (psABI) answers **the exact same five mechanical questions**.

---

## Axis 1: Data Model, Register Width & Sub-Word Semantics

### 1.1 C Data Models Across Platforms
| Data Model | `char` | `short` | `int` | `long` | `long long` | `void *` / `size_t` | Where Used |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **ILP32** | `8` | `16` | `32` | `32` | `64` | `32` | 32-bit x86, ARMv7-M Cortex-M, RV32 |
| **LP64** | `8` | `16` | `32` | `64` | `64` | `64` | **Linux x86-64, AArch64, RISC-V 64**, macOS |
| **LLP64** | `8` | `16` | `32` | `32` | `64` | `64` | 64-bit Windows (Win64) |

### 1.2 Two Subtle Cross-ISA Traps Verified on Your Host
1. **Plain `char` Signedness**:
   - **x86-64 System V ABI**: plain `char` is **signed** (`-128..127`).
   - **AArch64 AAPCS64 & RISC-V psABI**: plain `char` is **unsigned** (`0..255`, `__CHAR_UNSIGNED__ == 1`)! Why? Because RISC load-byte (`ldrb` on ARM, `lbu` on early RISC designs) naturally zero-extends into registers without needing an extra sign-extension op!
2. **32-Bit Operations Inside 64-Bit Registers**:
   - **x86-64 (`%eax` inside `%rax`) & AArch64 (`w0` inside `x0`)**: Writing to the 32-bit register name **automatically zeroes bits `[63:32]`** of the 64-bit register! (Notice in x86-64: writing 16-bit `%ax` or 8-bit `%al` does **not** zero upper bits—it merges into `%rax`, risking partial-register stalls!).
   - **RISC-V RV64G (`a0` has no separate 32-bit view)**: RV64 has only 64-bit register names (`x0..x31`). Instructions ending in **`w`** (`addw`, `subw`, `slliw`, `mulw`) operate on the low 32 bits and **sign-extend bit 31 into bits `[63:32]`**! The RV64 LP64 ABI requires 32-bit `int` and `uint32_t` arguments/returns to be sign-extended to 64 bits.

---

## Axis 2: Register File & Computational Organization

| Feature | x86-64 (CISC Reg-Mem) | AArch64 (Load/Store RISC) | RISC-V RV64G (Orthogonal RISC) |
| :--- | :--- | :--- | :--- |
| **GPR Count** | `16` (`%rax..%r15`) | `31` (`x0..x30`) + zero reg `xzr`/`wzr` + `sp` | `32` (`x0=zero`, `x1..x31`) |
| **Instruction Length** | Variable `1..15` bytes | Fixed `4` bytes (`32-bit`) | Fixed `4` bytes (`2` bytes with `RVC` compressed) |
| **Memory Access** | ALU ops can read/write memory directly (`addl %eax, -4(%rbp)`) | **Strict Load/Store**: only `ldr`/`str`/`ldp`/`stp` touch memory | **Strict Load/Store**: only `lb/lh/lw/ld` & `sb/sh/sw/sd` touch memory |
| **Operand Arity** | Mostly **2-operand destructive** (`dst = dst OP src`); `lea` abused for 3-operand `dst = base + idx*scale + disp` | **3-operand non-destructive** (`add w0, w1, w2`) + inline barrel-shifted 2nd source (`add w0, w1, w2, lsl #3`) | **3-operand non-destructive** (`add a0, a1, a2`); no inline barrel shifter in base `RV64I` (`Zba` adds `sh1add`/`sh2add`/`sh3add`) |
| **Bitfield Hardware** | Base x86 shifts/masks; `BMI1`/`BMI2` adds `bextr`, `bzhi`, `blsr`, `pext`, `pdep` | Built into base ISA: `bfi` (insert), `ubfx` (unsigned extract), `sbfx` (signed extract), `rbit`, `rev` | Base `RV64I` uses shift pairs (`slli`+`srli`); `Zbb`/`Zbs` extensions add `bset`, `bclr`, `bext`, `rev8`, `cpop` |

### Reading Syntax Without Confusion (AT&T vs. Intel vs. ARM/RISC-V)
- **AT&T (GCC default `.s`)**: `op src, dst` $\rightarrow$ `movl $42, -4(%rbp)` puts `42` into `[rbp - 4]`; `subq $16, %rsp` computes `rsp = rsp - 16`. Suffixes: `b` (`8b`), `w` (`16b`), `l` (`32b`), `q` (`64b`).
- **Intel (`objdump -M intel`)**: `op dst, src` $\rightarrow$ `mov DWORD PTR [rbp - 4], 42`; `sub rsp, 16`.
- **AArch64 & RISC-V**: `op dst, src1, src2` $\rightarrow$ destination is **first** (`add w0, w1, #5` means `w0 = w1 + 5`), except stores where the register being stored comes first:
  - AArch64: `str w0, [sp, #12]` (`MEM[sp + 12] = w0`)
  - RISC-V:  `sw  a0, 12(sp)`     (`MEM[sp + 12] = a0`)

---

## Axis 3: Condition Flags vs. Flagless Branching

How does a CPU execute `if (a < b)`?

### 3.1 x86-64: Implicit `RFLAGS` (`ZF`, `SF`, `CF`, `OF`, `PF`)
`cmpl %esi, %edi` (AT&T: computes `edi - esi`, **second minus first**, discarding result and setting flags!):
- **`ZF` (Zero Flag)**: `1` iff result `== 0`.
- **`SF` (Sign Flag)**: MSB of result (`1` iff negative).
- **`CF` (Carry/Borrow Flag)**: `1` iff **unsigned** addition carried out or **unsigned** subtraction borrowed (`edi <u esi`).
- **`OF` (Overflow Flag)**: `1` iff **signed** two's-complement overflow occurred ($C_{w-1} \oplus C_w$).
- **Crucial Branch Dichotomy**:
  - **Unsigned**: `jb` / `jc` (*below*: `CF=1`), `jae` (*above/equal*: `CF=0`), `ja` (*above*: `CF=0 & ZF=0`), `jbe` (`CF=1 | ZF=1`).
  - **Signed**: `jl` (*less*: `SF != OF`!), `jge` (*greater/equal*: `SF == OF`), `jg` (`ZF=0 & SF==OF`), `jle` (`ZF=1 | SF!=OF`).
  - *Why `SF != OF` for signed `<`?* Suppose `edi = INT_MIN (-2^31)` and `esi = 1`. Hardware `edi - esi` wraps to `+2^31 - 1` (`SF = 0`, positive!), **and** sets `OF = 1`. Because `0 != 1` (`SF != OF`), `jl` branches **correctly** even when subtraction overflows!
  - **IEEE 754 `ucomiss`/`ucomisd`**: On `NaN`, sets `ZF=1, PF=1, CF=1` (**Parity Flag `PF=1` signals Unordered!**).

### 3.2 AArch64: Explicit `NZCV` Flags (`adds`/`subs`/`cmp`)
Ordinary `add`/`sub` do **not** touch flags (reducing pipeline flag dependencies!). Only `adds`, `subs`, `ands`, `cmp`, `tst` update `NZCV`.
- **Hardware Carry Inversion Subtlety**: On ARM subtraction (`cmp w0, w1` = `w0 - w1`), **`C = 1` means NO borrow (`w0 >=u w1`), and `C = 0` means borrow (`w0 <u w1`)**—the exact logical inverse of x86 `CF` on `sub`/`cmp`! (`b.lo` branches on `C=0`; `b.lt` branches on `N != V`).

### 3.3 RISC-V: Zero Status Flags!
RISC-V eliminates the condition-code register completely so out-of-order pipelines never serialize on a single shared flags register:
- Direct compare-and-branch: `beq a0, a1, .L1`, `blt a0, a1, .L1` (signed), `bltu a0, a1, .L1` (unsigned).
- Boolean `0/1` materialization: `slt a0, a1, a2` (`a0 = (a1 <s a2) ? 1 : 0`), `sltu a0, a1, a2` (unsigned), `seqz a0, a1` (`a0 = (a1 == 0)`).

---

## Axis 4: Procedure Call ABI, Stack Frames & Leaf Red Zone

| Convention Element | x86-64 (System V AMD64) | AArch64 (AAPCS64) | RISC-V 64 (LP64D) |
| :--- | :--- | :--- | :--- |
| **Integer/Ptr Args** | `rdi, rsi, rdx, rcx, r8, r9` (6 regs) | `x0 .. x7` (8 regs) | `a0 .. a7` (`x10..x17`, 8 regs) |
| **Floating-Point Args** | `xmm0 .. xmm7` (8 regs) | `v0 .. v7` (`s0..s7` / `d0..d7`, 8 regs) | `fa0 .. fa7` (8 regs) |
| **Return Registers** | `rax` (+ `rdx` for 128b); FP: `xmm0` | `x0` (+ `x1`); FP: `v0` | `a0` (+ `a1`); FP: `fa0` |
| **Return Address** | Pushed onto stack `(%rsp)` by `call`! | Placed in Link Register **`x30` (`lr`)** by `bl` | Placed in Link Register **`ra` (`x1`)** by `jal` |
| **Callee-Saved (Preserved)** | `rbx, rbp, r12, r13, r14, r15` | `x19 .. x28`, `x29 (fp)`, `d8 .. d15` | `s0/fp (x8)`, `s1 (x9)`, `s2..s11`, `fs0..fs11` |
| **Caller-Saved (Scratch)** | `rax, rdi, rsi, rdx, rcx, r8..r11`, `xmm*` | `x0 .. x18` (`x16/x17` IP0/1, `x8` indirect ret) | `t0..t6`, `a0..a7`, `ra` |
| **Stack Alignment** | `16 B` **immediately before `call`** (so inside callee entry `%rsp % 16 == 8`!) | `16 B` **at all times** whenever `sp` is used to access memory | `16 B` at call boundaries |
| **Leaf Red Zone** | **`128` bytes below `%rsp`** safe from signals in userspace (forbidden in kernel `-mno-red-zone`!) | **`0` bytes** on Linux | **`0` bytes** |

> **Why `subq $8, %rsp` appears in `main` at `-O2` on x86-64:** When `_start` / `__libc_start_main` executes `call main`, `call` pushes an `8-byte` return address onto the `16-byte`-aligned stack, leaving `%rsp % 16 == 8`. Before `main` can `call printf` (which may use aligned `16-byte` SSE `movaps` spills!), `main` **must** subtract `8` (or push an `8-byte` register like `%rbp`) to restore `16-byte` alignment! On AArch64 and RISC-V, `bl` / `jal` writes to a register (`x30` / `ra`) instead of pushing to `sp`, so leaf functions never adjust `sp` at all, and non-leaf functions allocate in multiples of `16` (`stp x29, x30, [sp, #-16]!`).

---

## Axis 5: PC-Relative Addressing, ELF Relocations & Kernel Syscall Boundary

### 5.1 Position-Independent Addressing & Relocations
- **x86-64**: Variable-length instructions allow a full 32-bit signed displacement right inside one instruction: `leaq msg(%rip), %rdi` ($\pm 2\text{ GiB}$ range from next instruction `$rip`). Emits `R_X86_64_PC32` or `R_X86_64_PLT32` with formula **`S + A - P`** (`S` = target symbol addr, `A` = addend, `P` = patch site addr; typically `A = -4` because `$rip` points `4` bytes *past* the 32-bit displacement field!).
- **AArch64**: Cannot fit a 32-bit offset + opcode inside a 32-bit instruction! Uses a 2-instruction `4 KiB`-page split ($\pm 4\text{ GiB}$):
  1. `adrp x0, sym` (`R_AARCH64_ADR_PREL_PG_HI21`: loads upper 21-bit `4 KiB` page base)
  2. `add x0, x0, :lo12:sym` (`R_AARCH64_ADD_ABS_LO12_NC`: adds low 12-bit offset `[11:0]`).
- **RISC-V 64**: Uses a 2-instruction `20 + 12` bit PC-relative split ($\pm 2\text{ GiB}$):
  1. `auipc a0, %pcrel_hi(sym)` (`R_RISCV_PCREL_HI20`)
  2. `addi a0, a0, %pcrel_lo(label)` (`R_RISCV_PCREL_LO12_I`).

### 5.2 Raw Linux Kernel Syscall ABI (`man 2 syscall`)
| Role | x86-64 | AArch64 | RISC-V 64 |
| :--- | :--- | :--- | :--- |
| **Trap Instruction** | `syscall` | `svc #0` | `ecall` |
| **Syscall Number** | `rax` (`write=1`, `exit=60`) | `x8` (`write=64`, `exit=93`) | `a7` (`write=64`, `exit=93`) |
| **Args `1 .. 6`** | `rdi, rsi, rdx, r10, r8, r9` *(Note `r10`, NOT `rcx`!)* | `x0, x1, x2, x3, x4, x5` | `a0, a1, a2, a3, a4, a5` |
| **Return / Error** | `rax` (`[-4095, -1]` = `-errno`) | `x0` (`[-4095, -1]` = `-errno`) | `a0` (`[-4095, -1]` = `-errno`) |
| **Hardware Clobbers** | `rcx` (saved `rip`), `r11` (saved `rflags`) | Kernel preserves `x1..x7` | Kernel preserves `a1..a7` |
