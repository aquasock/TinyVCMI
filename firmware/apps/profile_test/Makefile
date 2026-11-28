# SPDX-License-Identifier: GPL-3.0-only
#
# Checks the sampling profiler (firmware/rt/profile.c) against a known
# split: hot_a about 70 per cent of the time, hot_b about 30 per cent, spent
# in libgcc's soft-float routines it calls, with card reads between them so
# the dumps meet the card layer's quiet flag.  tools/profile_report.py on its
# output should show the split.  Runs in 2-wire mode, for the card:
# tools/tang_ae350run.py build/firmware/apps/profile_test/profile_test.elf
APP     := profile_test
SOURCES := main.c

include ../../rt/rt.mk
