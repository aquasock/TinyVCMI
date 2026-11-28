# SPDX-License-Identifier: GPL-3.0-only
#
# Does the runtime's trap handler (firmware/rt/crt0.S) report a trap taken
# from a program running out of the DDR3?  Prints, then executes ebreak, the
# instruction GCC emits for __builtin_trap and for paths it proves
# dereference NULL.  Expected: "BAD TRAP C=00000003 P=<the ebreak>" and a
# return to the boot ROM.
# Run: tools/tang_ae350run.py build/firmware/apps/trap_probe/trap_probe.elf

APP     := trap_probe
SOURCES := main.c

include ../../rt/rt.mk
