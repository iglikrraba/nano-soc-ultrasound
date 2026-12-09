# SPDX-License-Identifier: GPL-2.0-only
#
# boot.cmd - U-Boot script for the CPWC beamformer boot stack.
#
# Compiled by boot/build_boot_stack.sh into boot.scr:
#   mkimage -A arm -O linux -T script -C none -n "CPWC boot" -d boot.cmd boot.scr
#
# U-Boot's distro boot finds boot.scr on the FAT partition (partition 2) and
# sources it, so this file is the whole boot policy: fabric first, Core 1 parked
# in its stub second, kernel last. Nothing here writes to the SD card.
#
# Physical addresses used below, and where they come from:
#
#   0x00000000  DDR3 base            TRM 01 p.2-17 (MPU sees DRAM from 0)
#   0xFFFF0000  OCRAM base, 64 KiB   TRM 12 p.13-4, Table 13-1
#   0xFFFFFE00  Core 1 release stub  sw/core1/core1_boot.h (CORE1_STUB_ADDR)
#   0xFFFFFCC0  Core 1 GO word       sw/core1/core1_boot.h (CORE1_GO_WORD_ADDR)
#   0xFFD05010  rstmgr.mpumodrst     TRM 03 p.4-17 (offset table), p.4-24/25 (fields)
#
# The five DDR staging addresses are ours. fpgadata (0x04000000), stubaddr
# (0x03000000), kernel_addr_r (0x02000000) and fdt_addr_r (0x01000000) are
# 16 MiB apart; overlayaddr (0x00F00000) is only 1 MiB below the base DTB, so
# the dtbo is bounded by that window below, not by a 16 MiB gap. All of them
# sit below the 0x3F000000 pool carve-out.

echo "== CPWC: 1/6 FPGA bitstream"
setenv fpgadata  0x04000000
fatload mmc 0:2 ${fpgadata} nano_soc_us.rbf
if test $? -ne 0; then echo "FATAL: nano_soc_us.rbf not loaded"; exit 1; fi
# The FPGA manager reads DDR through the F2S path, not through the A9 cache.
# fatload leaves the image possibly dirty in D-cache, so flush before handing
# the buffer to hardware. This is the one cache operation the path cannot do
# for itself (drivers/fpga/socfpga_gen5.c has no flush).
dcache flush
fpga load 0 ${fpgadata} ${filesize}
if test $? -ne 0; then echo "FATAL: fpga load failed (SW10 MSEL must select FPP)"; exit 1; fi

# `bridge enable` is do_bridge_reset(1, mask) in
# arch/arm/mach-socfpga/misc_gen5.c: it restores SYSMGR_FPGAINFGRP_MODULE,
# writes back the preloader's SDRAM FPGAPORTRST handoff and pulses
# SDR_CTRLGRP_STATICCFG.APPLYCFG, then releases BRGMODRST and re-applies the
# NIC-301 remap. The APPLYCFG store is executed from one i-cache line
# (socfpga_sdram_apply_static_cfg()) because the CPU must not read SDRAM around
# it; the script's half of that contract is that no FPGA master is using SDRAM
# yet, true here because the fabric was just configured and no F2S master has
# been started. FPGAPORTRST and APPLYCFG are only touched when the preloader
# handed off a non-zero value, which it does (0x311 for this board,
# CFG_HPS_SDR_CTRLCFG_FPGAPORTRST in board/terasic/de0-nano-soc/qts/
# sdram_config.h). Mask 0x7 = H2F (bit 0) + LWH2F (bit 1) + F2H (bit 2); F2S is
# not a bridge bit, it is the FPGAPORTRST reset above.
echo "== CPWC: 2/6 bridges on, DDR idle"
bridge enable 0x7

echo "== CPWC: 3/6 Core 1 release stub"
setenv stubaddr 0x03000000
fatload mmc 0:2 ${stubaddr} core1_stub.bin
if test $? -ne 0; then echo "FATAL: core1_stub.bin not loaded"; exit 1; fi
# ${filesize} is a bare hex string (env_set_hex uses "%lx"), so it has to be
# prefixed for `test`: without 0x, a value like "300" is read as decimal 300.
if test 0x${filesize} -gt 0x200; then
	echo "FATAL: core1_stub.bin is 0x${filesize} B; the stub window is 0x200"
	exit 1
fi
cp.b ${stubaddr} 0xFFFFFE00 ${filesize}
# Zero the GO word first: unwritten OCRAM is undefined, and a random 0x434F5245
# would send CPU1 into 0xFFFF0000 before the Linux loader has put an image
# there. The stub parks in WFE on any non-magic value.
mw.l 0xFFFFFCC0 0x00000000
dcache flush

echo "== CPWC: 4/6 CPU1 trampoline and release"
# CPU1 comes out of mpumodrst at address 0x00000000, which after the BootROM
# remap is plain DDR, not the BootROM. Park an 8-byte absolute jump there:
#   e51ff004  ldr pc, [pc, #-4]     ; PC reads as 0x8, so this loads [0x4]
#   fffffe00  .word 0xFFFFFE00      ; -> the release stub
# Verified with arm-linux-gnueabihf-as + objdump, bytes 04 f0 1f e5 00 fe ff ff.
# Writing it here, before bootz, is safe: Linux is free to reuse low RAM later
# and CPU1 has already left by then.
mw.l 0x00000000 0xE51FF004
mw.l 0x00000004 0xFFFFFE00
dcache flush
# rstmgr.mpumodrst (0xFFD05010) holds five independent module resets (TRM 03
# p.4-24/25): bit 0 cpu0, bit 1 cpu1, bit 2 wds, bit 3 scuper (SCU, interrupt
# controller, global timer, both private timers, watchdogs), bit 4 l2. Only
# cpu1 is reset by a warm reset, so after a warm reboot bits 2-4 can still be
# holding what the previous life asserted; writing 0 to the whole word would
# then de-assert the SCU, GIC and L2 before software has re-initialised them.
# Clear bit 1 alone instead: setexpr's `*addr` operand reads the register into
# a variable, the mask drops only cpu1, and mw puts every other field back
# verbatim. setexpr and mw are both default-y in U-Boot and the DE0-Nano
# defconfig disables neither.
setexpr mpumodrst *0xFFD05010
setexpr mpumodrst ${mpumodrst} '&' 0xFFFFFFFD
mw.l 0xFFD05010 ${mpumodrst}

echo "== CPWC: 5/6 kernel, DTB, overlay"
setenv kernel_addr_r 0x02000000
setenv fdt_addr_r    0x01000000
setenv overlayaddr   0x00F00000
setenv bootargs "console=ttyS0,115200n8 root=/dev/mmcblk0p3 rw rootwait maxcpus=1 panic=10 loglevel=7"
fatload mmc 0:2 ${kernel_addr_r} zImage
if test $? -ne 0; then echo "FATAL: zImage not loaded"; exit 1; fi
fatload mmc 0:2 ${fdt_addr_r} socfpga_cyclone5_de0_nano_soc.dtb
if test $? -ne 0; then echo "FATAL: dtb not loaded"; exit 1; fi
fatload mmc 0:2 ${overlayaddr} us_beamformer.dtbo
if test $? -ne 0; then echo "FATAL: us_beamformer.dtbo not loaded"; exit 1; fi
# overlayaddr (0x00F00000) to fdt_addr_r (0x01000000) is 1 MiB. A dtbo at or
# past that would be overwritten by the base DTB before `fdt apply` reads it.
if test 0x${filesize} -ge 0x100000; then
	echo "FATAL: us_beamformer.dtbo is 0x${filesize} B; the overlay window is 0x100000"
	exit 1
fi
fdt addr ${fdt_addr_r}
fdt resize 8192
if fdt apply ${overlayaddr}; then
    echo "   overlay applied (pool, OCRAM, cpu@1, EMAC1, CSR node)"
else
    echo "FATAL: fdt apply failed - base dtb built without -@ symbols?"
    exit 1
fi

echo "== CPWC: 6/6 bootz"
bootz ${kernel_addr_r} - ${fdt_addr_r}
