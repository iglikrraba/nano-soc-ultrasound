# SPDX-License-Identifier: GPL-2.0-only
#
# c1_peek: static Core 1 bring-up / post-mortem probe for the board.
#
#   make -C sw/hps/tools          # cross build, fingerprints from sw/core1/build
#   CROSS=cc make -C sw/hps/tools # host build, for the C1_PEEK_MEM simulator
#   make -C sw/hps/tools check    # host smoke test against a sparse memory file
#
# The image and stub CRCs are baked in so the probe can refuse to poke CPU1
# when OCRAM holds a different build (see --release/--go). They are computed
# from sw/core1/build/{core1.bin,core1_stub.bin} at build time.
CROSS   ?= arm-linux-gnueabihf-
CC      := $(CROSS)gcc
STATIC  ?= -static
BUILD   ?= ../../core1/build
ROOT    := ../../..
CFLAGS  ?= -O2 -Wall -Wextra -Werror -I $(ROOT)/sw/include -I $(ROOT)/sw/core1

FP      = $(shell python3 -c 'import sys,zlib;d=open(sys.argv[1],"rb").read();print("0x%x 0x%08xu"%(len(d),zlib.crc32(d)&0xffffffff))' $(1))

.PHONY: all check clean
all: c1_peek

c1_peek: c1_peek.c $(BUILD)/core1.bin $(BUILD)/core1_stub.bin
	@set -- $(call FP,$(BUILD)/core1.bin); il=$$1; ic=$$2; \
	 set -- $(call FP,$(BUILD)/core1_stub.bin); sl=$$1; sc=$$2; \
	 echo "image $$il crc $$ic, stub $$sl crc $$sc"; \
	 $(CC) $(STATIC) $(CFLAGS) -DIMG_LEN=$$il -DIMG_CRC32=$$ic \
		-DSTUB_LEN=$$sl -DSTUB_CRC32=$$sc \
		-o $@ c1_peek.c $(ROOT)/sw/core1/mmu_core1.c

# Host smoke test: the same source against a sparse 4 GiB memory image with the
# shared block populated. Proves the verdict path reads a live block instead of
# reporting a contradiction, and that halt_reason wins over a published 'USTK'.
check: c1_peek_host
	python3 c1_peek_check.py ./c1_peek_host

c1_peek_host: c1_peek.c
	$(CC) $(STATIC) $(CFLAGS) -DIMG_LEN=0 -o $@ c1_peek.c \
		$(ROOT)/sw/core1/mmu_core1.c

clean:
	rm -f c1_peek c1_peek_host
