# SPDX-License-Identifier: GPL-3.0-only
#
# From TinyNES f0f8501 firmware/rt/rt.mk. Build rules for TinyVCMI AE350
# runtime programs: C and C++ (exceptions and RTTI on) with newlib and
# libstdc++, linked to run from the DDR3 after the boot ROM loads them
# (tools/load_ae350.py). An app Makefile sets APP and SOURCES (.c, .cpp, .S,
# relative to its directory) and includes this file. LIB_SOURCES are
# third-party .c and .cpp files, built with ARCHFLAGS, OPT, CPPFLAGS and
# LIB_CPPFLAGS plus LIB_CFLAGS or LIB_CXXFLAGS in place of the TinyVCMI
# warning and language flags. EXTRA_OBJECTS are linked in as well.
#
#   make                  build $(BUILD)/$(APP).elf
#   make BUILD=<dir>      choose the output directory
#   make OPT=<flags>      optimise with <flags> in place of -O2
#   make RT_MARCH=<arch>  build for <arch> in place of rv32imc_zicsr_zifencei
#   RT_THREADS := 1       (in the app's Makefile) compile with the threaded
#                         GCC 15.2.0 that tools/build_toolchain_threads.sh
#                         builds into build/toolchain/gcc-posix, whose
#                         libstdc++ has std::thread and its kin, and link
#                         firmware/rt/pthread.c, the cooperative threads under
#                         them.  Binutils stay the xPack's either way.
#
# Programs are built without the A extension: on this A25 an AMO on a line
# not in the D-cache never completes (AE350-011).  The compiler and the
# toolchain's rv32imc libraries then emit no AMO, LR or SC, every atomic
# becomes a call to atomic.c, and the link checks the image for those
# instructions and fails if it finds one.  A program that must execute them,
# amo_probe, sets RT_MARCH to rv32imac_zicsr_zifencei itself.

RT_DIR    := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
ROOT      := $(abspath $(RT_DIR)/../..)
BUILD     ?= $(ROOT)/build/firmware/apps/$(APP)

TANG_TOOLS ?= $(abspath $(ROOT)/../Tang-Build/toolchain)
RISCV_BIN ?= $(TANG_TOOLS)/xpack-riscv-none-elf-gcc-15.2.0-1/bin
CROSS     ?= $(RISCV_BIN)/riscv-none-elf-
RT_THREADS ?= 0
ifeq ($(RT_THREADS),1)
GCC_CROSS ?= $(ROOT)/build/toolchain/gcc-posix/bin/riscv-none-elf-
else
GCC_CROSS ?= $(CROSS)
endif
CC        := $(GCC_CROSS)gcc
CXX       := $(GCC_CROSS)g++
SIZE      := $(CROSS)size
OBJDUMP   := $(CROSS)objdump
# The arch's base letters, before any _z extension: an A-free arch has no a.
RT_HAS_A  := $(findstring a,$(firstword $(subst _, ,$(patsubst rv32%,%,$(RT_MARCH)))))

OPT       ?= -O2
# Threaded programs use the A25's FPU (F and D, cpu_probe, core-log entry 52)
# with the soft-float calling convention, ilp32, so newlib's soft-float C
# library links unchanged; the threaded toolchain's libgcc and libstdc++ are
# built the same way.  RT_FPU := 0 builds one soft-float.
RT_FPU    ?= $(RT_THREADS)
ifeq ($(RT_FPU),1)
RT_MARCH  ?= rv32imfdc_zicsr_zifencei
else
RT_MARCH  ?= rv32imc_zicsr_zifencei
endif
ARCHFLAGS := -march=$(RT_MARCH) -mabi=ilp32
CPPFLAGS  += -I$(RT_DIR)/include -I$(ROOT)/firmware/include -I$(ROOT)/firmware/common -MMD -MP
COMMON    := $(ARCHFLAGS) $(OPT) -g -ffunction-sections -fdata-sections \
             -Wall -Wextra -Werror
CFLAGS    += $(COMMON) -std=gnu11
# Space the bytes a program sends to the BL616 (firmware/common/uart.c).
# 10 us a byte lets its 32-byte receive FIFO cover a 320 us stall at 5 Mbaud.
RT_UART_PACE_NS ?= 10000
ifneq ($(RT_UART_PACE_NS),0)
CPPFLAGS  += -DTV_UART_PACE_NS=$(RT_UART_PACE_NS)u
endif
CXXFLAGS  += $(COMMON) -std=gnu++20
ASFLAGS   += $(ARCHFLAGS) -g

# No default start files or libgloss: crt0 and syscalls.c stand in for them,
# crtbegin and crtend frame .eh_frame and .init_array for the unwinder.
# crtbegin comes before every object: the frames the unwinder registers start
# at its __EH_FRAME_BEGIN__, and an object's .eh_frame linked ahead of it is
# never found, so an exception thrown through that object's code terminates.
crtfile    = $(shell $(CC) $(ARCHFLAGS) -print-file-name=$(1))
LDFLAGS   += $(ARCHFLAGS) -nostdlib -static -T $(RT_DIR)/link.ld \
             -Wl,--gc-sections -Wl,--orphan-handling=error \
             -Wl,--no-warn-rwx-segments \
             -Wl,-Map,$(BUILD)/$(APP).map
LDLIBS    += -Wl,--start-group -lstdc++ -lsupc++ -lm -lc -lgcc -Wl,--end-group

RT_SOURCES := $(RT_DIR)/crt0.S $(RT_DIR)/syscalls.c $(RT_DIR)/atomic.c \
              $(RT_DIR)/card.c $(RT_DIR)/ramfs.c $(RT_DIR)/posix.c \
              $(RT_DIR)/profile.c $(RT_DIR)/profile_entry.S \
              $(ROOT)/firmware/common/uart.c
ifeq ($(RT_THREADS),1)
RT_SOURCES += $(RT_DIR)/pthread.c $(RT_DIR)/thread_switch.S
# pthread_once's cleanup must run when a C++ once routine throws through it.
CFLAGS    += -fexceptions
# The atomic types are always lock-free on this one hart (atomic.c), as
# tools/cmake/ae350-threads.cmake tells the libraries built for these
# programs; the code generated is the same.
RT_LOCK_FREE := $(foreach t,BOOL CHAR CHAR16_T CHAR32_T WCHAR_T SHORT INT LONG LLONG POINTER,\
                -U__GCC_ATOMIC_$(t)_LOCK_FREE -D__GCC_ATOMIC_$(t)_LOCK_FREE=2)
CPPFLAGS  += $(RT_LOCK_FREE) -include $(RT_DIR)/include/tinyvcmi_target.h
endif
objects     = $(patsubst %,$(BUILD)/obj/%.o,$(subst /,_,$(1)))
RT_OBJECTS := $(call objects,$(notdir $(RT_SOURCES)))
APP_OBJECTS := $(call objects,$(SOURCES))
lib_object  = $(patsubst $(ROOT)/%,$(BUILD)/lib/%.o,$(abspath $(1)))
LIB_OBJECTS := $(foreach s,$(LIB_SOURCES),$(call lib_object,$(s)))
LIB_COMMON  := $(ARCHFLAGS) $(OPT) -g -ffunction-sections -fdata-sections

all: $(BUILD)/$(APP).elf

$(BUILD)/$(APP).elf: $(RT_OBJECTS) $(APP_OBJECTS) $(LIB_OBJECTS) \
		$(EXTRA_OBJECTS) $(RT_DIR)/link.ld
	$(CXX) $(LDFLAGS) -o $@ $(call crtfile,crti.o) \
	    $(call crtfile,crtbegin.o) $(RT_OBJECTS) $(APP_OBJECTS) $(LIB_OBJECTS) \
	    $(EXTRA_OBJECTS) $(LDLIBS) \
	    $(call crtfile,crtend.o) $(call crtfile,crtn.o)
ifeq ($(RT_HAS_A),)
	@if $(OBJDUMP) -d $@ | grep -qE '\s(amo[a-z]+|lr|sc)\.[wd]'; then \
	    echo "$@: AMO, LR or SC in an image built for $(RT_MARCH)" >&2; \
	    $(OBJDUMP) -d $@ | grep -E '\s(amo[a-z]+|lr|sc)\.[wd]' | head -5 >&2; \
	    rm -f $@; exit 1; fi
endif
ifeq ($(RT_FPU),1)
	@RISCV_OBJDUMP=$(OBJDUMP) python3 $(ROOT)/tools/fcsr_hazard_scan.py $@ > $@.fcsr || \
	    { cat $@.fcsr >&2; echo "$@: an FP CSR write fed by a load (A25, core-log entry 52)" >&2; \
	      rm -f $@; exit 1; }
endif
	$(SIZE) $@

define compile
$(call objects,$(1)): $(2) $(MAKEFILE_LIST)
	@mkdir -p $$(dir $$@)
	$$(if $$(filter %.cpp,$(2)),$$(CXX) $$(CPPFLAGS) $$(CXXFLAGS),$$(if $$(filter %.S,$(2)),$$(CC) $$(CPPFLAGS) $$(ASFLAGS),$$(CC) $$(CPPFLAGS) $$(CFLAGS))) -c -o $$@ $(2)
endef
$(foreach s,$(RT_SOURCES),$(eval $(call compile,$(notdir $(s)),$(s))))
$(foreach s,$(SOURCES),$(eval $(call compile,$(s),$(s))))

define compile_lib
$(call lib_object,$(1)): $(1) $(MAKEFILE_LIST)
	@mkdir -p $$(dir $$@)
	$$(if $$(filter %.cpp,$(1)),$$(CXX) $$(CPPFLAGS) $$(LIB_CPPFLAGS) $$(LIB_COMMON) $$(LIB_CXXFLAGS),$$(CC) $$(CPPFLAGS) $$(LIB_CPPFLAGS) $$(LIB_COMMON) $$(LIB_CFLAGS)) -c -o $$@ $(1)
endef
$(foreach s,$(LIB_SOURCES),$(eval $(call compile_lib,$(s))))

clean:
	rm -rf $(BUILD)

-include $(wildcard $(BUILD)/obj/*.d) $(LIB_OBJECTS:.o=.d)

.PHONY: all clean
