/* SPDX-License-Identifier: GPL-3.0-only
 *
 * The trap vector while the profiler runs (profile.c).  An interrupt goes
 * to tv_profile_isr, a C interrupt handler that saves what it uses and
 * returns with mret, with the interrupted ra left in tv_prof_ra (mepc keeps
 * the interrupted pc); any exception goes to the runtime's report,
 * tv_rt_trap_entry, with every register as it was.
 */
	.text
	.align	6
	.globl	tv_profile_vector
tv_profile_vector:
	addi	sp, sp, -16
	sw	t0, 0(sp)
	csrr	t0, mcause
	bltz	t0, 1f
	lw	t0, 0(sp)
	addi	sp, sp, 16
	j	tv_rt_trap_entry
1:	la	t0, tv_prof_ra
	sw	ra, 0(t0)
	lw	t0, 0(sp)
	addi	sp, sp, 16
	j	tv_profile_isr
