/*
 * target.c - Comprehensive ELF symbol & binary analysis target.
 *
 * Demonstrates:
 * - .data segment: Initialized global/static variables (nm: D/d)
 * - .bss segment: Uninitialized global/static variables (nm: B/b)
 * - .rodata segment: Read-only string constants and literals (readelf: Alloc)
 * - .text segment: Executable machine code for global (T) and local (t) functions
 * - Linux kernel system calls via write() and heap operations via malloc()
 *
 * Strict C99 compliance: -std=c99 -Wall -Wextra -Werror -pedantic
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Global initialized variables -> .data segment (nm symbol: 'D') */
int g_initialized_counter = 42;
char g_system_signature[32] = "IIT_GATE_CSE_2027";

/* Global uninitialized variables -> .bss segment (nm symbol: 'B') */
int g_uninitialized_buffer[1024];

/* Read-only constant data -> .rodata segment (nm symbol: 'R' or 'r') */
const char g_rodata_constant[] = "SYSTEM_V_AMD64_ELF_VERIFIED";

/* Global function prototype for -Wmissing-prototypes */
int compute_checksum(const char *buf, size_t len);

/* Static local helper -> .text segment with local linkage (nm symbol: 't') */
static int helper_transform(int x)
{
    return (x * 31) ^ 0x5A5A;
}

/* Global function -> .text segment with external linkage (nm symbol: 'T') */
int compute_checksum(const char *buf, size_t len)
{
    int hash = 1337;
    for (size_t i = 0; i < len; ++i) {
        hash = helper_transform(hash) + (int)((unsigned char)buf[i]);
    }
    return hash;
}

int main(void)
{
    const char banner[] = "[BinaryAnalysis] Running target binary inspection...\n";

    /* Raw POSIX write syscall to stdout (file descriptor 1) for strace interception */
    ssize_t bytes_written = write(STDOUT_FILENO, banner, sizeof(banner) - 1);
    if (bytes_written < 0) {
        return 1;
    }

    /* Initialize and read BSS data */
    g_uninitialized_buffer[0] = g_initialized_counter + 10;
    g_uninitialized_buffer[1023] = helper_transform(g_initialized_counter);

    /* Allocate dynamic memory to invoke brk/mmap syscalls */
    char *dynamic_buf = (char *)malloc(256);
    if (dynamic_buf == NULL) {
        return 1;
    }

    snprintf(dynamic_buf, 256, "Signature: %s | Constant: %s",
             g_system_signature, g_rodata_constant);

    int csum = compute_checksum(dynamic_buf, strlen(dynamic_buf));
    printf("[BinaryAnalysis] Computed Checksum: 0x%08X\n", csum);

    free(dynamic_buf);
    return 0;
}
