# SPDX-License-Identifier: GPL-3.0-only
#
# What the A25 offers for profiling and floating point, measured on the
# board (core-log entry 52):
#   - the FPU: misa reports F and D (AE350-010) and Gowin's MUG1031 lists
#     them; mstatus.FS is set, and the same double and float kernels run
#     soft-float (rv32imc) and with hardware instructions (fpu_hw.c, built
#     rv32imfdc with the same ilp32 calling convention), compared for result
#     and cycles;
#   - the machine timer, the PLMT at 0xE6000000 (Gowin MUG1029 Table 3-1):
#     the rate mtime counts at against mcycle, then whether mtimecmp raises
#     a machine timer interrupt the A25 takes (mie.MTIE), at what rate, and
#     whether the sampled mepc lands in the interrupted code;
#   - the performance counters: mhpmcounter3 to 6 with mhpmevent selectors
#     swept over a streaming read, a code loop and an ALU loop;
#   - the A25's load-to-FP-CSR hazard (AE350-013): a write of fcsr, frm or
#     fflags fed by a register just loaded, by the routes in probe.S,
#     checked by reading the CSR back late and by the rounding it applies.
# Run: tools/tang_ae350run.py build/firmware/apps/cpu_probe/cpu_probe.elf

APP         := cpu_probe
SOURCES     := main.c probe.S
LIB_SOURCES := fpu_kernels.c fpu_hw.c
# fpu_kernels.c is the soft-float build; fpu_hw.c includes it with the F and
# D extensions on.  The later -march wins.
LIB_CFLAGS  := -std=gnu11 -O2 -ffp-contract=off
include ../../rt/rt.mk

$(call lib_object,fpu_hw.c): LIB_CFLAGS += -march=rv32imfdc_zicsr_zifencei -mabi=ilp32
