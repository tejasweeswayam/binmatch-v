	.file	"sw_baseline.c"
	.option nopic
	.attribute arch, "rv64i2p1_m2p0_a2p1_f2p2_d2p2_c2p0_zicsr2p0"
	.attribute unaligned_access, 0
	.attribute stack_align, 16
	.text
	.align	1
	.globl	hamming_naive
	.type	hamming_naive, @function
hamming_naive:
	xor	a5,a0,a1
	beq	a0,a1,.L4
	li	a0,0
.L3:
	andi	a4,a5,1
	add	a0,a0,a4
	srli	a5,a5,1
	bne	a5,zero,.L3
	ret
.L4:
	li	a0,0
	ret
	.size	hamming_naive, .-hamming_naive
	.align	1
	.globl	hamming_swar
	.type	hamming_swar, @function
hamming_swar:
	xor	a0,a0,a1
	srli	a4,a0,1
	li	a5,89477120
	addi	a5,a5,1365
	slli	a5,a5,12
	addi	a5,a5,1365
	slli	a5,a5,12
	addi	a5,a5,1365
	slli	a5,a5,12
	addi	a5,a5,1365
	and	a5,a4,a5
	sub	a0,a0,a5
	li	a5,53686272
	addi	a5,a5,819
	slli	a5,a5,12
	addi	a5,a5,819
	slli	a5,a5,12
	addi	a5,a5,819
	slli	a5,a5,12
	addi	a5,a5,819
	and	a4,a0,a5
	srli	a0,a0,2
	and	a0,a0,a5
	add	a5,a4,a0
	srli	a0,a5,4
	add	a0,a0,a5
	li	a5,15790080
	addi	a5,a5,241
	slli	a5,a5,12
	addi	a5,a5,-241
	slli	a5,a5,12
	addi	a5,a5,241
	slli	a5,a5,12
	addi	a5,a5,-241
	and	a0,a0,a5
	li	a5,16842752
	addi	a5,a5,257
	slli	a5,a5,16
	addi	a5,a5,257
	slli	a5,a5,16
	addi	a5,a5,257
	mul	a0,a0,a5
	srli	a0,a0,56
	ret
	.size	hamming_swar, .-hamming_swar
	.ident	"GCC: (GNU) 13.1.0"
