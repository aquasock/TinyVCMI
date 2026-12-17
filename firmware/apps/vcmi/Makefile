# SPDX-License-Identifier: GPL-3.0-only
#
# VCMI 1.7.5's client, with its in-process server and AIs, as one AE350
# program: the archives tools/build_vcmi.sh builds, the libraries
# tools/build_vcmi_deps.sh and the SDL scripts build, and the runtime with
# its cooperative threads.  main.cpp runs VCMI's own main on a thread with a
# large stack.  Reads the game from the card and writes to /ram, so it runs
# under ae350run in 2-wire mode:
# tools/tang_ae350run.py build/firmware/apps/vcmi/vcmi.elf

APP        := vcmi
SOURCES    := main.cpp
RT_THREADS := 1

# VCMI's command line, and the sampling profiler (firmware/rt/profile.c):
#   make VCMI_ARGS="--testmap Maps/x.h3m --onlyAI" PROFILE_HZ=1000 PROFILE_MS=60000
# PROFILE_HZ 0 leaves it off.  VIDEO_CHECK=1 has the video driver compare its
# two pages at every present and log TVCHK where they differ outside what was
# drawn (firmware/sdl/SDL_tinyvcmivideo.c); slow, for finding faults.
# SURFACE_BLIT=0 keeps SDL's surface copies on the A25 instead of the blitter.
# PAL8_BLIT=0 keeps only the 8-bit palette blits (ops 3 and 4) on the A25, for a
# bitstream without entry 43's palette-reload fix, such as tinyvcmi-rc1.bin.
# MAP_SNAP is the column step, in pixels, the adventure map is drawn at while it
# pans: 8 keeps its tile copies on the blitter, which needs source and
# destination at the same pixel of a 32-byte word; 1 pans by single pixels.
# MAP_CACHE=1 keeps the finished pixels of the map's animated tiles and copies a
# frame it has drawn before; 0 redraws every time; 2 also redraws each kept tile it
# uses and logs TVTILE where they differ.  MAP_ANIM_STEP is the map animation's step
# in ms a present, 0 for the clock; 90 was the fixed step until core-log entry 52.
# Changing any of them rebuilds main.cpp.
VCMI_ARGS   ?= --nointro
PROFILE_HZ  ?= 0
# PROFILE_HOTSPOTS=0 keeps the summary, thread report and present histogram but
# drops the sampled hotspot table, which is 97% of a window's bytes and 344 ms of
# UART transmit every window -- a visible hitch.  With it off a window costs
# 8.9 ms, so diagnostics can be left on while playing.
PROFILE_HOTSPOTS ?= 1
# PROFILE_PHASE=3 samples only one phase of the frame, here the map's tile
# drawing (TV_PHASE_* in firmware/rt/include/tv_profile.h); -1 samples all; -2 too,
# with each sample's phase and thread in its count's top byte (firmware/rt/profile.c).
PROFILE_PHASE ?= -1
# PROFILE_TIMELINE=1 adds each slow frame and named span of work, for following one
# event such as a hero's step; its printing stops the game, so not for judging sound.
# 2 adds the spans up by name, for something long such as an AI's turn.
PROFILE_TIMELINE ?= 0
PROFILE_MS  ?= 60000
VIDEO_CHECK ?= 0
SURFACE_BLIT ?= 1
PAL8_BLIT   ?= 1
MAP_SNAP    ?= 8
MAP_CACHE   ?= 1
MAP_ANIM_STEP ?= 0
CPPFLAGS    += -DTV_VCMI_ARGS='"$(VCMI_ARGS)"' -DTV_PROFILE_HZ=$(PROFILE_HZ) \
               -DTV_PROFILE_MS=$(PROFILE_MS) -DTV_VIDEO_CHECK=$(VIDEO_CHECK) \
               -DTV_SURFACE_BLIT=$(SURFACE_BLIT) -DTV_PAL8_BLIT=$(PAL8_BLIT) \
               -DPROFILE_HOTSPOTS=$(PROFILE_HOTSPOTS) \
               -DPROFILE_PHASE=$(PROFILE_PHASE) -DPROFILE_TIMELINE=$(PROFILE_TIMELINE) -DTV_MAP_SNAP=$(MAP_SNAP) \
               -DTV_MAP_CACHE=$(MAP_CACHE) -DTV_MAP_ANIM_STEP=$(MAP_ANIM_STEP)

app_dir := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
TOP     := $(abspath $(app_dir)/../../..)
VB      := $(TOP)/build/vcmi/build
DEPS    := $(TOP)/build/deps/prefix
# The FPU SDL (build/sdl-fpu, SDL_MARCH=rv32imfdc_zicsr_zifencei): music
# decoding is minimp3, which uses floating point, and the mixer is built with
# MUSIC_MP3=1 there (core-log entries 19 and 24).  Entry 20 measured this
# archive drawing identically to the soft-float one, so the swap is only the
# music decoder.  The rest of the program is already rv32imfdc (rt.mk, with
# RT_THREADS=1), so nothing else changes.
SDL_DIR := $(TOP)/build/sdl-fpu

# VCMI's archives use each other (the engine creates the AIs, which use the
# engine), so they are one group; then what they use, each library before
# what it uses.
VCMI_LIBS := $(VB)/bin/libvcmiclient.a $(VB)/bin/libvcmiclientcommon.a \
             $(VB)/bin/libvcmiservercommon.a $(VB)/bin/libvcmi.a \
             $(VB)/bin/AI/libEmptyAI.a $(VB)/bin/AI/libStupidAI.a \
             $(VB)/bin/AI/libBattleAI.a $(VB)/bin/AI/libNullkiller.a \
             $(VB)/bin/AI/libNullkiller2.a $(VB)/AI/FuzzyLite/bin/libfuzzylite-static.a
DEP_LIBS  := $(SDL_DIR)/libSDL2_ttf.a $(SDL_DIR)/libSDL2_image.a \
             $(SDL_DIR)/libSDL2_mixer.a $(SDL_DIR)/libSDL2.a \
             $(DEPS)/lib/libminizip.a $(DEPS)/lib/libz.a $(DEPS)/lib/libsquish.a \
             $(DEPS)/lib/libboost_filesystem.a $(DEPS)/lib/libboost_atomic.a \
             $(DEPS)/lib/libboost_program_options.a $(DEPS)/lib/libboost_date_time.a \
             $(DEPS)/lib/libboost_container.a $(DEPS)/lib/libtbb.a
LDLIBS := -Wl,--start-group $(VCMI_LIBS) -Wl,--end-group $(DEP_LIBS)

include ../../rt/rt.mk

$(BUILD)/$(APP).elf: $(VCMI_LIBS) $(DEP_LIBS)

# main.cpp and the runtime's profile.c are rebuilt when the command line,
# profiler settings or the video driver's switches change.  Every switch below
# must be in the stamp: a switch left out leaves the previous object in place
# and links it, silently.  profile.c reads PROFILE_HOTSPOTS itself, and without
# it here a hotspot build kept a profile.c.o compiled with sampling off and
# reported samples=0 (core-log entry 47).
OPTS_STAMP := $(BUILD)/obj/options-$(shell echo '$(VCMI_ARGS) $(PROFILE_HZ) $(PROFILE_MS) $(VIDEO_CHECK) $(SURFACE_BLIT) $(PAL8_BLIT) $(PROFILE_HOTSPOTS) $(PROFILE_PHASE) $(PROFILE_TIMELINE) $(MAP_SNAP) $(MAP_CACHE) $(MAP_ANIM_STEP)' | md5sum | cut -c1-12)
$(OPTS_STAMP):
	@mkdir -p $(dir $@)
	@rm -f $(BUILD)/obj/options-*
	@touch $@
$(call objects,main.cpp) $(call objects,profile.c): $(OPTS_STAMP)
