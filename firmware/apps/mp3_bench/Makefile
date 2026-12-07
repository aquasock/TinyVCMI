# SPDX-License-Identifier: GPL-3.0-only
#
# What one second of music costs the A25: minimp3 decode plus SDL's resampler.
# Links the FPU build of SDL made by
#   SDL_MARCH=rv32imfdc_zicsr_zifencei tools/build_sdl2.sh build/sdl-fpu
#   SDL_MARCH=rv32imfdc_zicsr_zifencei MUSIC_MP3=1 \
#       tools/build_sdl2_addons.sh build/sdl-fpu
# and compiles the bundled decoder from that tree, so the code measured is the
# code a music path would run.
#
# Run: tools/tang_ae350run.py build/firmware/apps/mp3_bench/mp3_bench.elf
#   MP3_PATH=... (make variable) picks another track; it must exist on the card.
APP     := mp3_bench
SOURCES := main.c
RT_THREADS := 1

MP3_PATH ?= /card/data/Mp3/AITheme0.mp3

app_dir := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
SDL_DIR ?= $(abspath $(app_dir)/../../../build/sdl-fpu)
SDL_INC := $(SDL_DIR)/SDL2-2.32.10/include
SDL_LIB := $(SDL_DIR)/libSDL2.a
SDL_PORT := $(abspath $(app_dir)/../../sdl)
MIX_CODECS := $(SDL_DIR)/SDL2_mixer-2.8.1/src/codecs

CPPFLAGS += -I$(SDL_PORT) -I$(SDL_INC) -I$(MIX_CODECS) \
            -DMP3_PATH='"$(MP3_PATH)"'
LIB_CPPFLAGS += -I$(SDL_PORT) -I$(SDL_INC) \
                -include $(SDL_PORT)/SDL_config_tinyvcmi.h
LDLIBS += $(SDL_LIB)

include ../../rt/rt.mk

# After the include: rt.mk defines BUILD, and a rule written above it would
# name the empty path.
$(BUILD)/$(APP).elf: $(SDL_LIB)
