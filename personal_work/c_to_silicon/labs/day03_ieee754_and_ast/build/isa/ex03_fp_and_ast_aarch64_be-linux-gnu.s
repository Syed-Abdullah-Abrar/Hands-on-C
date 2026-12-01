	.file	"ex03_fp_and_ast.c"
	.text
	.globl	ex03_float_to_bits              // -- Begin function ex03_float_to_bits
	.p2align	2
	.type	ex03_float_to_bits,@function
ex03_float_to_bits:                     // @ex03_float_to_bits
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end0:
	.size	ex03_float_to_bits, .Lfunc_end0-ex03_float_to_bits
                                        // -- End function
	.globl	ex03_fp32_classify_bits         // -- Begin function ex03_fp32_classify_bits
	.p2align	2
	.type	ex03_fp32_classify_bits,@function
ex03_fp32_classify_bits:                // @ex03_fp32_classify_bits
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end1:
	.size	ex03_fp32_classify_bits, .Lfunc_end1-ex03_fp32_classify_bits
                                        // -- End function
	.globl	ex03_fp32_ulp_distance          // -- Begin function ex03_fp32_ulp_distance
	.p2align	2
	.type	ex03_fp32_ulp_distance,@function
ex03_fp32_ulp_distance:                 // @ex03_fp32_ulp_distance
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end2:
	.size	ex03_fp32_ulp_distance, .Lfunc_end2-ex03_fp32_ulp_distance
                                        // -- End function
	.globl	ex03_eval_mask_eq_zero          // -- Begin function ex03_eval_mask_eq_zero
	.p2align	2
	.type	ex03_eval_mask_eq_zero,@function
ex03_eval_mask_eq_zero:                 // @ex03_eval_mask_eq_zero
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end3:
	.size	ex03_eval_mask_eq_zero, .Lfunc_end3-ex03_eval_mask_eq_zero
                                        // -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
