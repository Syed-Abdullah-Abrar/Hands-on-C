	.file	"ex01_reloc_probe.c"
	.text
	.globl	ex01_eval_reloc_pc32            // -- Begin function ex01_eval_reloc_pc32
	.p2align	2
	.type	ex01_eval_reloc_pc32,@function
ex01_eval_reloc_pc32:                   // @ex01_eval_reloc_pc32
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end0:
	.size	ex01_eval_reloc_pc32, .Lfunc_end0-ex01_eval_reloc_pc32
                                        // -- End function
	.globl	ex01_clamp_u32                  // -- Begin function ex01_clamp_u32
	.p2align	2
	.type	ex01_clamp_u32,@function
ex01_clamp_u32:                         // @ex01_clamp_u32
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end1:
	.size	ex01_clamp_u32, .Lfunc_end1-ex01_clamp_u32
                                        // -- End function
	.globl	ex01_find_auxv_val              // -- Begin function ex01_find_auxv_val
	.p2align	2
	.type	ex01_find_auxv_val,@function
ex01_find_auxv_val:                     // @ex01_find_auxv_val
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end2:
	.size	ex01_find_auxv_val, .Lfunc_end2-ex01_find_auxv_val
                                        // -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
