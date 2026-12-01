	.file	"isa_showcase.c"
	.text
	.globl	bitfield_pack                   // -- Begin function bitfield_pack
	.p2align	2
	.type	bitfield_pack,@function
bitfield_pack:                          // @bitfield_pack
// %bb.0:
	lsl	w0, w0, #29
	bfi	w0, w1, #24, #5
	ret
.Lfunc_end0:
	.size	bitfield_pack, .Lfunc_end0-bitfield_pack
                                        // -- End function
	.globl	clear_lowest_one                // -- Begin function clear_lowest_one
	.p2align	2
	.type	clear_lowest_one,@function
clear_lowest_one:                       // @clear_lowest_one
// %bb.0:
	sub	w8, w0, #1
	and	w0, w8, w0
	ret
.Lfunc_end1:
	.size	clear_lowest_one, .Lfunc_end1-clear_lowest_one
                                        // -- End function
	.globl	isolate_lowest_one              // -- Begin function isolate_lowest_one
	.p2align	2
	.type	isolate_lowest_one,@function
isolate_lowest_one:                     // @isolate_lowest_one
// %bb.0:
	neg	w8, w0
	and	w0, w0, w8
	ret
.Lfunc_end2:
	.size	isolate_lowest_one, .Lfunc_end2-isolate_lowest_one
                                        // -- End function
	.globl	and_not_mask                    // -- Begin function and_not_mask
	.p2align	2
	.type	and_not_mask,@function
and_not_mask:                           // @and_not_mask
// %bb.0:
	bic	w0, w1, w0
	ret
.Lfunc_end3:
	.size	and_not_mask, .Lfunc_end3-and_not_mask
                                        // -- End function
	.globl	rotate_right32                  // -- Begin function rotate_right32
	.p2align	2
	.type	rotate_right32,@function
rotate_right32:                         // @rotate_right32
// %bb.0:
	ror	w0, w0, w1
	ret
.Lfunc_end4:
	.size	rotate_right32, .Lfunc_end4-rotate_right32
                                        // -- End function
	.globl	load_be32_bytes                 // -- Begin function load_be32_bytes
	.p2align	2
	.type	load_be32_bytes,@function
load_be32_bytes:                        // @load_be32_bytes
// %bb.0:
	ldr	w8, [x0]
	rev	w0, w8
	ret
.Lfunc_end5:
	.size	load_be32_bytes, .Lfunc_end5-load_be32_bytes
                                        // -- End function
	.globl	kernighan_popcount32            // -- Begin function kernighan_popcount32
	.p2align	2
	.type	kernighan_popcount32,@function
kernighan_popcount32:                   // @kernighan_popcount32
// %bb.0:
	fmov	s0, w0
	cnt	v0.8b, v0.8b
	addv	b0, v0.8b
	fmov	w0, s0
	ret
.Lfunc_end6:
	.size	kernighan_popcount32, .Lfunc_end6-kernighan_popcount32
                                        // -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
