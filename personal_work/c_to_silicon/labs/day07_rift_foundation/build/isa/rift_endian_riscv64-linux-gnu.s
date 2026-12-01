	.attribute	4, 16
	.attribute	5, "rv64i2p1_m2p0_a2p1_f2p2_d2p2_c2p0_b1p0_v1p0_zic64b1p0_zicbom1p0_zicbop1p0_zicboz1p0_ziccamoa1p0_ziccif1p0_zicclsm1p0_ziccrse1p0_zicntr2p0_zicond1p0_zicsr2p0_zifencei2p0_zihintntl1p0_zihintpause2p0_zihpm2p0_zimop1p0_zmmul1p0_za64rs1p0_zaamo1p0_zalrsc1p0_zawrs1p0_zfa1p0_zfhmin1p0_zca1p0_zcb1p0_zcd1p0_zcmop1p0_zba1p0_zbb1p0_zbs1p0_zkt1p0_zvbb1p0_zve32f1p0_zve32x1p0_zve64d1p0_zve64f1p0_zve64x1p0_zvfhmin1p0_zvkb1p0_zvkt1p0_zvl128b1p0_zvl32b1p0_zvl64b1p0_supm1p0"
	.file	"rift_endian.c"
	.text
	.globl	rift_store_u16_le               # -- Begin function rift_store_u16_le
	.p2align	1
	.type	rift_store_u16_le,@function
rift_store_u16_le:                      # @rift_store_u16_le
# %bb.0:
	srli	a2, a1, 8
	sb	a1, 0(a0)
	sb	a2, 1(a0)
	ret
.Lfunc_end0:
	.size	rift_store_u16_le, .Lfunc_end0-rift_store_u16_le
                                        # -- End function
	.globl	rift_store_u32_le               # -- Begin function rift_store_u32_le
	.p2align	1
	.type	rift_store_u32_le,@function
rift_store_u32_le:                      # @rift_store_u32_le
# %bb.0:
	srli	a2, a1, 8
	srli	a3, a1, 16
	srli	a4, a1, 24
	sb	a1, 0(a0)
	sb	a2, 1(a0)
	sb	a3, 2(a0)
	sb	a4, 3(a0)
	ret
.Lfunc_end1:
	.size	rift_store_u32_le, .Lfunc_end1-rift_store_u32_le
                                        # -- End function
	.globl	rift_store_u64_le               # -- Begin function rift_store_u64_le
	.p2align	1
	.type	rift_store_u64_le,@function
rift_store_u64_le:                      # @rift_store_u64_le
# %bb.0:
	srli	a2, a1, 8
	srli	a3, a1, 16
	srli	a4, a1, 24
	srli	a6, a1, 32
	srli	a5, a1, 40
	sb	a1, 0(a0)
	sb	a2, 1(a0)
	sb	a3, 2(a0)
	sb	a4, 3(a0)
	srli	a2, a1, 48
	srli	a1, a1, 56
	sb	a6, 4(a0)
	sb	a5, 5(a0)
	sb	a2, 6(a0)
	sb	a1, 7(a0)
	ret
.Lfunc_end2:
	.size	rift_store_u64_le, .Lfunc_end2-rift_store_u64_le
                                        # -- End function
	.globl	rift_load_u16_le                # -- Begin function rift_load_u16_le
	.p2align	1
	.type	rift_load_u16_le,@function
rift_load_u16_le:                       # @rift_load_u16_le
# %bb.0:
	lbu	a1, 1(a0)
	lbu	a0, 0(a0)
	slli	a1, a1, 8
	or	a0, a0, a1
	zext.h	a0, a0
	ret
.Lfunc_end3:
	.size	rift_load_u16_le, .Lfunc_end3-rift_load_u16_le
                                        # -- End function
	.globl	rift_load_u32_le                # -- Begin function rift_load_u32_le
	.p2align	1
	.type	rift_load_u32_le,@function
rift_load_u32_le:                       # @rift_load_u32_le
# %bb.0:
	lbu	a1, 1(a0)
	lbu	a2, 0(a0)
	lbu	a3, 2(a0)
	lbu	a0, 3(a0)
	slli	a1, a1, 8
	or	a1, a1, a2
	slli	a3, a3, 16
	slliw	a0, a0, 24
	or	a0, a0, a3
	or	a0, a0, a1
	ret
.Lfunc_end4:
	.size	rift_load_u32_le, .Lfunc_end4-rift_load_u32_le
                                        # -- End function
	.globl	rift_load_u64_le                # -- Begin function rift_load_u64_le
	.p2align	1
	.type	rift_load_u64_le,@function
rift_load_u64_le:                       # @rift_load_u64_le
# %bb.0:
	lbu	a1, 1(a0)
	lbu	a2, 2(a0)
	lbu	a3, 3(a0)
	lbu	a4, 0(a0)
	slli	a1, a1, 8
	slli	a2, a2, 16
	slli	a3, a3, 24
	or	a1, a1, a4
	or	a2, a2, a3
	lbu	a3, 4(a0)
	lbu	a4, 5(a0)
	lbu	a5, 6(a0)
	lbu	a0, 7(a0)
	slli	a3, a3, 32
	slli	a4, a4, 40
	or	a3, a3, a4
	or	a1, a1, a2
	slli	a5, a5, 48
	or	a3, a3, a5
	or	a1, a1, a3
	slli	a0, a0, 56
	or	a0, a0, a1
	ret
.Lfunc_end5:
	.size	rift_load_u64_le, .Lfunc_end5-rift_load_u64_le
                                        # -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
