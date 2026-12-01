/*
 * ref_nolibc_linux.c — Freestanding Ring-3 Linux Stack & Auxv Inspector
 *
 * Executes with ZERO glibc linked (`ld -nostdlib`).
 * Reads `argc`, `argv[0]`, `envp` count, and kernel `AT_PAGESZ` directly from
 * the initial stack pointer passed by `start_x86_64.S`, then invokes raw
 * Linux x86-64 `write(2)` and `exit(2)` syscalls.
 */

#include <stddef.h>
#include <stdint.h>

#define LINUX_SYS_WRITE 1L
#define LINUX_SYS_EXIT  60L
#define FD_STDOUT       1
#define ELF_AT_NULL     0UL
#define ELF_AT_PAGESZ   6UL

void nolibc_entry(const uint64_t *initial_sp);

static long raw_sys_write(int fd, const char *buf, size_t len)
{
    long ret;
    __asm__ __volatile__(
        "syscall"
        : "=a"(ret)
        : "a"(LINUX_SYS_WRITE), "D"((long)fd), "S"(buf), "d"(len)
        : "rcx", "r11", "memory"
    );
    return ret;
}

static void raw_sys_exit(int code)
{
    __asm__ __volatile__(
        "syscall"
        :
        : "a"(LINUX_SYS_EXIT), "D"((long)code)
        : "rcx", "r11", "memory"
    );
    for (;;) {
    }
}

static size_t cstr_len(const char *s)
{
    size_t n = 0U;
    while (s[n] != '\0') {
        n++;
    }
    return n;
}

static void write_str(const char *s)
{
    (void)raw_sys_write(FD_STDOUT, s, cstr_len(s));
}

static void write_u64_dec(uint64_t val)
{
    char buf[24];
    size_t i = 0U;

    if (val == 0U) {
        buf[i++] = '0';
    } else {
        while (val > 0U) {
            buf[i++] = (char)('0' + (val % 10U));
            val /= 10U;
        }
    }
    while (i > 0U) {
        i--;
        (void)raw_sys_write(FD_STDOUT, &buf[i], 1U);
    }
}

void nolibc_entry(const uint64_t *initial_sp)
{
    uint64_t argc = initial_sp[0];
    const char *const *argv = (const char *const *)(const void *)&initial_sp[1];
    const uint64_t *cursor = &initial_sp[1U + argc + 1U]; /* Skip argv + NULL */
    uint64_t env_count = 0U;
    uint64_t page_size = 0U;

    while (*cursor != 0U) {
        env_count++;
        cursor++;
    }
    cursor++; /* Step past envp terminating NULL to Elf64_auxv_t[] */

    while (cursor[0] != ELF_AT_NULL) {
        if (cursor[0] == ELF_AT_PAGESZ) {
            page_size = cursor[1];
        }
        cursor += 2;
    }

    write_str("[NOLIBC] argc=");
    write_u64_dec(argc);
    write_str(" envc=");
    write_u64_dec(env_count);
    write_str(" AT_PAGESZ=");
    write_u64_dec(page_size);
    if (argc > 0U && argv[0] != NULL) {
        write_str(" argv0=");
        write_str(argv[0]);
    }
    write_str("\n");

    raw_sys_exit((page_size == 4096U) ? 0 : 1);
}
