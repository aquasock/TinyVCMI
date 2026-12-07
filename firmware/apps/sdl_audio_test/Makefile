# SPDX-License-Identifier: GPL-3.0-only
#
# The SDL audio path: SDL_OpenAudioDevice on the tinyvcmi driver, feeding the
# AE350's audio FIFO that the HDMI transmitter carries.  Links the SDL2 built
# for rv32imc by tools/build_sdl2.sh.
#
# Run: tools/tang_ae350run.py build/firmware/apps/sdl_audio_test/sdl_audio_test.elf

APP     := sdl_audio_test
SOURCES := main.c
# The tinyvcmi audio driver runs SDL's callback on a runtime pthread, so the
# cooperative thread layer is linked (as Exult's own Makefile does).
RT_THREADS := 1

# rt.mk defines ROOT, so derive the repository root from this file instead.
app_dir := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
SDL_DIR ?= $(abspath $(app_dir)/../../../build/sdl)
SDL_INC := $(SDL_DIR)/SDL2-2.32.10/include
SDL_LIB := $(SDL_DIR)/libSDL2.a
SDL_PORT := $(abspath $(app_dir)/../../sdl)

# firmware/sdl first, so SDL_config.h resolves to the TinyVCMI config the
# library was built with and not to SDL's stock one
CPPFLAGS += -I$(SDL_PORT) -I$(SDL_INC)
LIB_CPPFLAGS += -I$(SDL_PORT) -I$(SDL_INC) \
                -include $(SDL_PORT)/SDL_config_tinyvcmi.h
EXTRA_OBJECTS := $(SDL_LIB)

include ../../rt/rt.mk

$(SDL_LIB):
	@echo "missing $@; run tools/build_sdl2.sh first" >&2
	@false
