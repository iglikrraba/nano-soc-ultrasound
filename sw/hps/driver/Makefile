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

dtb: us_beamformer.dtb

us_beamformer.dtb: us_beamformer.dts
	# -@ keeps the base tree's labels so the overlay can reference &intc.
	dtc -@ -I dts -O dtb -o $@ $<

.PHONY: all clean dtb
endif
