	.attribute	4, 16
	.attribute	5, "rv64i2p1_m2p0_a2p1_f2p2_d2p2_c2p0_b1p0_v1p0_zic64b1p0_zicbom1p0_zicbop1p0_zicboz1p0_ziccamoa1p0_ziccif1p0_zicclsm1p0_ziccrse1p0_zicntr2p0_zicond1p0_zicsr2p0_zifencei2p0_zihintntl1p0_zihintpause2p0_zihpm2p0_zimop1p0_zmmul1p0_za64rs1p0_zaamo1p0_zalrsc1p0_zawrs1p0_zfa1p0_zfhmin1p0_zca1p0_zcb1p0_zcd1p0_zcmop1p0_zba1p0_zbb1p0_zbs1p0_zkt1p0_zvbb1p0_zve32f1p0_zve32x1p0_zve64d1p0_zve64f1p0_zve64x1p0_zvfhmin1p0_zvkb1p0_zvkt1p0_zvl128b1p0_zvl32b1p0_zvl64b1p0_supm1p0"
	.file	"isa_showcase.c"
	.text
	.globl	bitfield_pack                   # -- Begin function bitfield_pack
	.p2align	1
	.type	bitfield_pack,@function
bitfield_pack:                          # @bitfield_pack
# %bb.0:
	slliw	a0, a0, 29
	slli	a1, a1, 59
	srli	a1, a1, 35
	or	a0, a0, a1
	ret
.Lfunc_end0:
	.size	bitfield_pack, .Lfunc_end0-bitfield_pack
                                        # -- End function
	.globl	clear_lowest_one                # -- Begin function clear_lowest_one
	.p2align	1
	.type	clear_lowest_one,@function
clear_lowest_one:                       # @clear_lowest_one
# %bb.0:
	addiw	a1, a0, -1
	and	a0, a0, a1
	ret
.Lfunc_end1:
	.size	clear_lowest_one, .Lfunc_end1-clear_lowest_one
                                        # -- End function
	.globl	isolate_lowest_one              # -- Begin function isolate_lowest_one
	.p2align	1
	.type	isolate_lowest_one,@function
isolate_lowest_one:                     # @isolate_lowest_one
# %bb.0:
	negw	a1, a0
	and	a0, a0, a1
	ret
.Lfunc_end2:
	.size	isolate_lowest_one, .Lfunc_end2-isolate_lowest_one
                                        # -- End function
	.globl	and_not_mask                    # -- Begin function and_not_mask
	.p2align	1
	.type	and_not_mask,@function
and_not_mask:                           # @and_not_mask
# %bb.0:
	andn	a0, a1, a0
	ret
.Lfunc_end3:
	.size	and_not_mask, .Lfunc_end3-and_not_mask
                                        # -- End function
	.globl	rotate_right32                  # -- Begin function rotate_right32
	.p2align	1
	.type	rotate_right32,@function
rotate_right32:                         # @rotate_right32
# %bb.0:
	rorw	a0, a0, a1
	ret
.Lfunc_end4:
	.size	rotate_right32, .Lfunc_end4-rotate_right32
                                        # -- End function
	.globl	load_be32_bytes                 # -- Begin function load_be32_bytes
	.p2align	1
	.type	load_be32_bytes,@function
load_be32_bytes:                        # @load_be32_bytes
# %bb.0:
	lbu	a1, 0(a0)
	lbu	a2, 1(a0)
	lbu	a3, 2(a0)
	lbu	a0, 3(a0)
	slliw	a1, a1, 24
	slli	a2, a2, 16
	or	a1, a1, a2
	slli	a3, a3, 8
	or	a0, a0, a3
	or	a0, a0, a1
	ret
.Lfunc_end5:
	.size	load_be32_bytes, .Lfunc_end5-load_be32_bytes
                                        # -- End function
	.globl	kernighan_popcount32            # -- Begin function kernighan_popcount32
	.p2align	1
	.type	kernighan_popcount32,@function
kernighan_popcount32:                   # @kernighan_popcount32
# %bb.0:
	cpopw	a0, a0
	ret
.Lfunc_end6:
	.size	kernighan_popcount32, .Lfunc_end6-kernighan_popcount32
                                        # -- End function
	.ident	"Ubuntu clang version 21.1.8 (6ubuntu1)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
