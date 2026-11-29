# SPDX-License-Identifier: GPL-3.0-only
#
# Request loss on the link: 200 rounds of VCMI's STAT -> READ -> INPUT ->
# READ pattern, counting the requests the card layer had to retry.  Runs
# under ae350run in 2-wire mode:
# tools/tang_ae350run.py build/firmware/apps/transport_probe/transport_probe.elf

APP     := transport_probe
SOURCES := main.c

include ../../rt/rt.mk
