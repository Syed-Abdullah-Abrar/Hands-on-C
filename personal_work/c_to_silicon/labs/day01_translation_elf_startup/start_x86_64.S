/*
 * start_x86_64.S — Minimal System V AMD64 Linux Process Entry Point (_start)
 *
 * Reference: System V Application Binary Interface — AMD64 Supplement §3.4.1
 *
 * Initial Stack State on Entry from `execve(2)`:
 *   0(%rsp)               : argc (64-bit unsigned integer)
 *   8(%rsp) ..            : argv[0] .. argv[argc - 1]
 *   8 + 8*argc(%rsp)      : NULL (0)
 *   ...                   : envp[0] .. envp[k - 1], NULL (0)
 *   ...                   : Elf64_auxv_t auxv[] terminated by AT_NULL (0)
 */

    .text
    .globl _start
    .type _start, @function
_start:
    endbr64
    xorl    %ebp, %ebp          /* ABI §3.4.1: mark deepest stack frame (%rbp = 0) */
    movq    %rsp, %rdi          /* Arg 1 (%rdi) = pointer to kernel's initial %rsp */
    andq    $-16, %rsp          /* Guarantee 16-byte stack alignment before `call` */
    call    nolibc_entry        /* Pushes 8B ret addr -> %rsp % 16 == 8 inside C!  */
    ud2                         /* Trap if nolibc_entry ever returns */
    .size _start, .-_start

    .section .note.GNU-stack,"",@progbits
