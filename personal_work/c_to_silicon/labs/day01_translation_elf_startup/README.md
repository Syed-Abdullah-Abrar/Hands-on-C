# Day 01 Lab: Translation Phases (1–8), ELF64 Relocations & No-Libc Linux Startup

## 1. Mandatory Offline Readings Before Coding
1. **Starter-Pack Manuals**: [01_MANPAGES_HEADERS_BIBLE.md](../../docs/01_MANPAGES_HEADERS_BIBLE.md) & [04_TOOLCHAIN_FORENSICS.md](../../docs/04_TOOLCHAIN_FORENSICS.md) (§1–§2).
2. **Existing C-Lab Notes**: `../../../module_01_week/phase_i_deep_dive_notes_toolchain_translation_and_the_c_abstract_machine.md` (Modules 1 & 2) and `../../../../01_compilation_pipeline/README.md`.
3. **Manpages & System Headers (Run in Terminal)**:
   ```bash
   man 5 elf
   man 2 syscall
   man 2 write
   man 2 _exit
   nvim -R +81 /usr/include/elf.h          # Inspect Elf64_Ehdr, Elf64_Shdr (+397), Elf64_Rela (+661), Elf64_auxv_t (+1185)
   nvim -R /usr/include/x86_64-linux-gnu/asm/unistd_64.h
   ```
4. **Paper Gauntlet**: Complete [day01_pipeline_elf_paper.md](../../worksheets/day01_pipeline_elf_paper.md) before running `make`.

---

## 2. Reference Dissection Experiments

Build and run all Day 01 targets:
```bash
make all && make test
```

### Experiment 1A: Token-Stream Rewriting & GIMPLE SSA Inspection (`ref_pp_phases.c`)
```bash
# 1. Inspect expanded preprocessing tokens without linemarkers (-E -P)
gcc -std=c99 -E -P -I../../include ref_pp_phases.c | less

# 2. Compare predefined macros in strict ISO C99 vs default GNU23 mode
diff -u <(gcc -std=c99 -dM -E -x c /dev/null | sort) <(gcc -dM -E -x c /dev/null | sort) | head -n 40

# 3. Inspect GCC's GIMPLE SSA optimized tree before x86-64 assembly generation
gcc -std=c99 -O2 -I../../include -fdump-tree-optimized-stdout -S ref_pp_phases.c -o /dev/null
```

### Experiment 1B: Walking the Real Linux Kernel Stack Without `glibc` (`start_x86_64.S` + `ref_nolibc_linux.c`)
Open `start_x86_64.S` and `ref_nolibc_linux.c`. When Linux executes `execve("./build/ref_nolibc_linux", ...)`, there is **no dynamic linker (`PT_INTERP`) and no `libc.so.6`**. The kernel jumps straight to `_start` with `%rsp` pointing to `argc`, `argv[]`, `envp[]`, and `Elf64_auxv_t[]`:
```bash
./build/ref_nolibc_linux arg_alpha arg_beta
ldd ./build/ref_nolibc_linux || true
readelf -h -l -S -W ./build/ref_nolibc_linux
strace -i ./build/ref_nolibc_linux
```
Notice `strace` records **only two syscalls** after `execve`: your raw `write(1, ...)` and `exit(0)`! Compare that against `strace ./build/ref_pp_phases` (~35 syscalls from `ld-linux-x86-64.so.2` loading `libc.so.6`).

### Experiment 1C: 4-ISA Relocation & Disassembly Comparison
```bash
make isa
head -n 45 build/isa/ex01_reloc_probe_*.dis
```

---

## 3. Hands-On Student Coding Drills (`ex01_reloc_probe.c`)

Open `ex01_reloc_probe.c` and implement the three `TODO` functions:
1. **`ex01_eval_reloc_pc32`**: Compute signed 64-bit `val = S + A - (int64_t)P`, verify it fits in signed 32-bit `[INT32_MIN, INT32_MAX]`, and store `(int32_t)val`.
2. **`ex01_clamp_u32`**: Safe single-evaluation clamp replacing a buggy `CLAMP_MACRO` when operands have side effects.
3. **`ex01_find_auxv_val`**: Walk an array of `(a_type, a_val)` pairs until `a_type == 0` (`AT_NULL`) and extract the value for a requested key (e.g., `AT_PAGESZ = 6`).

Verify with:
```bash
make check-drills
make sanitize
make valgrind
```
