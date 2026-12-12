# SPDX-License-Identifier: GPL-2.0-only
#
# Out-of-tree kbuild for the CPWC beamformer driver.
#
#   make KDIR=/path/to/linux-socfpga ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf-
#
# KDIR defaults to the shallow clone staged next to this repo. Nothing here
# builds on the host: a kernel module needs the target kernel's headers, and the
# target is 32-bit ARM (Cyclone V A9).
KDIR ?= /media/igli/externaldrive/soc-sources/linux-socfpga
ARCH ?= arm
CROSS_COMPILE ?= arm-linux-gnueabihf-
PWD := $(shell pwd)

ifneq ($(KERNELRELEASE),)
# kbuild pass
obj-m := us_beamformer.o
ccflags-y += -I$(src)/../../include
else
# invocation pass
all:
	@test -d $(KDIR) || { echo "KDIR=$(KDIR) not found; set KDIR="; exit 1; }
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean
	rm -f us_arm_decision_test

# Host test for the pure ADR-0004 decision helper (no kernel headers, no board).
CC ?= cc
us_arm_decision_test: us_arm_decision_test.c us_arm_decision.h us_frame_seq.h
	$(CC) -std=c11 -Wall -Wextra -Werror -I. -o $@ $<

check: us_arm_decision_test
	./us_arm_decision_test

CPP ?= cpp
DTC ?= dtc

dtbo: us_beamformer.dtbo

# The DTS includes <dt-bindings/interrupt-controller/arm-gic.h>, so it has to go
# through the C preprocessor first; dtc alone cannot expand #include. The flags
# are the kernel's own dtc_cpp_flags (-nostdinc -undef -D__DTS__).
us_beamformer.dtbo: us_beamformer.dts
	$(CPP) -E -nostdinc -undef -D__DTS__ -x assembler-with-cpp \
		-I$(KDIR)/include -o $@.tmp $<
	# -Wno-avoid_unnecessary_addr_size: the fragment's #address-cells/#size-cells
	# are needed by its children, but the checker does not look through
	# __overlay__, so it reports them as unnecessary. Everything else is on.
	$(DTC) -@ -Wno-avoid_unnecessary_addr_size -I dts -O dtb -o $@ $@.tmp
	@rm -f $@.tmp

.PHONY: all clean dtbo check
endif
