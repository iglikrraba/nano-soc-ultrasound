# boot/ — SD-card boot stack for the CPWC beamformer

Everything needed to turn a DE0-Nano-SoC (5CSEMA4U23C6) into a board that boots
Linux **and** brings the fabric, the Core 1 stub and the device-tree overlay up
in the right order. Nothing in this directory programs hardware by itself:
`build_boot_stack.sh` only writes files, and the SD-card steps at the end are
commands for you to run after checking `lsblk`.

`AGENTS.md` rules still apply: no `quartus_pgm`, no JTAG, no writes to a block
device from a script.

## What is tracked here

| File | Purpose |
| --- | --- |
| `boot.cmd` | U-Boot script: FPGA → bridges → Core 1 stub → CPU1 release → kernel |
| `build_boot_stack.sh` | reproducible out-of-tree build of every artifact |
| `linux-us.fragment` | kernel config fragment on top of `socfpga_defconfig` |
| `README.md` | this file |

No binaries are committed. Every artifact lands in
`${SOCK_BUILD:-/media/igli/externaldrive/soc-build}/boot/`, outside the work
tree, so `git status` stays clean and no `.rbf`/`zImage`/`.dtb`/`.ko` ever enters
git history.

## Reproduce the whole stack

```sh
boot/build_boot_stack.sh              # all stages, -j8
boot/build_boot_stack.sh uboot        # one stage: uboot|linux|driver|core1|rbf|dtbo|script
```

Requirements: `arm-linux-gnueabihf-*` (kernel, U-Boot, driver),
`arm-none-eabi-*` (Core 1), `quartus_cpf`, `mkimage`, `dtc`, `cpp`, `python3`,
and the sources in `/media/igli/externaldrive/soc-sources/`.

Two isolation rules are enforced by the script:

* the U-Boot tree is **staged** (`$SOCK_BUILD/uboot-src`) and the BSP is applied
  to that copy; `soc-sources/u-boot-socfpga` is never modified;
* the driver sources are copied to `$SOCK_BUILD/driver-src/sw/...` before kbuild,
  so no `.o`/`.ko` appears next to the tracked files.

The BSP is regenerated from `quartus/hps_isw_handoff/hps_subsys_hps_0/` on every
run with `cv_bsp_generator.py`, then `cmp`-verified against what the build
consumes.

## Artifacts (built 2026-11-21)

| File | Size (B) | Source | Notes |
| --- | --- | --- | --- |
| `u-boot-with-spl.sfp` | 930,088 | U-Boot 2026.07 + our BSP | 4 × 64 KiB preloader + `u-boot.img` (667,944) |
| `zImage` | 6,576,848 | linux-socfpga 6.12.43 | release `6.12.43-g611cc4c36039` |
| `socfpga_cyclone5_de0_nano_soc.dtb` | 26,496 | same tree, built with `-@` | needs `__symbols__` for `fdt apply` |
| `us_beamformer.dtbo` | 1,603 | `sw/hps/driver/us_beamformer.dts` | overlay, compiled `-@` |
| `nano_soc_us.rbf` | 1,880,440 | `quartus_cpf -c … bitstream_compression=on` | compressed |
| `nano_soc_us_uncompressed.rbf` | 4,244,820 | `quartus_cpf -c` | for comparison/fallback |
| `core1.bin` | 15,312 | `sw/core1` | loaded by Linux (`core1_loader`), not by U-Boot |
| `core1_stub.bin` | 68 | `sw/core1` | linked at `0xFFFFFE00`, placed by U-Boot |
| `us_beamformer.ko` | 242,668 | `sw/hps/driver` | vermagic `6.12.43-g611cc4c36039 SMP preempt mod_unload ARMv7 p2v8` |
| `boot.scr` | 4,805 | `boot.cmd` via `mkimage` | 4,741 B data, data CRC `0x45682FF0` |

## SD card layout

The Cyclone V BootROM reads the preloader from a **raw partition of type `0xA2`**
("custom partition, no file system"); the MBR at LBA0 holds the partition table,
and the first preloader image sits at the start of that partition (TRM 30
p.A-13/A-14, Figure A-5, Table A-9). `u-boot-with-spl.sfp` already has the
4 × 64 KiB preloader form the ROM expects.

`boot.cmd` hardcodes `mmc 0:2`, so the **FAT partition must be partition 2** and
the rootfs partition 3:

```
Device      Start      End  Sectors  Size Type
/dev/sdX1    2048    10239     8192    4M A2   Altera SOCFPGA (raw, no FS)
/dev/sdX2   10240  1058815  1048576  512M b    W95 FAT32  (boot)  -> mmc 0:2
/dev/sdX3 1058816  ...          ...  ... 83   Linux ext4 (rootfs) -> mmcblk0p3
```

Create it with your partitioning tool of choice (`fdisk`: `n`, `t` = `a2` for
partition 1), then — **after re-checking the device name with `lsblk`, because
these commands destroy data**:

```sh
# 1. preloader + U-Boot into the A2 partition (not into the raw disk: the MBR stays)
sudo dd if=u-boot-with-spl.sfp of=/dev/sdX1 bs=64k conv=fsync

# 2. boot files on the FAT partition
sudo mount /dev/sdX2 /mnt
sudo cp zImage socfpga_cyclone5_de0_nano_soc.dtb us_beamformer.dtbo \
         nano_soc_us.rbf core1_stub.bin boot.scr /mnt/
sync

# 3. rootfs (ext4) on partition 3, plus core1.bin wherever you will pass it to
#    core1_loader:  core1_loader /boot/core1.bin
sudo cp core1.bin us_beamformer.ko /mnt2/boot/
```

U-Boot's distro boot finds `boot.scr` on the FAT partition and sources it.

## SW10 / MSEL on the DE0-Nano-SoC

`MSEL[4:0]` is set by DIP switch `SW10` (board manual p.12-13, Tables 3-1/3-2; see
`docs/board/README.md`):

| `MSEL[4:0]` | Mode | When to use it |
| --- | --- | --- |
| `00000` | FPP x16 | **this boot stack**: U-Boot programs the fabric from the SD card |
| `01010` (default) | FPP x32 | fabric programmed by Linux software, not by U-Boot |
| `10010` | AS | fabric from the EPCS/SPI configuration device |

**Bitstream compression does not change MSEL.** Compression is handled inside
the FPGA's configuration engine; it changes the file (1.88 MB instead of
4.24 MB) and nothing about the configuration scheme. If you want the
uncompressed image, rename `nano_soc_us_uncompressed.rbf` to `nano_soc_us.rbf`
on the card — `boot.cmd` loads that filename and does not care which form it is.
The same `00000` (FPP x16) setting covers both.

If `fpga load` fails, check SW10 first: a wrong MSEL makes the FPGA manager
report a configuration error and `boot.cmd` stops at step 1.

## What `boot.cmd` does, and why

| Step | Command | Address / register | Source |
| --- | --- | --- | --- |
| 1 | `fatload` + `dcache flush` + `fpga load 0` | RBF staged at `0x04000000` | — |
| 2 | `bridge enable 0x7` | — | `misc_gen5.c: do_bridge_reset()` |
| 3 | `fatload` + `cp.b` stub, zero GO word | stub `0xFFFFFE00`, GO `0xFFFFFCC0` | `sw/core1/core1_boot.h` |
| 4 | 8-byte jump at `0x0`, then release CPU1 | `0xFFD05010` bit 1 | TRM 03 p.4-17, p.4-25 |
| 5 | `fatload` kernel/dtb/dtb overlay, `fdt apply` | kernel `0x02000000`, fdt `0x01000000`, dtbo `0x00F00000` | — |
| 6 | `bootz` with `maxcpus=1` | — | AGENTS.md #9 |

Details that are easy to get wrong:

* `socfpga_load()` disables every bridge, resets the SDRAM FPGA port and the
  NIC-301 remap before programming. `bridge enable` restores the handoff values
  and then writes `SDR_CTRLGRP_STATICCFG.APPLYCFG` through
  `socfpga_sdram_apply_static_cfg()`, whose own comment states the rule: *"when
  applying the register setting, the CPU must not access SDRAM"*. That is why the
  bridge step runs before any larger DDR traffic and before the fabric is given
  its first command.
* The FPGA manager reads DDR through a bus master, not through the A9 cache, so
  `boot.cmd` flushes D-cache after `fatload` — the `socfpga` FPGA driver does not
  do it for you.
* The stub is copied to OCRAM and the GO word is zeroed **before** CPU1 is
  released: unwritten OCRAM is undefined, and a random `0x434F5245` would send
  CPU1 to `0xFFFF0000` before Linux has loaded an image there.
* CPU1 leaves reset at `0x00000000`, which after the BootROM remap is plain DDR.
  The 8-byte trampoline is an absolute jump, verified by assembling it:
  `e51ff004` (`ldr pc, [pc, #-4]`) followed by `0xFFFFFE00`.
* `mpumodrst` bit 1 is `0x1` at cold and warm reset and holds CPU1; writing 0
  releases it (TRM 03 p.4-25). CPU0's bit is 0 because CPU0 is running the
  script, so the full-word write cannot reset anything else.
* `maxcpus=1` keeps Linux out of the SMP bring-up path, which is the only place
  that writes `cpu1startaddr` (`0xFFD080C4`, TRM 05 p.6-56).

At U-Boot time nothing is at `0xFFFF0000`: that is the Core 1 image window, and
Linux fills it later. The U-Boot-time parking spot is the stub at `0xFFFFFE00`,
which waits in `WFE` for `CORE1_GO_MAGIC` and then branches to `0xFFFF0000`
(`sw/core1/README.md`). A U-Boot that parks CPU1 directly at `0xFFFF0000` would
also work — `_start` repeats the same GO handshake — but only after Linux has
written the image.

## Kernel configuration

`linux-us.fragment` is merged over `socfpga_defconfig` and enforced by the build
script with `grep` assertions:

* `CONFIG_RAS` is not set, so the EDAC menu (gated on `CONFIG_RAS` in
  `drivers/edac/Kconfig`) does not exist and `CONFIG_EDAC_ALTERA_OCRAM` cannot be
  built. That driver would scrub OCRAM behind Core 1's back and poke the ECC
  registers at `0xFFD08144`; disabling the DT node only stops it binding, so the
  config is stated explicitly AND the built `.config` is asserted free of any
  `CONFIG_EDAC_ALTERA*` symbol.
* `CONFIG_OF_OVERLAY=y`, `CONFIG_OF_CONFIGFS=y` — runtime overlay support on top
  of U-Boot's `fdt apply`.
* `CONFIG_STMMAC_ETH=y`, `CONFIG_MICREL_PHY=y`, `CONFIG_MICREL_KSZ90X1_PHY=y` —
  the board's KSZ9031RN on EMAC1 (`0xFF702000`).
* `CONFIG_FPGA=y`, `CONFIG_FPGA_MGR_SOCFPGA=y`, `CONFIG_FPGA_BRIDGE=y`.
* `CONFIG_HIGH_RES_TIMERS=y`, `CONFIG_PREEMPT=y`, `CONFIG_NO_HZ_IDLE=y` — the
  fabric interrupts once per frame (15.7 ms at `N_pw=1`), so the ingest thread
  must not wait for a 10 ms tick.

The base DTB must be compiled with `-@`; the build passes
`DTC_FLAGS_socfpga_cyclone5_de0_nano_soc=-@` so the overlay's `<&intc>` phandle
resolves. Verified by applying the overlay to the built DTB with `fdtoverlay`:
`cpu@1`, `sram@ffff0000` and `ocram-ecc@ffd08144` end up `disabled`, EMAC1 and
`beamformer@ff200000` end up `okay`, and `reserved-memory` gains the 8 MiB
`no-map` pool at `0x3F000000`.

`us_beamformer.ko` is built against this exact tree, so its vermagic is
`6.12.43-g611cc4c36039 SMP preempt mod_unload ARMv7 p2v8`, identical to the
`zImage` release.

## Open risk before the first DDR3 access: the SDR PLL value

`cv_bsp_generator.py` turns the handoff's `<pll>` block (`PLL_MEM_CLK_MULT 31`,
`DIV 4`) into `CFG_HPS_SDRPLLGRP_VCO_DENOM 4 / NUMER 31` with the 25 MHz
HPS_CLK1, i.e. a 160 MHz VCO and — with the generator's hardcoded
`DDRDQSCLK_CNT = 1` — an **80 MHz SDRAM clock**. The EMIF in the same handoff is
timed for **400 MHz** (`PLL_MEM_CLK_FREQ 400.0`, `AFI_RATE_RATIO 1`,
`HALF_RATE 0`, 2.500 ns sampling clock, `TREFI 3120` = 7.8 µs at 2.5 ns), and the
DE0-Nano-SoC reference `qts/pll_config.h` uses `DENOM 0 / NUMER 31` (800 MHz VCO
→ 400 MHz). The 31/4 pair only makes sense against the 125 MHz reference declared
in the generated `hps_sdram_pll.sv` (125 × 32/5 = 800).

The build script prints a warning when it sees `DENOM 4`. The BSP is applied
verbatim on purpose: it is what Quartus produced, and the point of this stack is
to test it. Confirm on the board before trusting the DDR (Clock Manager base
`0xFFD04000`; SDRAM PLL group at offset `0xC0`, TRM 02 p.3-65 and p.3-68):

```
md.l 0xFFD040C0 1     # SDR PLL vco: denom = bits [21:16], numer = bits [15:3]
md.l 0xFFD040C8 1     # SDR PLL ddrdqsclk: cnt = bits [8:0]
```

The BSP as generated programs `0x000400F9` (denom 4, numer 31, PLL enabled) and
`ddrdqsclk = 1`, i.e. `25 MHz / 5 × 32 / 2 = 80 MHz`. A 400 MHz SDRAM clock needs
`denom 0`, `numer 31` (`0x000000F9`, 800 MHz VCO, then `/2`) with `cnt 1` — which
is exactly what the board's stock `qts/pll_config.h` has. If the read-back is
`0x000400F9`, DDR3 init will hang or calibrate wrong; the fix is two lines in the
generated `pll_config.h` (`VCO_DENOM 0`, `VCO_NUMER 31`), not a code change.

## Verification performed on the built artifacts

```sh
file u-boot-with-spl.sfp zImage *.dtb *.dtbo *.rbf us_beamformer.ko boot.scr
mkimage -l boot.scr                       # CPWC boot, ARM Linux Script, 4,741 B
fdtoverlay -i <dtb> -o /tmp/merged.dtb us_beamformer.dtbo
fdtget /tmp/merged.dtb /cpus/cpu@1 status                # disabled
fdtget /tmp/merged.dtb /soc/sram@ffff0000 status         # disabled
fdtget /tmp/merged.dtb /soc/ethernet@ff702000 status     # okay
strings us_beamformer.ko | grep ^vermagic                # 6.12.43-g611cc4c36039 ...
```

The BSP really is in the SPL: `u-boot-spl.bin` contains exactly one word
`0x000400F8` (SDR_VCO_BASE for `DENOM 4`, `NUMER 31`) at offset `0xba80`, inside
`cm_default_cfg`. A stock DE0-Nano-SoC BSP would give `0x000000F8` there.

## Not done here

Nothing writes an SD card automatically, nothing programs flash, and no JTAG or
`quartus_pgm` is used. Partitioning the card and the `dd` above are manual steps.
