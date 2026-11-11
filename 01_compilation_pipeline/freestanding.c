/*
 * freestanding.c — Freestanding Bare-Metal C Program on Linux x86_64
 *
 * Demonstrates:
 *   - Execution without standard C library runtime (no crt1.o, crti.o, libc.so).
 *   - Direct System V AMD64 Linux kernel system calls via inline assembly.
 *   - Direct invocation of the kernel entry point `_start`.
 *   - Manual static linking via GNU linker `ld`.
 *
 * Syscall calling convention (System V AMD64):
 *   Syscall number -> %rax
 *   Arg 1          -> %rdi
 *   Arg 2          -> %rsi
 *   Arg 3          -> %rdx
 *   Syscall op     -> syscall (kernel clobbers %rcx and %r11)
 *
 * Standard: ISO C99 (-std=c99 -Wall -Wextra -Werror -pedantic -nostdlib)
 */

#define SYS_WRITE 1
#define SYS_EXIT  60
#define STDOUT_FILENO 1

/* Syscall wrapper prototypes */
static long sys_write(int fd, const void *buf, unsigned long count);
static void sys_exit(int status);
void _start(void);

static long sys_write(int fd, const void *buf, unsigned long count)
{
    long ret;
    __asm__ __volatile__(
        "syscall"
        : "=a"(ret)
        : "a"((long)SYS_WRITE),
          "D"((long)fd),
          "S"(buf),
          "d"(count)
        : "rcx", "r11", "memory"
    );
    return ret;
}

static void sys_exit(int status)
{
    __asm__ __volatile__(
        "syscall"
        :
        : "a"((long)SYS_EXIT),
          "D"((long)status)
        : "rcx", "r11", "memory"
    );

    /* Unreachable trap in case syscall fails */
    for (;;) {
    }
}

/* Freestanding ELF entry point invoked directly by the Linux kernel */
void _start(void)
{
    const char message[] = "[FREESTANDING] Executed via _start entry point using raw Linux x86_64 syscalls!\n";
    unsigned long length = sizeof(message) - 1;

    sys_write(STDOUT_FILENO, message, length);
    sys_exit(0);
}
