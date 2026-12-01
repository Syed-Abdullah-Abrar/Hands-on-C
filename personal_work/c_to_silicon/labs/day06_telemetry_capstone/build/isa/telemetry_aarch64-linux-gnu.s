	.file	"telemetry.c"
	.text
	.globl	telemetry_pack                  // -- Begin function telemetry_pack
	.p2align	2
	.type	telemetry_pack,@function
telemetry_pack:                         // @telemetry_pack
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end0:
	.size	telemetry_pack, .Lfunc_end0-telemetry_pack
                                        // -- End function
	.globl	telemetry_get_version           // -- Begin function telemetry_get_version
	.p2align	2
	.type	telemetry_get_version,@function
telemetry_get_version:                  // @telemetry_get_version
// %bb.0:
	mov	w0, wzr
	ret
.Lfunc_end1:
	.size	telemetry_get_version, .Lfunc_end1-telemetry_get_version
                                        // -- End function
	.globl	telemetry_get_flags             // -- Begin function telemetry_get_flags
	.p2align	2
	.type	telemetry_get_flags,@function
telemetry_get_flags:                    // @telemetry_get_flags
// %bb.0:
	mov	w0, wzr
	ret
.Lfunc_end2:
	.size	telemetry_get_flags, .Lfunc_end2-telemetry_get_flags
                                        // -- End function
	.globl	telemetry_get_length            // -- Begin function telemetry_get_length
	.p2align	2
	.type	telemetry_get_length,@function
telemetry_get_length:                   // @telemetry_get_length
// %bb.0:
	mov	w0, wzr
	ret
.Lfunc_end3:
	.size	telemetry_get_length, .Lfunc_end3-telemetry_get_length
                                        // -- End function
	.globl	telemetry_get_sequence          // -- Begin function telemetry_get_sequence
	.p2align	2
	.type	telemetry_get_sequence,@function
telemetry_get_sequence:                 // @telemetry_get_sequence
// %bb.0:
	mov	w0, wzr
	ret
.Lfunc_end4:
	.size	telemetry_get_sequence, .Lfunc_end4-telemetry_get_sequence
                                        // -- End function
	.globl	telemetry_unpack                // -- Begin function telemetry_unpack
	.p2align	2
	.type	telemetry_unpack,@function
telemetry_unpack:                       // @telemetry_unpack
// %bb.0:
	mov	w0, #48577                      // =0xbdc1
	movk	w0, #65520, lsl #16
	ret
.Lfunc_end5:
	.size	telemetry_unpack, .Lfunc_end5-telemetry_unpack
                                        // -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
