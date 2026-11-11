# Lab 03: GDB Mastery & Linux Systems Debugging

## Overview
This laboratory trains systems programmers to systematically diagnose, isolate, and debug common crash patterns and memory corruption bugs in C programs using GNU Debugger (GDB).

## Target Programs
1. `segfault.c`: Null pointer dereference triggering `SIGSEGV` at address `0x0`.
2. `infinite_recursion.c`: Runaway recursion exhausting the 8MB thread stack and crashing on the stack guard page.
3. `corrupted_pointer.c`: Use-after-free and dangling pointer mutation tracked via hardware watchpoints.
4. `struct_alignment.c`: ABI struct padding traps and misaligned stream deserialization bugs.

## Directory Layout
```
03_gdb_mastery/
├── Makefile                # Build system (all, clean, test)
├── test.sh                 # Non-interactive automated test harness
├── GDB_MISSION.md          # Comprehensive GDB debugging guide & cheat sheet
├── segfault.c              # Null pointer dereference target
├── infinite_recursion.c    # Stack exhaustion target
├── corrupted_pointer.c     # Use-after-free target
├── struct_alignment.c      # Struct padding trap target
├── scripts/                # Automated GDB non-interactive batch scripts
│   ├── gdb_segfault.gdb
│   ├── gdb_recursion.gdb
│   ├── gdb_pointer.gdb
│   └── gdb_struct.gdb
└── README.md               # Lab documentation
```

## Compilation & Execution
Compile all targets under strict C99 with debug symbols:
```bash
make all
```

Run interactive GDB on any target:
```bash
gdb ./segfault
(gdb) layout src
(gdb) run
(gdb) bt
```

Run the automated triage test suite:
```bash
make test
# or directly:
bash test.sh
```

## References
- K&R 2nd Edition: Ch 4 (Functions & Program Structure), Ch 5 (Pointers & Addresses)
- ISO C99 Standard: ISO/IEC 9899:1999
- System V AMD64 ABI: Register calling conventions & natural struct alignment
