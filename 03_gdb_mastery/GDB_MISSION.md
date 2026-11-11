# GDB Mastery Mission Guide: Advanced Systems Debugging

Welcome to the Systems Crash Triage Laboratory. As a systems programmer or kernel engineer, when a production daemon or bare-metal driver panics, you do not insert `printf` statements and recompile; you load the core dump or launch GDB to isolate mechanical root causes.

This mission guide covers GDB text user interface (TUI) navigation, stack frame traversal, memory examination, hardware watchpoints, and conditional breakpoints across four diagnostic crash targets.

---

## 1. GDB Command Architecture & Cheat Sheet

### 1.1 TUI (Text User Interface) Navigation
GDB features a built-in curses-based split-window TUI that renders source code, assembly instructions, and hardware registers alongside the command prompt.

| Key / Command | Action / Behavior |
|---|---|
| `layout src` | Displays source code window above command window |
| `layout asm` | Displays assembly disassembly window above command window |
| `layout split` | Splits window into source code and assembly side-by-side or stacked |
| `layout regs` | Displays general-purpose and floating-point CPU registers |
| `focus <win>` | Shifts keyboard focus between windows (`src`, `asm`, `regs`, `cmd`) |
| `Ctrl-X A` | Toggles TUI mode on and off |
| `Ctrl-L` | Redraws / refreshes the curses screen after console noise |
| `tui disable` | Gracefully drops back to raw CLI mode |

### 1.2 Execution Control & Stepping
| Command | Shorthand | Mechanical Behavior |
|---|---|---|
| `run [args]` | `r` | Starts program execution from entry point (`_start` / `main`) |
| `continue` | `c` | Resumes execution until next breakpoint, watchpoint, or signal |
| `step` | `s` | Steps into function call at source level |
| `next` | `n` | Steps over function call at source level |
| `stepi` | `si` | Executes exactly one machine instruction, stepping into calls |
| `nexti` | `ni` | Executes exactly one machine instruction, stepping over calls |
| `finish` | `fin` | Continues execution until current stack frame returns |
| `until <line>` | `u` | Executes until the specified line or loop termination |

### 1.3 Stack Frame Inspection
Each nested C function call creates an activation record (stack frame) delimited by `%rbp` (base pointer) and `%rsp` (stack pointer).

| Command | Action |
|---|---|
| `backtrace` / `bt` | Prints the entire call stack from innermost to outermost frame |
| `bt full` | Prints call stack including all local variables in each frame |
| `bt <N>` | Prints only the top `N` innermost frames |
| `frame <N>` / `f <N>` | Shifts GDB focus to frame index `N` |
| `up` / `down` | Moves up (toward `main`) or down (toward crash site) one stack frame |
| `info frame` | Displays stack frame address, saved instruction pointer, and caller |
| `info args` | Displays arguments passed into the current frame |
| `info locals` | Displays all local variables allocated in current frame |

### 1.4 Memory Examination (`x` Command)
Format: `x/[Count][Format][Size] <Address>`

- **Count**: Number of units to display (default: 1).
- **Format**:
  - `x`: Hexadecimal
  - `d`: Signed decimal
  - `u`: Unsigned decimal
  - `o`: Octal
  - `t`: Binary
  - `c`: ASCII character
  - `s`: Null-terminated string
  - `i`: Machine instruction (disassembly)
- **Size**:
  - `b`: Byte (1 byte, 8 bits)
  - `h`: Halfword (2 bytes, 16 bits)
  - `w`: Word (4 bytes, 32 bits)
  - `g`: Giant word (8 bytes, 64 bits)

**Canonical Examples**:
- `x/16xb $rsp`: Examine 16 bytes at current stack top in hex bytes.
- `x/4xw ptr`: Examine 4 words (32-bit words) at address `ptr` in hex.
- `x/8gx $rbp - 64`: Examine 8 64-bit quadwords on the stack relative to `%rbp`.
- `x/5i $rip`: Disassemble the next 5 machine instructions at instruction pointer.
- `x/s str_ptr`: Dump null-terminated C string at address.

### 1.5 Breakpoints & Watchpoints
- **Conditional Breakpoint**:
  ```gdb
  break process_sensor_record if record == 0
  break main.c:45 if count > 100
  condition 2 index == 15
  ```
- **Hardware Watchpoints** (leverages x86_64 CPU debug registers `DR0`–`DR3`):
  - `watch <expr>`: Breaks when the value of `<expr>` is written/modified.
  - `rwatch <expr>`: Breaks when the value of `<expr>` is read.
  - `awatch <expr>`: Breaks when `<expr>` is either read or written.
  - `info watchpoints`: Lists active watchpoints.

---

## 2. Mission 1: Triage `segfault.c` (Null Pointer Dereference)

### 2.1 Mechanical Context
When user-space code attempts to read or write virtual address `0x0000000000000000`, the MMU looks up page table entries and detects an unmapped page. The CPU triggers a Page Fault exception (#PF), and the Linux kernel delivers `SIGSEGV` (signal 11) to the thread.

### 2.2 Triage Procedure
1. Launch target in GDB:
   ```bash
   gdb ./segfault
   ```
2. Enable TUI source layout:
   ```gdb
   (gdb) layout src
   ```
3. Run the binary to trigger the fault:
   ```gdb
   (gdb) run
   ```
   *Output*:
   ```
   Program received signal SIGSEGV, Segmentation fault.
   0x0000555555555199 in process_sensor_record (record=0x0) at segfault.c:24
   24          return *record * 2 + 1;
   ```
4. Query the backtrace:
   ```gdb
   (gdb) bt
   #0  process_sensor_record (record=0x0) at segfault.c:24
   #1  compute_telemetry_batch (records=0x7fffffffd320, count=4) at segfault.c:32
   #2  main () at segfault.c:49
   ```
5. Inspect frame 0 arguments and registers:
   ```gdb
   (gdb) info args
   record = 0x0
   (gdb) info registers rdi
   rdi            0x0                 0
   ```
   Notice that register `%rdi` (the first argument under System V AMD64 ABI) holds `0x0`.
6. Navigate up to frame 1 to determine who passed `NULL`:
   ```gdb
   (gdb) up
   #1  compute_telemetry_batch (records=0x7fffffffd320, count=4) at segfault.c:32
   (gdb) print i
   $1 = 2
   (gdb) print records[2]
   $2 = (int *) 0x0
   ```
   *Root Cause*: `batch[2]` was set to `NULL` in `main()`, but `process_sensor_record` lacked defensive pointer validation (`if (record == NULL)`).

---

## 3. Mission 2: Triage `infinite_recursion.c` (Stack Overflow)

### 3.1 Mechanical Context
On x86_64 Linux, thread stacks default to 8 MB (`ulimit -s`). Each function call executes `call`, pushing the 8-byte return address onto `%rsp` and decrementing `%rsp` by stack frame allocation sizes. When runaway recursion pushes `%rsp` past the stack guard page into unmapped space, the kernel delivers `SIGSEGV`.

### 3.2 Triage Procedure
1. Launch target:
   ```bash
   gdb ./infinite_recursion
   ```
2. Run until crash:
   ```gdb
   (gdb) run
   ```
   *Output*:
   ```
   Program received signal SIGSEGV, Segmentation fault.
   0x00005555555551a3 in recursive_accumulator ... at infinite_recursion.c:29
   ```
3. Examine backtrace depth:
   ```gdb
   (gdb) bt 10
   ```
   Notice thousands of consecutive `recursive_accumulator` activation records with decrementing negative integers (`n = -524050, -524051, ...`).
4. Inspect stack pointer:
   ```gdb
   (gdb) print $rsp
   $1 = (void *) 0x7ffffefff020
   ```
   Compare `$rsp` against the stack baseline: `%rsp` has traveled 8 megabytes downward from `0x7fffffffd000` down to `0x7ffffefff000`, striking the kernel guard page.
5. Inspect termination logic:
   ```gdb
   (gdb) list recursive_accumulator
   ```
   *Root Cause*: Base case tested `if (n == 0)`, but input was negative (`-5`), so `n - 1` decremented infinitely away from zero.

---

## 4. Mission 3: Triage `corrupted_pointer.c` (Use-After-Free)

### 4.1 Mechanical Context
When memory is released via `free(ptr)`, the allocator (glibc ptmalloc) reclaims the chunk, inserts it into an unsorted/tcache bin, and overwrites parts of the user payload with metadata pointers (such as `fd` and `bk`). Retaining a dangling pointer and writing to it (`ptr->access_count += 5`) corrupts allocator metadata or clobbers newly allocated data.

### 4.2 Triage Procedure
1. Launch target:
   ```bash
   gdb ./corrupted_pointer
   ```
2. Set a breakpoint at `destroy_session`:
   ```gdb
   (gdb) break destroy_session
   (gdb) run
   ```
3. Inspect the heap record before free:
   ```gdb
   (gdb) print *s
   $1 = {session_id = 1001, access_count = 1, user_tag = "admin_user"}
   (gdb) x/4xw s
   0x555555559420: 0x000003e9 0x00000001 0x696d6461 0x73755f6e
   ```
4. Finish `destroy_session` and return to `main()`:
   ```gdb
   (gdb) finish
   ```
5. Set a hardware watchpoint on the access count member of the freed block:
   ```gdb
   (gdb) watch session->access_count
   Hardware watchpoint 2: session->access_count
   ```
6. Continue execution:
   ```gdb
   (gdb) continue
   ```
   *Output*:
   ```
   Hardware watchpoint 2: session->access_count
   Old value = 1
   New value = 6
   main () at corrupted_pointer.c:70
   ```
   GDB stops immediately after the instruction that modifies the memory address of the freed heap block!
7. Dump the memory location:
   ```gdb
   (gdb) x/4xw session
   ```
   *Root Cause*: `destroy_session(session)` freed the heap memory, but `session` was not set to `NULL` in the caller. Subsequent writes corrupted the freed block.

---

## 5. Mission 4: Triage `struct_alignment.c` (Struct Padding Trap)

### 5.1 Mechanical Context
Under the System V AMD64 ABI:
- Types are aligned to their natural width (e.g. `uint32_t` requires 4-byte alignment, `uint16_t` requires 2-byte alignment).
- Compilers automatically insert padding bytes between struct members to satisfy alignment rules.
- Serialized network packets and binary file headers are typically packed (no padding). Direct pointer casting `(struct Header *)wire_buffer` causes misaligned reads and padding offsets.

### 5.2 Triage Procedure
1. Launch target:
   ```bash
   gdb ./struct_alignment
   ```
2. Run and inspect struct layout sizes and offsets:
   ```gdb
   (gdb) break main
   (gdb) run
   (gdb) print sizeof(struct NetworkHeader)
   $1 = 12
   (gdb) print (size_t)&(((struct NetworkHeader *)0)->version)
   $2 = 0
   (gdb) print (size_t)&(((struct NetworkHeader *)0)->sequence)
   $3 = 4
   (gdb) print (size_t)&(((struct NetworkHeader *)0)->checksum)
   $4 = 8
   ```
   Notice that even though the members sum to $1 + 4 + 2 = 7$ bytes, `sizeof` is 12 bytes!
   - Offset 0: `version` (1 byte)
   - Offset 1..3: **Padding (3 bytes)**
   - Offset 4..7: `sequence` (4 bytes)
   - Offset 8..9: `checksum` (2 bytes)
   - Offset 10..11: **Trailing padding (2 bytes)**
3. Advance to `buggy_deserialize_stream`:
   ```gdb
   (gdb) break buggy_deserialize_stream
   (gdb) continue
   (gdb) next
   ```
4. Inspect raw bytes vs struct member values:
   ```gdb
   (gdb) x/7xb raw_wire_data
   0x7fffffffd311: 0x01 0x44 0x33 0x22 0x11 0xbb 0xaa
   (gdb) print /x hdr->sequence
   $5 = 0xaabb11
   ```
   *Analysis*: In the wire buffer, `sequence` starts at byte offset 1 (`0x44, 0x33, 0x22, 0x11`). But because the struct expects `sequence` at offset 4, it reads bytes 4..7 (`0x11, 0xbb, 0xaa, [garbage]`), leading to severe silent data corruption!
   *Root Cause*: ABI natural padding was ignored when casting raw wire bytes to a C structure. Deserialization must either copy fields explicitly via `memcpy` / bitwise shifts or use packed serialization attributes.
