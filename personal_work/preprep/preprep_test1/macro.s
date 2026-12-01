	.file	"test.c"
	.text
	.section	.rodata
.LC0:
	.string	"MAX_SIZE: %d\n"
.LC2:
	.string	"PI: %.5f\n"
.LC3:
	.string	"SQUARE(5): %d\n"
.LC4:
	.string	"ADD(10, 20): %d\n"
.LC5:
	.string	"Hello"
.LC6:
	.string	"Stringification: %s\n"
.LC7:
	.string	"Token pasting: %d\n"
.LC8:
	.string	"Debug mode enabled"
	.text
	.globl	main
	.type	main, @function
main:
.LFB0:
	.cfi_startproc
	endbr64
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	leaq	.LC0(%rip), %rax
	movl	$100, %esi
	movq	%rax, %rdi
	movl	$0, %eax
	call	printf@PLT
	movq	.LC1(%rip), %rax
	leaq	.LC2(%rip), %rdx
	movq	%rax, %xmm0
	movq	%rdx, %rdi
	movl	$1, %eax
	call	printf@PLT
	leaq	.LC3(%rip), %rax
	movl	$25, %esi
	movq	%rax, %rdi
	movl	$0, %eax
	call	printf@PLT
	leaq	.LC4(%rip), %rax
	movl	$30, %esi
	movq	%rax, %rdi
	movl	$0, %eax
	call	printf@PLT
	leaq	.LC5(%rip), %rdx
	leaq	.LC6(%rip), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	movl	$0, %eax
	call	printf@PLT
	movl	$42, -4(%rbp)
	movl	-4(%rbp), %eax
	leaq	.LC7(%rip), %rdx
	movl	%eax, %esi
	movq	%rdx, %rdi
	movl	$0, %eax
	call	printf@PLT
	leaq	.LC8(%rip), %rax
	movq	%rax, %rdi
	call	puts@PLT
	movl	$0, %eax
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE0:
	.size	main, .-main
	.section	.rodata
	.align 8
.LC1:
	.long	-266631570
	.long	1074340345
	.ident	"GCC: (Ubuntu 15.2.0-16ubuntu1) 15.2.0"
	.section	.note.GNU-stack,"",@progbits
	.section	.note.gnu.property,"a"
	.align 8
	.long	1f - 0f
	.long	4f - 1f
	.long	5
0:
	.string	"GNU"
1:
	.align 8
	.long	0xc0000002
	.long	3f - 2f
2:
	.long	0x3
3:
	.align 8
4:
