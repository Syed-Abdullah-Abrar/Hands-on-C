	.attribute	4, 16
	.attribute	5, "rv64i2p1_m2p0_a2p1_f2p2_d2p2_c2p0_b1p0_v1p0_zic64b1p0_zicbom1p0_zicbop1p0_zicboz1p0_ziccamoa1p0_ziccif1p0_zicclsm1p0_ziccrse1p0_zicntr2p0_zicond1p0_zicsr2p0_zifencei2p0_zihintntl1p0_zihintpause2p0_zihpm2p0_zimop1p0_zmmul1p0_za64rs1p0_zaamo1p0_zalrsc1p0_zawrs1p0_zfa1p0_zfhmin1p0_zca1p0_zcb1p0_zcd1p0_zcmop1p0_zba1p0_zbb1p0_zbs1p0_zkt1p0_zvbb1p0_zve32f1p0_zve32x1p0_zve64d1p0_zve64f1p0_zve64x1p0_zvfhmin1p0_zvkb1p0_zvkt1p0_zvl128b1p0_zvl32b1p0_zvl64b1p0_supm1p0"
	.file	"telemetry.c"
	.text
	.globl	telemetry_pack                  # -- Begin function telemetry_pack
	.p2align	1
	.type	telemetry_pack,@function
telemetry_pack:                         # @telemetry_pack
# %bb.0:
	lui	a0, 1048332
	addi	a0, a0, -575
	ret
.Lfunc_end0:
	.size	telemetry_pack, .Lfunc_end0-telemetry_pack
                                        # -- End function
	.globl	telemetry_get_version           # -- Begin function telemetry_get_version
	.p2align	1
	.type	telemetry_get_version,@function
telemetry_get_version:                  # @telemetry_get_version
# %bb.0:
	li	a0, 0
	ret
.Lfunc_end1:
	.size	telemetry_get_version, .Lfunc_end1-telemetry_get_version
                                        # -- End function
	.globl	telemetry_get_flags             # -- Begin function telemetry_get_flags
	.p2align	1
	.type	telemetry_get_flags,@function
telemetry_get_flags:                    # @telemetry_get_flags
# %bb.0:
	li	a0, 0
	ret
.Lfunc_end2:
	.size	telemetry_get_flags, .Lfunc_end2-telemetry_get_flags
                                        # -- End function
	.globl	telemetry_get_length            # -- Begin function telemetry_get_length
	.p2align	1
	.type	telemetry_get_length,@function
telemetry_get_length:                   # @telemetry_get_length
# %bb.0:
	li	a0, 0
	ret
.Lfunc_end3:
	.size	telemetry_get_length, .Lfunc_end3-telemetry_get_length
                                        # -- End function
	.globl	telemetry_get_sequence          # -- Begin function telemetry_get_sequence
	.p2align	1
	.type	telemetry_get_sequence,@function
telemetry_get_sequence:                 # @telemetry_get_sequence
# %bb.0:
	li	a0, 0
	ret
.Lfunc_end4:
	.size	telemetry_get_sequence, .Lfunc_end4-telemetry_get_sequence
                                        # -- End function
	.globl	telemetry_unpack                # -- Begin function telemetry_unpack
	.p2align	1
	.type	telemetry_unpack,@function
telemetry_unpack:                       # @telemetry_unpack
# %bb.0:
	lui	a0, 1048332
	addi	a0, a0, -575
	ret
.Lfunc_end5:
	.size	telemetry_unpack, .Lfunc_end5-telemetry_unpack
                                        # -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
