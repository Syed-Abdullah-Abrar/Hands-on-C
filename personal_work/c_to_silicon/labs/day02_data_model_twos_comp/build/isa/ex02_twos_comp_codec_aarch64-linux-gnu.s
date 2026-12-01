	.file	"ex02_twos_comp_codec.c"
	.text
	.globl	ex02_bswap32                    // -- Begin function ex02_bswap32
	.p2align	2
	.type	ex02_bswap32,@function
ex02_bswap32:                           // @ex02_bswap32
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end0:
	.size	ex02_bswap32, .Lfunc_end0-ex02_bswap32
                                        // -- End function
	.globl	ex02_safe_abs_i32               // -- Begin function ex02_safe_abs_i32
	.p2align	2
	.type	ex02_safe_abs_i32,@function
ex02_safe_abs_i32:                      // @ex02_safe_abs_i32
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end1:
	.size	ex02_safe_abs_i32, .Lfunc_end1-ex02_safe_abs_i32
                                        // -- End function
	.globl	ex02_add_i32_checked            // -- Begin function ex02_add_i32_checked
	.p2align	2
	.type	ex02_add_i32_checked,@function
ex02_add_i32_checked:                   // @ex02_add_i32_checked
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end2:
	.size	ex02_add_i32_checked, .Lfunc_end2-ex02_add_i32_checked
                                        // -- End function
	.globl	ex02_itob                       // -- Begin function ex02_itob
	.p2align	2
	.type	ex02_itob,@function
ex02_itob:                              // @ex02_itob
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end3:
	.size	ex02_itob, .Lfunc_end3-ex02_itob
                                        // -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
