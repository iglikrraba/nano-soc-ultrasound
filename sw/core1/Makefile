# SPDX-License-Identifier: GPL-2.0-only
#
# Core 1 (FreeRTOS) build. Cross-compiled with arm-none-eabi-gcc; the host unit
# tests under test/ are separate and run with the host cc.
#
#   make FREERTOS_KERNEL=/path/to/FreeRTOS-Kernel
#
# Source order matters: the ARM_CA9 port must be built with the same
# configINTERRUPT_CONTROLLER_* macros as the rest, which come from
# FreeRTOSConfig.h in this directory (found first on the include path).
CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
NM      := $(CROSS)nm
SIZE    := $(CROSS)size

FREERTOS_KERNEL ?= /media/igli/externaldrive/soc-sources/FreeRTOS-Kernel
BUILD := build

# Cortex-A9, ARMv7-A, NEON present but unused (configUSE_TASK_FPU_SUPPORT=0).
# -mfloat-abi=softfp: the CA9 port's context switch always assembles VFP
# instructions, so the FPU has to be enabled for the port to link, even though
# Core 1 never issues one.
ARCH_FLAGS := -mcpu=cortex-a9 -marm -mfloat-abi=softfp -mfpu=neon \
	      -mno-unaligned-access

CFLAGS := $(ARCH_FLAGS) -std=gnu11 -O2 -g3 -ffreestanding -fno-common \
	  -ffunction-sections -fdata-sections \
	  -Wall -Wextra -Werror -MMD -MP \
	  -I. -I../include \
	  -I$(FREERTOS_KERNEL)/include \
	  -I$(FREERTOS_KERNEL)/portable/GCC/ARM_CA9

ASFLAGS := $(ARCH_FLAGS) -g3 -I. -I../include

LDFLAGS := $(ARCH_FLAGS) -nostdlib -nostartfiles -T core1_ocram.ld \
	   -Wl,--gc-sections -Wl,-Map=$(BUILD)/core1.map -Wl,--build-id=none
# -nostdlib means libgcc is not implicit, but FreeRTOS calls __aeabi_uidiv and
# friends. Libraries have to follow the objects on the command line.
LDLIBS  := -lgcc

# Static allocation only (configSUPPORT_DYNAMIC_ALLOCATION = 0): heap_4.c is
# deliberately not built. Core 1 has 64 KiB of OCRAM, so the heap size must be a
# link-time number, not a run-time guess.
KERNEL_C_SRCS := \
	$(FREERTOS_KERNEL)/tasks.c \
	$(FREERTOS_KERNEL)/queue.c \
	$(FREERTOS_KERNEL)/list.c \
	$(FREERTOS_KERNEL)/timers.c \
	$(FREERTOS_KERNEL)/portable/GCC/ARM_CA9/port.c

KERNEL_ASM_SRCS := \
	$(FREERTOS_KERNEL)/portable/GCC/ARM_CA9/portASM.S

KERNEL_SRCS := $(KERNEL_C_SRCS) $(KERNEL_ASM_SRCS)

APP_SRCS := core1_main.c core1_gic.c core1_tick.c mmu_core1.c core1_libc.c \
	    wall_tracker.c
ASM_SRCS := boot_trampoline.S

OBJS := $(addprefix $(BUILD)/,$(notdir $(APP_SRCS:.c=.o))) \
	$(addprefix $(BUILD)/,$(notdir $(ASM_SRCS:.S=.o))) \
	$(addprefix $(BUILD)/kernel-,$(notdir $(KERNEL_C_SRCS:.c=.o))) \
	$(addprefix $(BUILD)/kernel-,$(notdir $(KERNEL_ASM_SRCS:.S=.o)))

vpath %.c . $(sort $(dir $(KERNEL_SRCS)))
vpath %.S . $(sort $(dir $(KERNEL_SRCS)))

all: $(BUILD)/core1.elf $(BUILD)/core1.bin $(BUILD)/core1_stub.bin $(BUILD)/core1_stub.elf

$(BUILD):
	mkdir -p $@

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

# The freestanding string primitives must not be recognised as themselves, or
# GCC replaces the loops with calls to memset/memcpy and recurses.
$(BUILD)/core1_libc.o: CFLAGS += -fno-builtin

# The tracker is strictly integer and must not use the NEON/VFP register file
# even for a struct copy: -mfpu=neon is on the command line because the CA9
# port needs it, and GCC otherwise turns a 32-byte ROI initialisation into
# vldr/vst1.64. check-fpu below proves the object stays clean.
$(BUILD)/wall_tracker.o: CFLAGS += -fno-tree-vectorize -fno-tree-slp-vectorize

# Same reason for the application glue: check-fpu covers core1_main.o too, and
# a plain `roi = defaults` struct copy or a short clear loop is enough for GCC
# to emit vldr/vst1.64 even though Core 1 never does arithmetic in the FPU.
$(BUILD)/core1_main.o: CFLAGS += -fno-tree-vectorize -fno-tree-slp-vectorize

$(BUILD)/kernel-%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/kernel-portASM.o: $(FREERTOS_KERNEL)/portable/GCC/ARM_CA9/portASM.S | $(BUILD)
	$(CC) $(ASFLAGS) -c -o $@ $<

$(BUILD)/%.o: %.S | $(BUILD)
	$(CC) $(ASFLAGS) -c -o $@ $<

# The tracker must stay integer-only. The ARM_CA9 FreeRTOS port itself saves
# VFP registers in portASM.S, so this gate covers the application objects, not
# the whole image: a VFP/NEON instruction or a soft-float libcall in either
# object is a build failure, not a review note.
FPU_OBJS := $(BUILD)/wall_tracker.o $(BUILD)/core1_main.o

check-fpu: $(FPU_OBJS)
	@for o in $(FPU_OBJS); do \
		if $(OBJDUMP) -d "$$o" | grep -Eq '(^|[[:space:]])v[a-z0-9.]+[[:space:]]|(^|[[:space:]])(fmrs|fmsr|fmrx|fmxr|fld|fst)[a-z0-9.]*[[:space:]]'; then \
			echo "FAIL: VFP/NEON instruction in $$o (tracker must be integer-only)" >&2; \
			exit 1; \
		fi; \
		if $(NM) -u "$$o" | grep -Eq '__aeabi_[fd]'; then \
			echo "FAIL: soft-float libcall in $$o" >&2; \
			exit 1; \
		fi; \
	done; \
	echo "check-fpu: integer-only $(notdir $(FPU_OBJS))"

# The L1 D-cache invalidation sequence is a freeze-under-load hazard: the bounds
# come from CCSIDR (opc1 = 1, c0/c0/0), and opc1 = 0 reads CTR instead, whose
# [12:3] ERG field is zero and decodes as "one way". Pin the three system
# instructions in the object so a refactor cannot quietly regress it.
check-mmu: $(BUILD)/mmu_core1.o
	@d=$$($(OBJDUMP) -d $<); \
	if ! printf '%s\n' "$$d" | grep -Eq 'mcr[[:space:]]+15, 2, [^,]*, cr0, cr0, \{0\}'; then \
		echo "FAIL: CSSELR write missing from $<" >&2; exit 1; fi; \
	if ! printf '%s\n' "$$d" | grep -Eq 'mrc[[:space:]]+15, 1, [^,]*, cr0, cr0, \{0\}'; then \
		echo "FAIL: CCSIDR read missing from $< (opc1=0 would read CTR)" >&2; exit 1; fi; \
	if ! printf '%s\n' "$$d" | grep -Eq 'mcr[[:space:]]+15, 0, [^,]*, cr7, cr6, \{2\}'; then \
		echo "FAIL: DCISW missing from $<" >&2; exit 1; fi; \
	echo "check-mmu: CSSELR + CCSIDR(opc1=1) + DCISW in mmu_core1.o"

$(BUILD)/core1.elf: $(OBJS) core1_ocram.ld check-fpu check-mmu
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)
	$(SIZE) $@
	@# __image_end includes .bss, so this is the real OCRAM footprint. The
	@# linker already asserts at least 4 KiB below __stack_top; print the
	@# number and fail here too, so a size regression names itself.
	@end=$$($(NM) $@ | awk '$$3 == "__image_end" { print "0x" $$1 }'); \
	if [ -z "$$end" ]; then \
		echo "FAIL: __image_end missing from $@" >&2; exit 1; \
	fi; \
	guard=$$((0xFFFFEC00)); \
	if [ $$((end)) -gt $$guard ]; then \
		echo "FAIL: Core 1 image ends at $$end, past the $$guard stack guard" >&2; \
		exit 1; \
	fi; \
	echo "core1 image end $$end, $$((guard - end)) B headroom before the 4 KiB stack guard"

$(BUILD)/core1.bin: $(BUILD)/core1.elf
	$(OBJCOPY) -O binary $< $@

# The immutable release stub. It is linked at 0xFFFFFE00 and is never part of
# core1.bin; U-Boot places it. The size check is the point: if it ever grows
# past the top 512 B of OCRAM it would collide with the go word or the image.
$(BUILD)/core1_stub.elf: $(BUILD)/boot_stub.o core1_stub.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -nostartfiles -T core1_stub.ld \
		-Wl,--gc-sections -Wl,--build-id=none -o $@ $<

$(BUILD)/core1_stub.bin: $(BUILD)/core1_stub.elf
	$(OBJCOPY) -O binary $< $@
	@sz=$$(stat -c%s $@); \
	if [ $$sz -gt 512 ]; then \
		echo "core1_stub.bin is $$sz B, top-of-OCRAM budget is 512 B" >&2; \
		rm -f $@; exit 1; \
	fi

clean:
	rm -rf $(BUILD)

# Header dependencies: -MMD -MP emits one .d per object (application and kernel
# alike, since both pattern rules use $(CFLAGS)). Without this include, editing
# us_csr_map.h or FreeRTOSConfig.h leaves a stale object and `make` links a
# binary built against the old contract.
-include $(OBJS:.o=.d)

.PHONY: all clean check-fpu check-mmu
