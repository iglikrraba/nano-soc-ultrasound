#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
#
# build_boot_stack.sh - reproduce the whole CPWC boot stack out of tree.
#
#   boot/build_boot_stack.sh            # everything
#   boot/build_boot_stack.sh uboot      # one stage: uboot|linux|driver|core1|c1_peek|rbf|script
#   boot/build_boot_stack.sh driver daemon   # as many stages as you like, in order
#
# Nothing in this script writes into soc-sources/ or into the git work tree.
# Every build product lands under $SOCK_BUILD (default
# /media/igli/externaldrive/soc-build), and the U-Boot source is a staged copy
# so the board BSP can be applied without dirtying the shared tree.
#
# Stages:
#   uboot   staged U-Boot 2026.07 + our Qsys BSP -> u-boot-with-spl.sfp
#   linux   linux-socfpga 6.12 out-of-tree + boot/linux-us.fragment
#           -> zImage, socfpga_cyclone5_de0_nano_soc.dtb (built with -@),
#              modules_prepare
#   driver  us_beamformer.ko against that exact kernel (vermagic must match)
#   daemon  us_daemon: display + ingest, static armhf, into $BOOT_OUT
#   core1   FreeRTOS image and the 512-byte release stub
#   c1_peek Core 1 post-mortem/release probe fingerprinted to that image
#   rbf     nano_soc_us.sof -> nano_soc_us.rbf (compressed) + uncompressed
#   script  boot/boot.cmd -> boot.scr (U-Boot script image)
#
# Parallelism stays at -j8: other worktrees are building on this machine.
set -eu

REPO=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
SOCK_BUILD=${SOCK_BUILD:-/media/igli/externaldrive/soc-build}
SOC_SOURCES=${SOC_SOURCES:-/media/igli/externaldrive/soc-sources}
QUARTUS_BIN=${QUARTUS_BIN:-/media/igli/externaldrive/quarts_lite_edition/quartus/bin}
CROSS=arm-linux-gnueabihf-
JOBS=${JOBS:-8}

UBOOT_SRC=$SOC_SOURCES/u-boot-socfpga
LINUX_SRC=$SOC_SOURCES/linux-socfpga
FREERTOS=$SOC_SOURCES/FreeRTOS-Kernel

STAGE=$SOCK_BUILD/uboot-src
UBOOT_OUT=$SOCK_BUILD/uboot
LINUX_OUT=$SOCK_BUILD/linux
DRIVER_SRC=$SOCK_BUILD/driver-src
DAEMON_SRC=$SOCK_BUILD/daemon-src
BOOT_OUT=$SOCK_BUILD/boot
CORE1_OUT=$SOCK_BUILD/core1
C1PEEK_SRC=$SOCK_BUILD/c1peek-src
BSP_OUT=$SOCK_BUILD/bsp
HANDOFF=$REPO/quartus/hps_isw_handoff/hps_subsys_hps_0

say() { printf '\n=== %s\n' "$*"; }

need() { test -e "$1" || { echo "missing: $1" >&2; exit 1; }; }

stage_uboot() {
	say "U-Boot: regenerate the BSP from the Quartus handoff"
	need "$HANDOFF/hps.xml"
	need "$HANDOFF/emif.xml"
	mkdir -p "$BSP_OUT"
	# cv_bsp_generator imports sibling modules, so it must run from its own
	# directory. Output goes to $BSP_OUT, never into the repo.
	(
		cd "$UBOOT_SRC/tools/cv_bsp_generator"
		python3 cv_bsp_generator.py -i "$HANDOFF" -o "$BSP_OUT"
	) 2>&1 | grep -v 'SyntaxWarning\|re\.\(match\|sub\|compile\)' || true
	for f in pll_config.h pinmux_config.h iocsr_config.h sdram_config.h; do
		need "$BSP_OUT/$f"
	done

	say "U-Boot: stage the source tree and apply the BSP"
	mkdir -p "$STAGE" "$UBOOT_OUT"
	rsync -a --delete --exclude .git "$UBOOT_SRC/" "$STAGE/"
	cp "$BSP_OUT"/*.h "$STAGE/board/terasic/de0-nano-soc/qts/"
	# Prove the build sees exactly our BSP and not a stock header.
	for f in pll_config.h pinmux_config.h iocsr_config.h sdram_config.h; do
		cmp "$BSP_OUT/$f" "$STAGE/board/terasic/de0-nano-soc/qts/$f"
	done
	# The SDR PLL must solve against the board's 25 MHz HPS_CLK1, not the
	# altera_hps default of 125 MHz: DENOM 0 / NUMER 31 -> 800 MHz VCO and
	# 400 MHz SDRAM, which is what the EMIF is timed for. This used to be a
	# warning because the handoff carried the 125 MHz solution; the root cause
	# is fixed in quartus/qsys/make_hps_subsys.tcl (REF_CLK_FREQ 25.0), so a
	# regression here is a hard error, not a note.
	for pat in 'CFG_HPS_SDRPLLGRP_VCO_DENOM 0' \
		   'CFG_HPS_SDRPLLGRP_VCO_NUMER 31' \
		   'CFG_HPS_CLK_SDRVCO_HZ 800000000'; do
		if ! grep -q "^#define $pat$" \
			"$STAGE/board/terasic/de0-nano-soc/qts/pll_config.h"; then
			echo "SDR PLL: '$pat' missing from pll_config.h" >&2
			echo "  the EMIF is timed for 400 MHz; refusing to build a" >&2
			echo "  preloader with a different SDRAM clock." >&2
			grep -n 'SDRPLLGRP_VCO\|CLK_SDRVCO_HZ' \
				"$STAGE/board/terasic/de0-nano-soc/qts/pll_config.h" >&2
			exit 1
		fi
	done

	say "U-Boot: build u-boot-with-spl.sfp"
	make -C "$STAGE" O="$UBOOT_OUT" ARCH=arm CROSS_COMPILE=$CROSS \
		socfpga_de0_nano_soc_defconfig >/dev/null
	# `fdt apply` is required by boot.cmd; the defconfig does not imply it.
	"$STAGE/scripts/config" --file "$UBOOT_OUT/.config" -e OF_LIBFDT_OVERLAY
	make -C "$STAGE" O="$UBOOT_OUT" ARCH=arm CROSS_COMPILE=$CROSS \
		olddefconfig >/dev/null
	grep -q '^CONFIG_OF_LIBFDT_OVERLAY=y' "$UBOOT_OUT/.config"
	make -C "$STAGE" O="$UBOOT_OUT" ARCH=arm CROSS_COMPILE=$CROSS \
		-j"$JOBS" u-boot-with-spl.sfp
	cp "$UBOOT_OUT/u-boot-with-spl.sfp" "$BOOT_OUT/"
	need "$BOOT_OUT/u-boot-with-spl.sfp"
}

build_linux() {
	say "Linux: socfpga_defconfig + boot/linux-us.fragment"
	mkdir -p "$LINUX_OUT" "$BOOT_OUT"
	make -C "$LINUX_SRC" O="$LINUX_OUT" ARCH=arm CROSS_COMPILE=$CROSS \
		socfpga_defconfig >/dev/null
	ARCH=arm CROSS_COMPILE=$CROSS "$LINUX_SRC/scripts/kconfig/merge_config.sh" \
		-m -O "$LINUX_OUT" "$LINUX_OUT/.config" "$REPO/boot/linux-us.fragment" \
		>/dev/null
	make -C "$LINUX_SRC" O="$LINUX_OUT" ARCH=arm CROSS_COMPILE=$CROSS \
		olddefconfig >/dev/null

	# Guard the two requirements whose absence is silent: OCRAM scrubbing and
	# a PREEMPT_NONE kernel would both "work" and then lose frames.
	# EDAC_ALTERA* cannot exist while CONFIG_RAS is off (drivers/edac/Kconfig
	# gates the whole menu on RAS), so assert both the cause and the absence.
	grep -q '^# CONFIG_RAS is not set' "$LINUX_OUT/.config" || \
		{ echo "fragment did not keep CONFIG_RAS off" >&2; exit 1; }
	if grep -Eq '^CONFIG_EDAC_ALTERA(=|_)' "$LINUX_OUT/.config"; then
		echo "EDAC_ALTERA is enabled in .config - OCRAM would be scrubbed" >&2
		exit 1
	fi
	grep -q '^CONFIG_PREEMPT=y' "$LINUX_OUT/.config" || \
		{ echo "fragment did not select CONFIG_PREEMPT" >&2; exit 1; }
	grep -q '^CONFIG_OF_OVERLAY=y' "$LINUX_OUT/.config"
	grep -q '^CONFIG_STMMAC_ETH=y' "$LINUX_OUT/.config"
	grep -q '^CONFIG_FPGA_MGR_SOCFPGA=y' "$LINUX_OUT/.config"

	say "Linux: zImage, dtbs (-@ so fdt apply resolves &intc), modules"
	# -@ puts __symbols__ in the base DTB. Without it `fdt apply` cannot
	# resolve the overlay's <&intc> phandle and boot.cmd aborts.
	#
	# `modules` as well as `modules_prepare`: the latter does not write
	# Module.symvers, and without it modpost reports every kernel symbol the
	# driver imports as "undefined" - including __stack_chk_fail, which is
	# exported. socfpga_defconfig has 11 =m modules, so this is minutes.
	make -C "$LINUX_SRC" O="$LINUX_OUT" ARCH=arm CROSS_COMPILE=$CROSS \
		DTC_FLAGS_socfpga_cyclone5_de0_nano_soc=-@ \
		-j"$JOBS" zImage dtbs modules_prepare modules

	cp "$LINUX_OUT/arch/arm/boot/zImage" "$BOOT_OUT/"
	cp "$LINUX_OUT/arch/arm/boot/dts/intel/socfpga/socfpga_cyclone5_de0_nano_soc.dtb" \
		"$BOOT_OUT/"
	need "$BOOT_OUT/zImage"
	need "$BOOT_OUT/socfpga_cyclone5_de0_nano_soc.dtb"
}

build_driver() {
	say "Driver: us_beamformer.ko against $LINUX_OUT"
	need "$LINUX_OUT/.config"
	# Copy the sources out of the work tree so kbuild's *.o and Module.symvers
	# never appear next to the tracked files. The layout is mirrored
	# (sw/hps/driver + sw/include) because the driver Makefile's
	# -I$(src)/../../include assumes it.
	rm -rf "$DRIVER_SRC"
	mkdir -p "$DRIVER_SRC/sw/hps"
	cp -a "$REPO/sw/hps/driver" "$DRIVER_SRC/sw/hps/driver"
	cp -a "$REPO/sw/include" "$DRIVER_SRC/sw/include"
	# Drop any host-built leftovers copied along with the source.
	find "$DRIVER_SRC/sw/hps/driver" \( -name '*.o' -o -name '*.ko' -o -name '*.mod*' \
		-o -name 'modules.order' -o -name 'Module.symvers' \) -delete
	# ccflags-y in the copied Makefile resolves ../../include to $DRIVER_SRC/sw/include.
	# `all` is the driver Makefile's invocation target; it re-enters kbuild with
	# modules. Calling `modules` directly would hit the non-kbuild branch.
	make -C "$DRIVER_SRC/sw/hps/driver" KDIR="$LINUX_OUT" ARCH=arm CROSS_COMPILE=$CROSS all
	cp "$DRIVER_SRC/sw/hps/driver/us_beamformer.ko" "$BOOT_OUT/"
	need "$BOOT_OUT/us_beamformer.ko"
}

build_daemon() {
	say "Daemon: us_daemon (static armhf) into $BOOT_OUT"
	# Same source-mirroring rule as the driver: build out of tree so no object
	# or binary lands next to the tracked sources.
	rm -rf "$DAEMON_SRC"
	mkdir -p "$DAEMON_SRC/sw/hps"
	cp -a "$REPO/sw/hps/app" "$DAEMON_SRC/sw/hps/app"
	cp -a "$REPO/sw/include" "$DAEMON_SRC/sw/include"
	# us_daemon includes core1_boot.h for struct core1_shared (halt_reason), so
	# the mirror has to carry sw/core1 as well: -I../../core1 resolves inside
	# $DAEMON_SRC, never back into the work tree.
	mkdir -p "$DAEMON_SRC/sw/core1"
	cp "$REPO"/sw/core1/*.h "$DAEMON_SRC/sw/core1/"
	(cd "$DAEMON_SRC/sw/hps/app" && rm -f us_daemon us_daemon_test \
		udp_ingest udp_ingest_test uapi_abi_test core1_load core1_load_test \
		us_daemon.arm us_daemon_test.arm)
	# -static for the same reason as udp_ingest/core1_loader: the host cross
	# toolchain's glibc is newer than any suite's, so a dynamic link is a trap.
	# The daemon's own Makefile already carries -pthread.
	make -C "$DAEMON_SRC/sw/hps/app" CXX="${CROSS}g++" \
		CXXFLAGS="-std=c++20 -O2 -g -Wall -Wextra -Wpedantic -Werror -static" \
		us_daemon
	mkdir -p "$BOOT_OUT"
	cp "$DAEMON_SRC/sw/hps/app/us_daemon" "$BOOT_OUT/"
	need "$BOOT_OUT/us_daemon"
}

build_core1() {
	say "Core 1: FreeRTOS image + release stub"
	# From scratch every time: us_csr_map.h and us_display_proto.h carry the
	# interrupt/pool contract, and a build directory from before -MMD -MP has
	# no .d files, so an incremental build can silently link an object built
	# against the old register layout. The image is small; correctness wins.
	rm -rf "$CORE1_OUT"
	mkdir -p "$CORE1_OUT"
	make -C "$REPO/sw/core1" FREERTOS_KERNEL="$FREERTOS" BUILD="$CORE1_OUT"
	cp "$CORE1_OUT/core1_stub.bin" "$CORE1_OUT/core1.bin" "$BOOT_OUT/"
	need "$BOOT_OUT/core1_stub.bin"
}

build_c1_peek() {
	say "c1_peek: static Core 1 probe into $BOOT_OUT"
	need "$CORE1_OUT/core1.bin"
	need "$CORE1_OUT/core1_stub.bin"
	# Same out-of-tree mirror as the driver and daemon: c1_peek.c bakes in
	# the image/stub CRCs, so the probe is built against the exact binaries
	# that go to /boot and refuses --release on any other build.
	rm -rf "$C1PEEK_SRC"
	mkdir -p "$C1PEEK_SRC/sw/hps" "$C1PEEK_SRC/sw/core1/build"
	cp -a "$REPO/sw/hps/tools" "$C1PEEK_SRC/sw/hps/tools"
	cp -a "$REPO/sw/include" "$C1PEEK_SRC/sw/include"
	cp "$REPO/sw/core1/mmu_core1.c" "$C1PEEK_SRC/sw/core1/"
	# c1_peek.c also includes core1_boot.h for the OCRAM layout, and the tools
	# Makefile puts ../../core1 on the include path; mirror every Core 1 header
	# exactly as the daemon stage does.
	cp "$REPO"/sw/core1/*.h "$C1PEEK_SRC/sw/core1/"
	cp "$CORE1_OUT/core1.bin" "$CORE1_OUT/core1_stub.bin" \
		"$C1PEEK_SRC/sw/core1/build/"
	make -C "$C1PEEK_SRC/sw/hps/tools" CROSS="$CROSS" STATIC=-static \
		BUILD="$C1PEEK_SRC/sw/core1/build"
	cp "$C1PEEK_SRC/sw/hps/tools/c1_peek" "$BOOT_OUT/"
	need "$BOOT_OUT/c1_peek"
}

build_rbf() {
	say "Bitstream: .sof -> .rbf (compressed and uncompressed)"
	need "$REPO/quartus/output_files/nano_soc_us.sof"
	mkdir -p "$BOOT_OUT"
	"$QUARTUS_BIN/quartus_cpf" -c -o bitstream_compression=on \
		"$REPO/quartus/output_files/nano_soc_us.sof" "$BOOT_OUT/nano_soc_us.rbf"
	"$QUARTUS_BIN/quartus_cpf" -c \
		"$REPO/quartus/output_files/nano_soc_us.sof" \
		"$BOOT_OUT/nano_soc_us_uncompressed.rbf"
	need "$BOOT_OUT/nano_soc_us.rbf"
}

build_dtbo() {
	say "Device-tree overlay: us_beamformer.dtbo"
	need "$LINUX_SRC/include/dt-bindings/interrupt-controller/arm-gic.h"
	cpp -E -nostdinc -undef -D__DTS__ -x assembler-with-cpp \
		-I"$LINUX_SRC/include" \
		-o "$BOOT_OUT/us_beamformer.dts.tmp" \
		"$REPO/sw/hps/driver/us_beamformer.dts"
	dtc -@ -Wno-avoid_unnecessary_addr_size -I dts -O dtb \
		-o "$BOOT_OUT/us_beamformer.dtbo" "$BOOT_OUT/us_beamformer.dts.tmp"
	rm -f "$BOOT_OUT/us_beamformer.dts.tmp"
	need "$BOOT_OUT/us_beamformer.dtbo"
}

build_script() {
	say "Boot script: boot/boot.cmd -> boot.scr"
	mkdir -p "$BOOT_OUT"
	mkimage -A arm -O linux -T script -C none -n "CPWC boot" \
		-d "$REPO/boot/boot.cmd" "$BOOT_OUT/boot.scr" >/dev/null
	mkimage -l "$BOOT_OUT/boot.scr"
}

summary() {
	say "Artifacts in $BOOT_OUT"
	ls -l "$BOOT_OUT"
	if [ -f "$BOOT_OUT/us_beamformer.ko" ]; then
		printf '\nvermagic: %s\n' \
			"$(modinfo -F vermagic "$BOOT_OUT/us_beamformer.ko" 2>/dev/null || \
			   strings "$BOOT_OUT/us_beamformer.ko" | grep -m1 '^vermagic=')"
	fi
	if [ -f "$LINUX_OUT/include/config/kernel.release" ]; then
		printf 'kernel release: %s\n' "$(cat "$LINUX_OUT/include/config/kernel.release")"
	fi
}

mkdir -p "$BOOT_OUT"

# One stage per argument, so "driver daemon" rebuilds exactly those two and
# "all" (or no argument) keeps the original behaviour.
if [ "$#" -eq 0 ]; then
	set -- all
fi
for stage in "$@"; do
	case $stage in
	uboot)  stage_uboot ;;
	linux)  build_linux ;;
	driver) build_driver ;;
	daemon) build_daemon ;;
	core1)  build_core1 ;;
	c1_peek) build_c1_peek ;;
	rbf)    build_rbf ;;
	dtbo)   build_dtbo ;;
	script) build_script ;;
	all)
		stage_uboot
		build_linux
		build_driver
		build_daemon
		build_core1
		build_c1_peek
		build_rbf
		build_dtbo
		build_script
		summary
		;;
	*) echo "usage: $0 [uboot|linux|driver|daemon|core1|c1_peek|rbf|dtbo|script|all] ..." >&2; exit 2 ;;
	esac
done
