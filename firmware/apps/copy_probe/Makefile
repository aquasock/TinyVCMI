# SPDX-License-Identifier: GPL-3.0-only
#
# What a whole 1280x720 32-bit frame costs to move, the price of double
# buffering by copy: memcpy from an ordinary heap buffer into a video page,
# page to page, and a fill for comparison (core-log entry 54).
# Run: tools/tang_ae350run.py build/firmware/apps/copy_probe/copy_probe.elf
APP     := copy_probe
SOURCES := main.c

include ../../rt/rt.mk
