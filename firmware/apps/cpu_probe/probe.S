/* SPDX-License-Identifier: GPL-3.0-only
 *
 * cpu_probe's machine-timer trap handler.  It saves what it uses on the
 * interrupted stack, and for a machine timer interrupt (mcause 0x80000007)
 * records mepc in probe_samples (probe_nsamples entries, then stops
 * recording), counts it in probe_ticks and moves mtimecmp0 forward by
 * probe_period ticks of mtime.  Any other cause goes to the runtime's
 * report (tv_rt_trap_entry).  No floating-point register is touched.
 */
	.equ	PLMT, 0xe6000000

	.text
	.align	6
	.globl	probe_trap
probe_trap:
	addi	sp, sp, -32
	sw	t0, 0(sp)
	sw	t1, 4(sp)
	sw	t2, 8(sp)
	sw	t3, 12(sp)
	csrr	t0, mcause
	li	t1, 0x80000007
	bne	t0, t1, 9f

	la	t2, probe_ticks
	lw	t0, 0(t2)
	addi	t0, t0, 1
	sw	t0, 0(t2)

	la	t2, probe_nrecorded
	lw	t0, 0(t2)
	la	t1, probe_nsamples
	lw	t1, 0(t1)
	bgeu	t0, t1, 1f
	la	t3, probe_samples
	slli	t1, t0, 2
	add	t3, t3, t1
	csrr	t1, mepc
	sw	t1, 0(t3)
	addi	t0, t0, 1
	sw	t0, 0(t2)
1:
	/* mtimecmp0 += period, high word first at all ones so the compare
	   never fires half-written */
	li	t3, PLMT
	lw	t0, 8(t3)
	lw	t1, 12(t3)
	la	t2, probe_period
	lw	t2, 0(t2)
	add	t2, t0, t2
	sltu	t0, t2, t0
	add	t1, t1, t0
	li	t0, -1
	sw	t0, 12(t3)
	sw	t2, 8(t3)
	sw	t1, 12(t3)

	lw	t0, 0(sp)
	lw	t1, 4(sp)
	lw	t2, 8(sp)
	lw	t3, 12(sp)
	addi	sp, sp, 32
	mret

9:	lw	t0, 0(sp)
	lw	t1, 4(sp)
	lw	t2, 8(sp)
	lw	t3, 12(sp)
	addi	sp, sp, 32
	j	tv_rt_trap_entry

	.bss
	.align	2
	.globl	probe_ticks, probe_nrecorded, probe_nsamples, probe_period
probe_ticks:	.word	0
probe_nrecorded:	.word	0
probe_nsamples:	.word	0
probe_period:	.word	0

/* The A25's load-to-CSR pairs (core-log entry 52): each loads a word from
 * a0 and writes it straight into a CSR, returning the CSR read back.  The
 * program is built soft-float; these use the FPU's CSRs, which crt0 has on. */
	.option	arch, +f, +d
	.text
	.globl	pair_lw_fscsr, pair_lw_nop_fscsr, pair_lw_fsrm, pair_lw_fsflags, pair_lw_mscratch
pair_lw_fscsr:
	lw	t0, 0(a0)
	fscsr	t0
	frcsr	a0
	ret
pair_lw_nop_fscsr:
	lw	t0, 0(a0)
	nop
	fscsr	t0
	frcsr	a0
	ret
pair_lw_fsrm:
	lw	t0, 0(a0)
	fsrm	t0
	frrm	a0
	ret
pair_lw_fsflags:
	lw	t0, 0(a0)
	fsflags	t0
	frflags	a0
	ret
pair_lw_mscratch:
	lw	t0, 0(a0)
	csrw	mscratch, t0
	csrr	a0, mscratch
	csrw	mscratch, zero
	ret

/* Write vs read: each writes fcsr with the value at a0 by one route and
 * returns {immediate read-back in bits 7:0, delayed read-back in bits 15:8},
 * the delayed one after twenty nops and an FP add. */
	.macro	wr_fn name, before:vararg
	.globl	\name
\name:
	lw	t0, 0(a0)
	addi	t0, t0, 0
	\before
	fscsr	t0
	frcsr	a1
	.rept	20
	nop
	.endr
	fadd.s	ft0, ft0, ft0
	frcsr	a2
	andi	a1, a1, 0xff
	andi	a2, a2, 0xff
	slli	a2, a2, 8
	or	a0, a1, a2
	ret
	.endm
	wr_fn	wr_plain, nop
	wr_fn	wr_after_read, frcsr t1
	wr_fn	wr_after_fmv, fmv.w.x ft1, t0
	wr_fn	wr_after_fadd, fadd.s ft1, ft1, ft1
	wr_fn	wr_after_fence, fence

/* load-to-FP-CSR variants, generated: each writes the word at a0 (also
 * in a1) into fcsr by its route, reads fcsr back late into a3 and also
 * converts 2.5 with the dynamic rounding mode; returns {conversion in
 * bits 15:8, fcsr read in 7:0}.  a2 points at 2.5f. */
	.text
	.globl	lsv0
lsv0:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	fscsr t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv1
lsv1:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	nop
	fscsr t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv2
lsv2:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	nop
	nop
	nop
	nop
	fscsr t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv3
lsv3:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	fscsr t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv4
lsv4:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	addi t0, t0, 0
	fscsr t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv5
lsv5:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	mv t1, t0
	fscsr t1
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv6
lsv6:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	srli t0, t0, 5
	fsrm t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv7
lsv7:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	fsflags t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv8
lsv8:
	flw	ft2, 0(a2)
	mv t0, a1
	fscsr t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
	.globl	lsv9
lsv9:
	flw	ft2, 0(a2)
	lw t0, 0(a0)
	fld ft3, 8(a0)
	fscsr t0
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	frcsr	a3
	li	t2, 0
	srli	t3, a3, 5
	andi	t3, t3, 7
	li	t4, 5
	bgeu	t3, t4, 1f
	fcvt.w.s t2, ft2, dyn
1:
	slli	t2, t2, 8
	andi	a3, a3, 0xff
	or	a0, a3, t2
	ret
