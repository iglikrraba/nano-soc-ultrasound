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
	  -Wall -Wextra -Werror \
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

APP_SRCS := core1_main.c core1_gic.c core1_tick.c mmu_core1.c core1_libc.c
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

$(BUILD)/kernel-%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/kernel-portASM.o: $(FREERTOS_KERNEL)/portable/GCC/ARM_CA9/portASM.S | $(BUILD)
	$(CC) $(ASFLAGS) -c -o $@ $<

$(BUILD)/%.o: %.S | $(BUILD)
	$(CC) $(ASFLAGS) -c -o $@ $<

$(BUILD)/core1.elf: $(OBJS) core1_ocram.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)
	$(SIZE) $@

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

.PHONY: all clean
