	.file	"pipeline.c"
	.text
	.p2align 4
	.globl	sum_squares
	.type	sum_squares, @function
sum_squares:
.LFB13:
	.cfi_startproc
	endbr64
	testl	%edi, %edi
	jle	.L4
	addl	$1, %edi
	movl	$1, %eax
	xorl	%edx, %edx
	.p2align 4
	.p2align 4
	.p2align 3
.L3:
	movl	%eax, %ecx
	imull	%eax, %ecx
	addl	$1, %eax
	addl	%ecx, %edx
	cmpl	%edi, %eax
	jne	.L3
	movl	%edx, %eax
	ret
	.p2align 4,,10
	.p2align 3
.L4:
	xorl	%edx, %edx
	movl	%edx, %eax
	ret
	.cfi_endproc
.LFE13:
	.size	sum_squares, .-sum_squares
	.p2align 4
	.globl	dead_code_elimination
	.type	dead_code_elimination, @function
dead_code_elimination:
.LFB14:
	.cfi_startproc
	endbr64
	leal	(%rdi,%rdi), %eax
	ret
	.cfi_endproc
.LFE14:
	.size	dead_code_elimination, .-dead_code_elimination
	.p2align 4
	.globl	constant_folding
	.type	constant_folding, @function
constant_folding:
.LFB15:
	.cfi_startproc
	endbr64
	movl	$720, %eax
	ret
	.cfi_endproc
.LFE15:
	.size	constant_folding, .-constant_folding
	.section	.rodata.str1.1,"aMS",@progbits,1
.LC0:
	.string	"PIPELINE_DEMO"
.LC1:
	.string	"Module: %s\n"
.LC2:
	.string	"Capacity: %d\n"
.LC3:
	.string	"Sum of squares (1..%d) = %d\n"
.LC4:
	.string	"Constant folded value = %d\n"
	.section	.rodata.str1.8,"aMS",@progbits,1
	.align 8
.LC5:
	.string	"Dead code elimination test = %d\n"
	.section	.text.startup,"ax",@progbits
	.p2align 4
	.globl	main
	.type	main, @function
main:
.LFB16:
	.cfi_startproc
	endbr64
	subq	$8, %rsp
	.cfi_def_cfa_offset 16
	leaq	.LC0(%rip), %rdx
	leaq	.LC1(%rip), %rsi
	xorl	%eax, %eax
	movl	$2, %edi
	call	__printf_chk@PLT
	movl	$64, %edx
	leaq	.LC2(%rip), %rsi
	xorl	%eax, %eax
	movl	$2, %edi
	call	__printf_chk@PLT
	movl	$385, %ecx
	movl	$10, %edx
	xorl	%eax, %eax
	leaq	.LC3(%rip), %rsi
	movl	$2, %edi
	call	__printf_chk@PLT
	movl	$720, %edx
	leaq	.LC4(%rip), %rsi
	xorl	%eax, %eax
	movl	$2, %edi
	call	__printf_chk@PLT
	movl	$42, %edx
	leaq	.LC5(%rip), %rsi
	xorl	%eax, %eax
	movl	$2, %edi
	call	__printf_chk@PLT
	xorl	%eax, %eax
	addq	$8, %rsp
	.cfi_def_cfa_offset 8
	ret
	.cfi_endproc
.LFE16:
	.size	main, .-main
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
