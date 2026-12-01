	.file	"rift_endian.c"
	.text
	.globl	rift_store_u16_le               # -- Begin function rift_store_u16_le
	.p2align	4
	.type	rift_store_u16_le,@function
rift_store_u16_le:                      # @rift_store_u16_le
# %bb.0:
	movw	%si, (%rdi)
	retq
.Lfunc_end0:
	.size	rift_store_u16_le, .Lfunc_end0-rift_store_u16_le
                                        # -- End function
	.globl	rift_store_u32_le               # -- Begin function rift_store_u32_le
	.p2align	4
	.type	rift_store_u32_le,@function
rift_store_u32_le:                      # @rift_store_u32_le
# %bb.0:
	movl	%esi, (%rdi)
	retq
.Lfunc_end1:
	.size	rift_store_u32_le, .Lfunc_end1-rift_store_u32_le
                                        # -- End function
	.globl	rift_store_u64_le               # -- Begin function rift_store_u64_le
	.p2align	4
	.type	rift_store_u64_le,@function
rift_store_u64_le:                      # @rift_store_u64_le
# %bb.0:
	movq	%rsi, (%rdi)
	retq
.Lfunc_end2:
	.size	rift_store_u64_le, .Lfunc_end2-rift_store_u64_le
                                        # -- End function
	.globl	rift_load_u16_le                # -- Begin function rift_load_u16_le
	.p2align	4
	.type	rift_load_u16_le,@function
rift_load_u16_le:                       # @rift_load_u16_le
# %bb.0:
	movzwl	(%rdi), %eax
	retq
.Lfunc_end3:
	.size	rift_load_u16_le, .Lfunc_end3-rift_load_u16_le
                                        # -- End function
	.globl	rift_load_u32_le                # -- Begin function rift_load_u32_le
	.p2align	4
	.type	rift_load_u32_le,@function
rift_load_u32_le:                       # @rift_load_u32_le
# %bb.0:
	movl	(%rdi), %eax
	retq
.Lfunc_end4:
	.size	rift_load_u32_le, .Lfunc_end4-rift_load_u32_le
                                        # -- End function
	.globl	rift_load_u64_le                # -- Begin function rift_load_u64_le
	.p2align	4
	.type	rift_load_u64_le,@function
rift_load_u64_le:                       # @rift_load_u64_le
# %bb.0:
	movq	(%rdi), %rax
	retq
.Lfunc_end5:
	.size	rift_load_u64_le, .Lfunc_end5-rift_load_u64_le
                                        # -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
