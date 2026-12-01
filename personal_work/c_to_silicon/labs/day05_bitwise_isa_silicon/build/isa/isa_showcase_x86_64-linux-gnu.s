	.file	"isa_showcase.c"
	.text
	.globl	bitfield_pack                   # -- Begin function bitfield_pack
	.p2align	4
	.type	bitfield_pack,@function
bitfield_pack:                          # @bitfield_pack
# %bb.0:
                                        # kill: def $esi killed $esi def $rsi
                                        # kill: def $edi killed $edi def $rdi
	shll	$29, %edi
	andl	$31, %esi
	shll	$24, %esi
	leal	(%rsi,%rdi), %eax
	retq
.Lfunc_end0:
	.size	bitfield_pack, .Lfunc_end0-bitfield_pack
                                        # -- End function
	.globl	clear_lowest_one                # -- Begin function clear_lowest_one
	.p2align	4
	.type	clear_lowest_one,@function
clear_lowest_one:                       # @clear_lowest_one
# %bb.0:
                                        # kill: def $edi killed $edi def $rdi
	leal	-1(%rdi), %eax
	andl	%edi, %eax
	retq
.Lfunc_end1:
	.size	clear_lowest_one, .Lfunc_end1-clear_lowest_one
                                        # -- End function
	.globl	isolate_lowest_one              # -- Begin function isolate_lowest_one
	.p2align	4
	.type	isolate_lowest_one,@function
isolate_lowest_one:                     # @isolate_lowest_one
# %bb.0:
	movl	%edi, %eax
	negl	%eax
	andl	%edi, %eax
	retq
.Lfunc_end2:
	.size	isolate_lowest_one, .Lfunc_end2-isolate_lowest_one
                                        # -- End function
	.globl	and_not_mask                    # -- Begin function and_not_mask
	.p2align	4
	.type	and_not_mask,@function
and_not_mask:                           # @and_not_mask
# %bb.0:
	movl	%edi, %eax
	notl	%eax
	andl	%esi, %eax
	retq
.Lfunc_end3:
	.size	and_not_mask, .Lfunc_end3-and_not_mask
                                        # -- End function
	.globl	rotate_right32                  # -- Begin function rotate_right32
	.p2align	4
	.type	rotate_right32,@function
rotate_right32:                         # @rotate_right32
# %bb.0:
	movl	%esi, %ecx
	movl	%edi, %eax
                                        # kill: def $cl killed $cl killed $ecx
	rorl	%cl, %eax
	retq
.Lfunc_end4:
	.size	rotate_right32, .Lfunc_end4-rotate_right32
                                        # -- End function
	.globl	load_be32_bytes                 # -- Begin function load_be32_bytes
	.p2align	4
	.type	load_be32_bytes,@function
load_be32_bytes:                        # @load_be32_bytes
# %bb.0:
	movl	(%rdi), %eax
	bswapl	%eax
	retq
.Lfunc_end5:
	.size	load_be32_bytes, .Lfunc_end5-load_be32_bytes
                                        # -- End function
	.globl	kernighan_popcount32            # -- Begin function kernighan_popcount32
	.p2align	4
	.type	kernighan_popcount32,@function
kernighan_popcount32:                   # @kernighan_popcount32
# %bb.0:
                                        # kill: def $edi killed $edi def $rdi
	xorl	%eax, %eax
	testl	%edi, %edi
	je	.LBB6_2
	.p2align	4
.LBB6_1:                                # =>This Inner Loop Header: Depth=1
	leal	-1(%rdi), %ecx
	incl	%eax
	andl	%edi, %ecx
	movl	%ecx, %edi
	jne	.LBB6_1
.LBB6_2:
	retq
.Lfunc_end6:
	.size	kernighan_popcount32, .Lfunc_end6-kernighan_popcount32
                                        # -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
