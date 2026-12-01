	.attribute	4, 16
	.attribute	5, "rv64i2p1_m2p0_a2p1_f2p2_d2p2_c2p0_b1p0_v1p0_zic64b1p0_zicbom1p0_zicbop1p0_zicboz1p0_ziccamoa1p0_ziccif1p0_zicclsm1p0_ziccrse1p0_zicntr2p0_zicond1p0_zicsr2p0_zifencei2p0_zihintntl1p0_zihintpause2p0_zihpm2p0_zimop1p0_zmmul1p0_za64rs1p0_zaamo1p0_zalrsc1p0_zawrs1p0_zfa1p0_zfhmin1p0_zca1p0_zcb1p0_zcd1p0_zcmop1p0_zba1p0_zbb1p0_zbs1p0_zkt1p0_zvbb1p0_zve32f1p0_zve32x1p0_zve64d1p0_zve64f1p0_zve64x1p0_zvfhmin1p0_zvkb1p0_zvkt1p0_zvl128b1p0_zvl32b1p0_zvl64b1p0_supm1p0"
	.file	"ex01_reloc_probe.c"
	.text
	.globl	ex01_eval_reloc_pc32            # -- Begin function ex01_eval_reloc_pc32
	.p2align	1
	.type	ex01_eval_reloc_pc32,@function
ex01_eval_reloc_pc32:                   # @ex01_eval_reloc_pc32
# %bb.0:
	lui	a0, 1048332
	addi	a0, a0, -575
	ret
.Lfunc_end0:
	.size	ex01_eval_reloc_pc32, .Lfunc_end0-ex01_eval_reloc_pc32
                                        # -- End function
	.globl	ex01_clamp_u32                  # -- Begin function ex01_clamp_u32
	.p2align	1
	.type	ex01_clamp_u32,@function
ex01_clamp_u32:                         # @ex01_clamp_u32
# %bb.0:
	lui	a0, 1048332
	addi	a0, a0, -575
	ret
.Lfunc_end1:
	.size	ex01_clamp_u32, .Lfunc_end1-ex01_clamp_u32
                                        # -- End function
	.globl	ex01_find_auxv_val              # -- Begin function ex01_find_auxv_val
	.p2align	1
	.type	ex01_find_auxv_val,@function
ex01_find_auxv_val:                     # @ex01_find_auxv_val
# %bb.0:
	lui	a0, 1048332
	addi	a0, a0, -575
	ret
.Lfunc_end2:
	.size	ex01_find_auxv_val, .Lfunc_end2-ex01_find_auxv_val
                                        # -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
