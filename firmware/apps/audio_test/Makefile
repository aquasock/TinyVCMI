# SPDX-License-Identifier: GPL-3.0-only
#
# 1 kHz left and 2 kHz right through the AE350's audio FIFO, carried to HDMI
# by the transmitter's data islands (core-log entry 21's bitstream).  Load
# after the ae350_ddr3 image is in the FPGA:
#   tools/tang_ae350run.py build/firmware/apps/audio_test/audio_test.elf
#
# TEST_SECONDS is how long the tone plays.

APP     := audio_test
SOURCES := main.c
TEST_SECONDS ?= 10
CPPFLAGS += -DTEST_SECONDS=$(TEST_SECONDS)u
ifdef RATE_44K
CPPFLAGS += -DUSE_RATE_44K
endif
ifdef RATE_SEQ
CPPFLAGS += -DUSE_RATE_SEQ
endif

include ../../rt/rt.mk
