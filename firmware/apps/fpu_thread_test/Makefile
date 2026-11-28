# SPDX-License-Identifier: GPL-3.0-only
#
# Does a thread's FP state survive the cooperative switch and the profiler's
# timer interrupt?  Four threads run double arithmetic between yields, each
# with its own rounding mode, checking after every yield that fcsr's
# rounding mode and its FP results are its own, while the profiler
# (firmware/rt/profile.c) interrupts at 10 kHz and dumps every 200 ms.
# Written for the illegal-instruction trap of core-log entry 52.
# Run: tools/tang_ae350run.py build/firmware/apps/fpu_thread_test/fpu_thread_test.elf
APP        := fpu_thread_test
SOURCES    := main.c
RT_THREADS := 1

# make NO_PROFILE=1 runs it with the profiler off.
NO_PROFILE ?= 0
CPPFLAGS   += -DNO_PROFILE=$(NO_PROFILE)

include ../../rt/rt.mk
