# Module 07: Standard I/O & The UNIX System Interface

---

## Authoritative References
- Brian W. Kernighan & Dennis M. Ritchie, *The C Programming Language* (2nd Edition - ANSI C):
  - Chapter 7: Input and Output (§7.1–§7.8)
  - Chapter 8: The UNIX System Interface (§8.1–§8.6)
- ISO/IEC 9899:1999 (C99 Standard Specification):
  - §7.19 Input/output (`<stdio.h>`)
- IEEE Std 1003.1-2008 (POSIX.1-2008):
  - System Calls: `open`, `read`, `write`, `lseek`, `close`

---

## 1. First-Principles Theory & Memory Layout

### 1.1 User Space vs Kernel Space Boundary

In the UNIX computing model, user-space applications cannot directly access physical hardware controllers or disk storage sectors. Access is strictly mediated through the C Standard Library runtime (`libc`) and the Linux Kernel via **System Calls**:

```
 +-------------------------------------------------------------------+
 | User Space Application Process (Ring 3)                           |
 |   e.g. printf("Hello"), fgets(buf, sz, fp), fread(ptr, sz, n, fp) |
 +---------------------------------+---------------------------------+
                                   |
                                   v
 +-------------------------------------------------------------------+
 | C Standard Library User-Space Buffering (libc)                    |
 |   - FILE * struct (_IO_FILE): internal heap buffer, index, count  |
 |   - Buffering Modes: _IONBF (none), _IOLBF (line), _IOFBF (full)  |
 +---------------------------------+---------------------------------+
                                   |
          System Call Boundary     | CPU Mode Switch (SYSCALL)
          (Transition to Ring 0)   v
 +-------------------------------------------------------------------+
 | Linux Kernel Space (Ring 0)                                       |
 |   - File Descriptor Table: per-process integer array (0, 1, 2...) |
 |   - Open File Table: file offsets, read/write permissions, locks  |
 |   - VFS Inode Table & Kernel Page Cache                           |
 +---------------------------------+---------------------------------+
                                   |
                                   v
 +-------------------------------------------------------------------+
 | Physical Storage Device (NVMe / SSD / Block Device)               |
 +-------------------------------------------------------------------+
```

---

### 1.2 The Anatomy of `FILE *` Streams vs File Descriptors

A critical distinction in systems programming is the relationship between kernel-level file descriptors and user-space standard I/O streams:

1. **File Descriptor (FD)**:
   A lightweight, non-negative integer representing an index into the kernel's per-process file descriptor table:
   - `0` (`STDIN_FILENO`): Standard Input
   - `1` (`STDOUT_FILENO`): Standard Output
   - `2` (`STDERR_FILENO`): Standard Error
2. **`FILE *` Stream**:
   A pointer to an opaque user-space data structure (`struct _IO_FILE`) maintaining intermediate buffers in heap memory to reduce the frequency of expensive context switches:

```
 struct _IO_FILE Memory Layout:
 +-------------------------------------------------------+
 | int _fileno;        // Underlying kernel file descriptor
 | char *_IO_read_ptr; // Current read position within buffer
 | char *_IO_read_end; // End of valid read data in buffer
 | char *_IO_buf_base; // Start of heap-allocated buffer
 | char *_IO_buf_end;  // End boundary of buffer
 | short _flags;       // Buffering mode (_IOFBF, _IOLBF, _IONBF)
 +-------------------------------------------------------+
```

#### Standard Stream Buffering Defaults:
- **Interactive Terminal**: `stdin` and `stdout` are **Line-Buffered** (`_IOLBF`), flushing whenever a newline `'\n'` is encountered or input is requested.
- **Redirected to File**: `stdout` shifts automatically to **Fully-Buffered** (`_IOFBF`), flushing only when the buffer (typically 4096 or 8192 bytes) fills completely.
- `stderr` is permanently **Unbuffered** (`_IONBF`), transmitting bytes immediately to the kernel.

---

## 2. K&R Idiomatic Code Analysis

### Snippet 1: Variadic Printf Implementation (`minprintf`) (K&R §7.3)

```c
#include <stdio.h>
#include <stdarg.h>

void minprintf(const char *fmt, ...) {
    va_list ap; /* Points to each unnamed argument in turn */
    const char *p;
    char *sval;
    int ival;
    double dval;

    va_start(ap, fmt); /* Initialize ap to point to 1st unnamed argument */
    for (p = fmt; *p; p++) {
        if (*p != '%') {
            putchar(*p);
            continue;
        }
        switch (*++p) {
            case 'd':
                ival = va_arg(ap, int);
                printf("%d", ival);
                break;
            case 'f':
                dval = va_arg(ap, double);
                printf("%f", dval);
                break;
            case 's':
                for (sval = va_arg(ap, char *); *sval; sval++)
                    putchar(*sval);
                break;
            default:
                putchar(*p);
                break;
        }
    }
    va_end(ap); /* Clean up argument pointer */
}
```

#### Line-by-Line Execution Analysis:
1. `va_list ap;`:
   Declares an argument pointer object whose ABI representation maps to registers and stack frame spill areas.
2. `va_start(ap, fmt);`:
   Initializes `ap` to locate the address of the argument immediately following parameter `fmt`.
3. `va_arg(ap, Type)`:
   - Fetches the current argument assuming type `Type`.
   - Advances `ap` by the size of `Type` (taking into account default argument promotions: `char`/`short` are promoted to `int`, and `float` is promoted to `double`).
4. `va_end(ap);`:
   Restores any architecture-specific state and cleans up before function return.

---

### Snippet 2: Low-Level Unbuffered Copy (K&R §8.2)

```c
#include <unistd.h>

#define BUFSIZE 4096

int unbuffered_copy(void) {
    char buf[BUFSIZE];
    ssize_t n;

    while ((n = read(0, buf, BUFSIZE)) > 0) {
        if (write(1, buf, (size_t)n) != n) {
            return -1;
        }
    }
    return (n < 0) ? -1 : 0;
}
```

#### Line-by-Line Execution Analysis:
1. `read(0, buf, BUFSIZE)`:
   Issues a direct POSIX kernel system call reading up to 4096 bytes from file descriptor 0 (`stdin`).
2. Return value semantics:
   - $n > 0$: Exact number of bytes successfully transferred into `buf`.
   - $n = 0$: Reached End-Of-File (`EOF`).
   - $n < 0$: System call error occurred (global `errno` set).
3. Bypasses user-space buffering completely, triggering immediate CPU mode switches into Ring 0.

---

### Snippet 3: Minimal `fopen` and File Structure Allocation (K&R §8.5)

```c
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

#define PERMS 0666

typedef struct {
    int fd;
    int flags;
} MinimalFile;

MinimalFile *minimal_fopen(const char *name, char mode) {
    int fd;
    if (mode != 'r' && mode != 'w' && mode != 'a') return NULL;

    if (mode == 'w') {
        fd = creat(name, PERMS);
    } else if (mode == 'a') {
        fd = open(name, O_WRONLY | O_CREAT, PERMS);
        if (fd != -1) lseek(fd, 0L, SEEK_END);
    } else {
        fd = open(name, O_RDONLY, 0);
    }

    if (fd == -1) return NULL;

    MinimalFile *fp = malloc(sizeof(MinimalFile));
    if (!fp) {
        close(fd);
        return NULL;
    }
    fp->fd = fd;
    fp->flags = mode;
    return fp;
}
```

---

## 3. Compiler & Assembly View

### Direct Linux x86_64 Syscall Invocation

Unlike legacy 32-bit x86 systems that trapped into the kernel via software interrupt `int 0x80`, modern 64-bit Linux uses the dedicated `syscall` machine instruction:

- The system call number is loaded into `%rax`.
- System call arguments are passed in `%rdi, %rsi, %rdx, %r10, %r8, %r9` (Notice `%r10` replaces `%rcx` because `syscall` destroys `%rcx`).
- Return code arrives in `%rax` (values $-4095 \dots -1$ signify negative `errno`).

```assembly
# Direct assembly implementation of write(1, "GATE\n", 5)
.section .rodata
.LC0:
    .string "GATE\n"

.text
.globl direct_sys_write
direct_sys_write:
    movq    $1, %rax            # Syscall #1 is sys_write on x86_64 Linux
    movq    $1, %rdi            # Arg 1: FD = 1 (STDOUT_FILENO)
    leaq    .LC0(%rip), %rsi    # Arg 2: Buffer address
    movq    $5, %rdx            # Arg 3: Count = 5 bytes
    syscall                     # Enter Linux Kernel (Ring 0 trap)
    ret
```

---

### Vector Register Setup for Variadic Functions

Under the System V AMD64 ABI, before calling a variadic function like `printf`, the caller must set `%al` (the lowest byte of `%rax`) to indicate the count of SSE vector registers (`%xmm0`–`%xmm7`) used to pass floating-point arguments:

```assembly
    movl    $0, %eax            # 0 vector registers used (no floating-point args passed)
    call    printf
```

---

## 4. The GATE Trap Playbook

### Trap 7.1: Missing Ampersand in `scanf`
```c
int val;
scanf("%d", val); /* VULNERABILITY! */
```
- **Observed Behavior**: Segmentation fault.
- **Root Cause**: `scanf` requires a destination memory address. Passing `val` passes whatever indeterminate garbage value currently sits on the stack. `scanf` attempts to write into that arbitrary memory location, triggering a hardware memory protection fault.
- **Remediation**: Always pass the memory address: `scanf("%d", &val);`. (String arrays decay into addresses automatically: `scanf("%s", buf)`).

---

### Trap 7.2: `printf` Return Value Chaining
```c
int count = printf("%d", printf("%d", 1234));
```
- **Observed Behavior**: Prints `12344`, and sets `count = 1`.
- **Root Cause**: `printf` returns the **number of characters successfully transmitted**.
- **Execution Trace**:
  - Inner call `printf("%d", 1234)` outputs `1234` (4 characters) and returns `4`.
  - Outer call receives `4` as argument: `printf("%d", 4)` outputs `4` (1 character) and returns `1`.
  - Display displays `12344`, and `count` receives `1`.

---

### Trap 7.3: Dangling Newline in Input Buffer
```c
int age;
char name[50];
scanf("%d", &age);
fgets(name, sizeof(name), stdin);
```
- **Observed Behavior**: `fgets` terminates instantly without waiting for user input, storing an empty string `"\n"`.
- **Root Cause**: `scanf("%d", ...)` consumes numerical digits but leaves the trailing newline character `'\n'` sitting in the input buffer. `fgets` reads that leftover `'\n'` immediately and finishes.
- **Remediation**: Consume the trailing newline: `scanf("%d%*c", &age);` or execute a clearing `getchar()`.

---

### Trap 7.4: Buffered Stream Duplication Across `fork()`
```c
printf("GATE"); /* Note: NO newline! */
fork();
```
- **Observed Behavior**: If stdout is redirected to a file (`./prog > out.txt`), `"GATE"` appears **twice** in the output file!
- **Root Cause**: When redirected to a file, `stdout` becomes fully buffered (`_IOFBF`). The string `"GATE"` sits in the user-space heap buffer unflushed. The `fork()` system call duplicates the parent's entire address space, including the unflushed buffer. Upon process termination, both parent and child flush their identical buffers to the kernel, writing `"GATE"` twice.

---

### Trap 7.5: Comparison with `EOF` on Unsigned `char` Systems
```c
char c;
while ((c = getchar()) != EOF) {
    putchar(c);
}
```
- **Observed Behavior**: Infinite loop on architectures where `char` is unsigned (e.g., ARM, or under `-funsigned-char`).
- **Root Cause**: `EOF` is negative integer `-1`. If `char` is unsigned, `c` holds values in range $[0, 255]$. When `getchar()` returns `EOF`, `(unsigned char)(-1)` becomes `255`, which never equals `-1`.
- **Remediation**: Always declare input characters as `int c;`.

---

### Trap 7.6: Unbounded Input Buffer Overflow with `scanf("%s", ...)`
```c
char buffer[16];
scanf("%s", buffer); /* VULNERABILITY! */
```
- **Root Cause**: `scanf("%s")` reads characters until whitespace is encountered, writing past the allocated 16-byte boundary and corrupting the execution stack frame.
- **Remediation**: Bound the input width: `scanf("%15s", buffer);` or use `fgets(buffer, sizeof(buffer), stdin);`.

---

### Trap 7.7: File Descriptor Exhaustion Leak
```c
for (int i = 0; i < 2000; i++) {
    int fd = open("log.txt", O_RDONLY);
    /* Forgot close(fd)! */
}
```
- **Root Cause**: Operating systems enforce a strict per-process limit on open file descriptors (`RLIMIT_NOFILE`, typically 1024). Once exhausted, subsequent `open` or `socket` calls fail with `EMFILE`.

---

## 5. K&R Hands-On Exercises (Compilable C99)

### Exercise 7.1: Robust Dynamic Line Reader with `fgets`

**Objective**: Implement `read_full_line(FILE *fp)` to read arbitrarily long text lines without buffer overflow, dynamically reallocating capacity.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *read_full_line(FILE *fp) {
    size_t capacity = 128;
    size_t length = 0;
    char *buf = malloc(capacity);
    if (!buf) return NULL;

    while (fgets(buf + length, (int)(capacity - length), fp)) {
        length += strlen(buf + length);
        if (length > 0 && buf[length - 1] == '\n') {
            break; /* Full line acquired */
        }
        capacity *= 2;
        char *new_buf = realloc(buf, capacity);
        if (!new_buf) {
            free(buf);
            return NULL;
        }
        buf = new_buf;
    }

    if (length == 0) {
        free(buf);
        return NULL;
    }
    return buf;
}

int main(void) {
    FILE *tmp = tmpfile();
    if (!tmp) return 1;

    fputs("GATE CSE 2026 Systems Mastery\nSecond Line\n", tmp);
    rewind(tmp);

    char *line1 = read_full_line(tmp);
    if (line1) {
        printf("Read Line 1: %s", line1);
        free(line1);
    }

    char *line2 = read_full_line(tmp);
    if (line2) {
        printf("Read Line 2: %s", line2);
        free(line2);
    }

    fclose(tmp);
    return 0;
}
```

---

### Exercise 7.2: Custom `my_dprintf` to Raw File Descriptors

**Objective**: Implement formatted printing directly to a POSIX file descriptor using `vsnprintf` and `write`, bypassing standard C library stream buffers.

```c
#include <unistd.h>
#include <stdarg.h>
#include <stdio.h>
#include <stddef.h>

int my_dprintf(int fd, const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    if (n > 0) {
        size_t total_written = 0;
        size_t to_write = (size_t)n < sizeof(buf) ? (size_t)n : sizeof(buf) - 1;
        while (total_written < to_write) {
            ssize_t w = write(fd, buf + total_written, to_write - total_written);
            if (w < 0) return -1;
            total_written += (size_t)w;
        }
    }
    return n;
}

int main(void) {
    my_dprintf(1, "Direct Write to FD 1: Score = %d, Target = %s\n", 100, "GATE CSE");
    return 0;
}
```

---

### Exercise 7.3: File Comparison Utility (`compare_streams`)

**Objective**: Implement a stream comparison utility that compares two file streams line-by-line and reports the first differing line and content.

```c
#include <stdio.h>
#include <string.h>

int compare_streams(FILE *f1, FILE *f2) {
    char l1[512], l2[512];
    int line_num = 1;

    while (1) {
        char *r1 = fgets(l1, sizeof(l1), f1);
        char *r2 = fgets(l2, sizeof(l2), f2);

        if (!r1 && !r2) {
            printf("Files are identical.\n");
            return 0;
        }
        if (!r1 || !r2 || strcmp(l1, l2) != 0) {
            printf("Difference at line %d:\n", line_num);
            printf("Stream 1: %s", r1 ? l1 : "<EOF>\n");
            printf("Stream 2: %s", r2 ? l2 : "<EOF>\n");
            return 1;
        }
        line_num++;
    }
}

int main(void) {
    FILE *f1 = tmpfile();
    FILE *f2 = tmpfile();
    if (!f1 || !f2) return 1;

    fputs("Line Alpha\nLine Beta\n", f1);
    fputs("Line Alpha\nLine Gamma\n", f2);
    rewind(f1);
    rewind(f2);

    int diff = compare_streams(f1, f2);
    printf("Comparison exit status: %d\n", diff);

    fclose(f1);
    fclose(f2);
    return 0;
}
```

---

## 6. GATE CSE Mock Problem Set

### Problem 1 (NAT - 2 Marks)
**Question**: Consider the following C program:
```c
#include <stdio.h>
int main(void) {
    int x = 1234;
    int ret = printf("%d", printf("%d", x));
    printf("\n%d\n", ret);
    return 0;
}
```
What is the second decimal integer printed to standard output (the value of `ret`)?

#### Mechanical Execution Trace:
1. Inner Call: `printf("%d", 1234)`
   - Prints string `"1234"` to stdout.
   - Character count printed = 4.
   - Returns integer `4`.
2. Outer Call: `printf("%d", 4)`
   - Prints string `"4"` to stdout.
   - Character count printed = 1.
   - Returns integer `1`.
3. Total characters output across first line: `12344`.
4. `ret` receives the return value of the outer `printf`, which is `1`.

**Verified Answer**: `1`

---

### Problem 2 (NAT - 2 Marks)
**Question**: What is the value of `x` after executing the following program?
```c
#include <stdio.h>
int main(void) {
    int x = 0;
    sscanf("98765", "%2d%*d", &x);
    printf("%d\n", x);
    return 0;
}
```

#### Mechanical Execution Trace:
1. Input buffer string: `"98765"`.
2. Format directive `%2d`:
   - Maximum field width is 2 characters.
   - Consumes `'9'` and `'8'`, converting to decimal integer $98$.
   - Stores $98$ into the integer addressed by `&x`.
3. Format directive `%*d`:
   - The asterisk `*` denotes **assignment suppression**.
   - Consumes the remaining consecutive digits (`"765"`), but discards them without writing.
4. Final value of `x` is `98`.

**Verified Answer**: `98`

---

### Problem 3 (NAT - 2 Marks)
**Question**: A file contains the string `"GATE2026_EXAM"`. A program opens this file and executes:
```c
#include <stdio.h>
int main(void) {
    FILE *fp = tmpfile();
    if (!fp) return 1;
    fputs("GATE2026_EXAM", fp);
    rewind(fp);

    fseek(fp, 4, SEEK_SET);
    fseek(fp, 3, SEEK_CUR);
    long pos = ftell(fp);
    printf("%ld\n", pos);
    fclose(fp);
    return 0;
}
```
What is the integer value of `pos` printed?

#### Mechanical Execution Trace:
1. Initial file position after `rewind(fp)`: $0$.
2. `fseek(fp, 4, SEEK_SET)`:
   - Seeks relative to beginning of file (`SEEK_SET`).
   - Current offset becomes $4$.
3. `fseek(fp, 3, SEEK_CUR)`:
   - Seeks relative to current offset (`SEEK_CUR`).
   - Current offset becomes $4 + 3 = 7$.
4. `ftell(fp)` queries the current byte position: returns `7`.

**Verified Answer**: `7`

---

### Problem 4 (MCQ - 2 Marks)
**Question**: Consider the following program executed in a Linux terminal environment:
```c
#include <stdio.h>
#include <unistd.h>
int main(void) {
    printf("GATE");
    fork();
    return 0;
}
```
If the output of this program is redirected to a text file using `./prog > out.txt`, how many times does the word `"GATE"` appear inside `out.txt`?
- (A) 1
- (B) 2
- (C) 0
- (D) 4

#### Mechanical Execution Trace:
1. When standard output is connected to an interactive terminal, `stdout` is line-buffered.
2. When redirected to a regular file (`> out.txt`), the C library automatically reconfigures `stdout` to **fully-buffered** (`_IOFBF`).
3. `printf("GATE")` writes 4 bytes into the heap stream buffer. Because there is no newline and the buffer capacity is not exceeded, no flush occurs.
4. `fork()` creates an exact clone of the process, including the user-space stream buffer containing unflushed `"GATE"`.
5. Upon process termination, the C runtime exit handler in BOTH the parent and child processes flushes their private buffers to the kernel file descriptor.
6. Consequently, `"GATE"` is written twice.

**Verified Answer**: `(B) 2`

---

### Problem 5 (MCQ - 2 Marks)
**Question**: Under the POSIX systems programming standard, which integer file descriptor values correspond to standard input, standard output, and standard error respectively?
- (A) 1, 2, 3
- (B) 0, 1, 2
- (C) 0, 2, 1
- (D) -1, 0, 1

#### Mechanical Trace:
- By POSIX.1-2008 standard constants:
  - `STDIN_FILENO` = `0`
  - `STDOUT_FILENO` = `1`
  - `STDERR_FILENO` = `2`

**Verified Answer**: `(B) 0, 1, 2`
