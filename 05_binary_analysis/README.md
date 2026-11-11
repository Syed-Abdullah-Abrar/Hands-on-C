# Lab 05: Linux Binary Analysis & Inspection

## 1. Overview & Mechanical Foundations
Every compiled C program on Linux targets the Executable and Linkable Format (ELF). A deep understanding of ELF layout, symbol visibility, assembly translation, and kernel system call boundaries is critical for systems programming, reverse engineering, and performance engineering.

This laboratory provides an automated inspection suite utilizing standard Linux binary analysis tools:
- `nm`: Inspects object and executable symbol tables.
- `readelf`: Analyzes ELF file headers, section headers, and segment program headers.
- `objdump`: Disassembles machine code into Intel-syntax x86_64 assembly.
- `strace`: Intercepts and logs Linux kernel system calls invoked by the process.

## 2. Directory Layout & Artifacts
```
05_binary_analysis/
├── Makefile            # Builds debug target and stripped target
├── test.sh             # Non-interactive automated test harness
├── target.c            # Diverse symbol target (.data, .bss, .rodata, text, syscalls)
└── README.md           # Lab manual
```

## 3. ELF Segments & Symbol Taxonomy

| Segment / Section | Description | Typical Memory Permissions | `readelf` Flags | `nm` Symbol Type |
|---|---|---|---|---|
| `.text` | Executable machine code instructions | Read + Execute (`R-X`) | `AX` (Alloc, Exec) | `T` (global), `t` (local/static) |
| `.rodata` | Read-only constants & string literals | Read-Only (`R--`) | `A` (Alloc) | `R` (global), `r` (local) |
| `.data` | Initialized global & static variables | Read + Write (`RW-`) | `WA` (Write, Alloc) | `D` (global), `d` (local) |
| `.bss` | Zero-initialized unallocated globals | Read + Write (`RW-`) | `WA` (Write, Alloc) `NOBITS` | `B` (global), `b` (local) |

### Note on `.bss` (`NOBITS`)
Variables in `.bss` (Block Started by Symbol) take **0 bytes** inside the executable binary on disk! The kernel allocates and zeroes out anonymous pages for the BSS segment only upon process instantiation during `execve()`.

## 4. Analysis Toolchain Quick Reference

### 4.1 Symbol Inspection (`nm`)
```bash
nm ./target
# Key symbol classification:
# T: Global function in .text
# t: Static/local function in .text
# D: Initialized global variable in .data
# B: Uninitialized global variable in .bss
# R: Read-only constant in .rodata
# U: Undefined symbol (to be resolved dynamically by ld.so)
```

### 4.2 Section Header Inspection (`readelf`)
```bash
readelf -W -S ./target
# Inspects 64-bit ELF section header table with flags and sizes
```

### 4.3 Machine Disassembly (`objdump`)
```bash
objdump -d -M intel ./target
# Disassembles .text section using Intel syntax:
# <operation> <destination>, <source> (e.g. mov rax, rdi)
```

### 4.4 Kernel System Call Tracing (`strace`)
```bash
strace -e trace=write,brk,mmap ./target
# Intercepts syscall interrupts (syscall instruction / SYS_enter)
```

## 5. Build & Automated Verification
Compile all targets (including stripped binary):
```bash
make all
```

Run automated verification:
```bash
make test
# or directly:
bash test.sh
```

## 6. References
- K&R 2nd Edition: Ch 4 (Storage Classes & Scope), Ch 8 (The UNIX System Interface)
- System V Application Binary Interface: AMD64 Architecture Processor Supplement
- Linux manpages: `elf(5)`, `readelf(1)`, `nm(1)`, `objdump(1)`, `strace(1)`
