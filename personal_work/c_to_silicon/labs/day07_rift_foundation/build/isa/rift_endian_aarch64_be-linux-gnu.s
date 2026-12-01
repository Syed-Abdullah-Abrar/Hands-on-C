	.file	"rift_endian.c"
	.text
	.globl	rift_store_u16_le               // -- Begin function rift_store_u16_le
	.p2align	2
	.type	rift_store_u16_le,@function
rift_store_u16_le:                      // @rift_store_u16_le
// %bb.0:
	rev	w8, w1
	lsr	w8, w8, #16
	strh	w8, [x0]
	ret
.Lfunc_end0:
	.size	rift_store_u16_le, .Lfunc_end0-rift_store_u16_le
                                        // -- End function
	.globl	rift_store_u32_le               // -- Begin function rift_store_u32_le
	.p2align	2
	.type	rift_store_u32_le,@function
rift_store_u32_le:                      // @rift_store_u32_le
// %bb.0:
	rev	w8, w1
	str	w8, [x0]
	ret
.Lfunc_end1:
	.size	rift_store_u32_le, .Lfunc_end1-rift_store_u32_le
                                        // -- End function
	.globl	rift_store_u64_le               // -- Begin function rift_store_u64_le
	.p2align	2
	.type	rift_store_u64_le,@function
rift_store_u64_le:                      // @rift_store_u64_le
// %bb.0:
	rev	x8, x1
	str	x8, [x0]
	ret
.Lfunc_end2:
	.size	rift_store_u64_le, .Lfunc_end2-rift_store_u64_le
                                        // -- End function
	.globl	rift_load_u16_le                // -- Begin function rift_load_u16_le
	.p2align	2
	.type	rift_load_u16_le,@function
rift_load_u16_le:                       // @rift_load_u16_le
// %bb.0:
	ldrh	w8, [x0]
	rev16	w0, w8
	ret
.Lfunc_end3:
	.size	rift_load_u16_le, .Lfunc_end3-rift_load_u16_le
                                        // -- End function
	.globl	rift_load_u32_le                // -- Begin function rift_load_u32_le
	.p2align	2
	.type	rift_load_u32_le,@function
rift_load_u32_le:                       // @rift_load_u32_le
// %bb.0:
	ldr	w8, [x0]
	rev	w0, w8
	ret
.Lfunc_end4:
	.size	rift_load_u32_le, .Lfunc_end4-rift_load_u32_le
                                        // -- End function
	.globl	rift_load_u64_le                // -- Begin function rift_load_u64_le
	.p2align	2
	.type	rift_load_u64_le,@function
rift_load_u64_le:                       // @rift_load_u64_le
// %bb.0:
	ldr	x8, [x0]
	rev	x0, x8
	ret
.Lfunc_end5:
	.size	rift_load_u64_le, .Lfunc_end5-rift_load_u64_le
                                        // -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
