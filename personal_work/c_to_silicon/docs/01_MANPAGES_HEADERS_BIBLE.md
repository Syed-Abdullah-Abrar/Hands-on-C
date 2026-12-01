# 01 — Offline Manpages, System Headers & Linux Kernel Interfaces Bible

A systems engineer does not guess function signatures, `errno` codes, struct layouts, or syscall numbers. On your Ubuntu Linux machine, the authoritative documentation is already installed on disk in **four offline layers**:
1. **Manual Pages (`man 1..8`)**
2. **System & Compiler C Headers (`/usr/include/` and `/usr/lib/gcc/x86_64-linux-gnu/15/include/`)**
3. **Live Kernel Process & Hardware Pseudo-Filesystems (`/proc` and `/sys`)**
4. **Binary Self-Documentation (`--help`, `-v`, `--target-help`, `-dM -E`)**

---

## 1. Mastering `man`: Sections, Search & Anatomy

### 1.1 The Numbered Sections (Always Pass the Section Number!)
Running `man printf` opens **Section 1** (`/usr/bin/printf` shell utility), **not** the C library function! Always specify the section:

| Section | Domain | Verified Examples Installed on Your Host |
| :---: | :--- | :--- |
| **`1`** | User commands & toolchain binaries | `man 1 gcc`, `man 1 gdb`, `man 1 make`, `man 1 readelf`, `man 1 objdump`, `man 1 nm`, `man 1 strace`, `man 1 perf`, `man 1 valgrind`, `man 1 llvm-mca-21`, `man 1 taskset`, `man 1 xxd` |
| **`2`** | **Linux Kernel System Calls** (Ring-3 $\rightarrow$ Ring-0 wrappers) | `man 2 syscalls`, `man 2 syscall`, `man 2 write`, `man 2 read`, `man 2 open`, `man 2 close`, `man 2 mmap`, `man 2 execve`, `man 2 _exit`, `man 2 fsync`, `man 2 ftruncate`, `man 2 rename` |
| **`3`** | **C Library Functions (`glibc`)** (Userspace) | `man 3 printf`, `man 3 errno`, `man 3 malloc`, `man 3 memcpy`, `man 3 strtol`, `man 3 isnan`, `man 3 exit` |
| **`5`** | File formats & kernel pseudo-filesystems | `man 5 elf`, `man 5 proc`, `man 5 core` |
| **`7`** | Standards, conventions, & architecture overviews | `man 7 operator`, `man 7 ascii`, `man 7 signal`, `man 7 feature_test_macros`, `man 7 vdso`, `man 7 libc` |
| **`8`** | System administration & dynamic linker | `man 8 ld.so` |

> **Environment Note (Verified):** POSIX `.3p` pages (`manpages-posix-dev`) and GNU Texinfo manuals (`gcc-doc`) are **not** installed on this host (`info gcc` falls back to `man 1 gcc`). Use sections `2`, `3`, `5`, `7`, and `8` directly.

### 1.2 Fast Terminal Navigation Inside `man` (`less` pager)
```text
/pattern<Enter>   Search forward (e.g., /^ERRORS or /^RETURN VALUE or /O_CLOEXEC)
n / N             Jump to next / previous match
g / G             Jump to top / bottom of manpage
q                 Quit
```

Discovery commands from bash:
```bash
man -f printf               # Same as `whatis printf`: list every section containing 'printf'
man -k crc                  # Same as `apropos crc`: keyword search across all manpage summaries
man -w 5 elf                # Print exact file path (/usr/share/man/man5/elf.5.gz)
```

### 1.3 How to Read a Section 2/3 Manpage Like a Systems Engineer
Never stop after reading `DESCRIPTION`. Read in this exact order:
1. **`SYNOPSIS`**: Check required `#include` headers **and** `Feature Test Macro Requirements` (e.g., `_POSIX_C_SOURCE >= 200809L`—explaining why `-std=c99` hides POSIX symbols in glibc headers unless `-D_POSIX_C_SOURCE=200809L` is defined! Read `man 7 feature_test_macros`).
2. **`RETURN VALUE`**: Check the exact return type (`ssize_t`, `int`, `void *`), sentinel (`-1`, `NULL`, `MAP_FAILED`), and **partial-transfer semantics** (`read(2)` and `write(2)` legally return fewer bytes than requested!).
3. **`ERRORS`**: Enumerate every `errno` your code must handle (`EINTR` signal interruption, `EAGAIN`, `ENOSPC`, `EINVAL`, `EEXIST`).
4. **`VERSIONS` / `STANDARDS` (`CONFORMING TO`)**: Separate ISO C99 from POSIX.1-2008 from Linux-only extensions.
5. **`NOTES` / `C LIBRARY/KERNEL DIFFERENCES`**: Crucial section! For example, `man 2 open` explains how glibc's `open()` wrapper actually invokes the kernel's `openat(2)` syscall on modern Linux, and `man 2 _exit` explains how `exit_group(2)` terminates all threads in a process.

---

## 2. Surgical Tour of Your Installed `/usr/include/` Headers

Headers are executable specifications. Open them directly in Neovim (`nvim -R <path>`) in read-only mode.

### 2.1 `/usr/include/elf.h` — The Complete ELF64 Binary Specification in C Structs
Verified line locations on your machine:
- **Lines `81–97` (`Elf64_Ehdr`)**: The 64-byte ELF File Header at byte offset `0` (`e_ident[16]`, `e_type`, `e_machine`, `e_entry`, `e_phoff`, `e_shoff`, `e_shnum`, `e_shstrndx`). Compare every field directly against `readelf -h`!
- **Lines `397–409` (`Elf64_Shdr`)**: The 64-byte Section Header (`sh_name`, `sh_type`, `sh_flags` such as `SHF_WRITE | SHF_ALLOC | SHF_EXECINSTR`, `sh_addr`, `sh_offset`, `sh_size`). Compare against `readelf -S -W`!
- **Lines `530–538` (`Elf64_Sym`)**: Symbol Table Entry (`st_name`, `st_info` binding/type, `st_other` visibility, `st_shndx`, `st_value`, `st_size`). Compare against `readelf -Ws` and `nm`!
- **Lines `661–666` (`Elf64_Rela`)**: Relocation Entry with Explicit Addend (`r_offset`, `r_info` encoding symbol index in upper 32 bits + relocation type in lower 32 bits, signed `r_addend`). Compare against `readelf -r`!
- **Lines `697–707` (`Elf64_Phdr`)**: Program Header / Loader Segment (`p_type` `PT_LOAD`/`PT_INTERP`/`PT_DYNAMIC`/`PT_GNU_STACK`/`PT_GNU_RELRO`, `p_flags` `PF_R|PF_W|PF_X`, `p_offset`, `p_vaddr`, `p_filesz`, `p_memsz`). Compare against `readelf -l`!
- **Lines `1185–1250` (`Elf64_auxv_t` & `AT_*`)**: Auxiliary Vector passed on the initial stack by the Linux kernel (`AT_PHDR=3`, `AT_PAGESZ=6`, `AT_ENTRY=9`, `AT_RANDOM=25`). You read this directly in **Day 01 (`ref_nolibc_linux.c`)**!

### 2.2 `/usr/include/x86_64-linux-gnu/asm/unistd_64.h` — Kernel Syscall Table
Maps every x86-64 system call name to the exact integer placed in `%rax` before executing `syscall`:
- `__NR_read = 0`, `__NR_write = 1`, `__NR_open = 2`, `__NR_close = 3`, `__NR_fstat = 5`, `__NR_lseek = 8`, `__NR_mmap = 9`, `__NR_pread64 = 17`, `__NR_pwrite64 = 18`, `__NR_exit = 60`, `__NR_fsync = 74`, `__NR_ftruncate = 77`, `__NR_rename = 82`, `__NR_exit_group = 231`, `__NR_openat = 257`.

### 2.3 Compiler-Provided Freestanding Headers (`/usr/lib/gcc/x86_64-linux-gnu/15/include/`)
Why do `<stdint.h>`, `<limits.h>`, `<float.h>`, and `<stddef.h>` work even with `-ffreestanding -nostdlib`? Because **the compiler itself** supplies them, not `glibc`!
- Inspect `/usr/lib/gcc/x86_64-linux-gnu/15/include/float.h`: see how `FLT_MANT_DIG`, `FLT_EPSILON`, and `FLT_MIN` map straight onto GCC's built-in `__FLT_*__` compiler macros.
- Inspect `/usr/lib/gcc/x86_64-linux-gnu/15/include/limits.h` and `/usr/include/stdint.h`: see how `INT_MIN` is written `(-INT_MAX - 1)` rather than `-2147483648`! *(Crucial C99 insight: in C99, `-2147483648` has no negative integer literal token—it parses as unary `-` applied to positive `2147483648`, which overflows 32-bit `int` and promotes to `long`! Writing `(-2147483647 - 1)` keeps the type strictly `int`!)*

---

## 3. Live Linux Kernel Inspection (`/proc` & `/sys`)

Run these commands during your labs to watch Linux manage virtual memory, file descriptors, and silicon caches in real time (documented in `man 5 proc`):

```bash
# 1. Inspect virtual memory segments (PIE .text R-X, .rodata R--, .data/.bss RW-, heap, libc, stack, vDSO, vvar)
cat /proc/self/maps

# 2. Compare two consecutive runs to see ASLR randomizing virtual base addresses!
head -n 3 /proc/self/maps && head -n 3 /proc/self/maps

# 3. Dump the raw binary ELF Auxiliary Vector (AT_*) given by the kernel to `od`
od -tx8 /proc/self/auxv

# 4. Inspect open file descriptors (0=stdin, 1=stdout, 2=stderr) of the current process
ls -l /proc/self/fd

# 5. Query exact per-core cache sizes, associativity, and shared CPU masks from sysfs
head -n 1 /sys/devices/system/cpu/cpu0/cache/index*/{level,type,size,coherency_line_size,shared_cpu_list}
```

---

## 4. Querying Compiler Internals Directly (`gcc` & `clang`)

```bash
# Dump all predefined macros for strict ISO C99 vs GNU23 default
gcc -std=c99 -dM -E -x c /dev/null | sort | less

# Show exact sub-commands (cc1, as, collect2, crt1.o, crti.o, crtn.o) and header search paths
gcc -std=c99 -v -E -x c /dev/null -o /dev/null

# List all target-specific x86 optimization/ISA options supported by GCC 15.2
gcc --help=target | less
gcc -Q --help=optimizers -O2 | less

# Inspect GCC's internal SSA / GIMPLE optimization pass output (middle-end IR before assembly!)
gcc -std=c99 -O2 -fdump-tree-optimized-stdout -S file.c -o /dev/null
```
