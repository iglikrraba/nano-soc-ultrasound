# boot/ — SD-card boot stack for the CPWC beamformer

Everything needed to turn a DE0-Nano-SoC (5CSEMA4U23C6) into a board that boots
Linux **and** brings the fabric, the Core 1 stub and the device-tree overlay up
in the right order. Nothing in this directory programs hardware by itself:
`build_boot_stack.sh` only writes files, and the SD-card steps at the end are
commands for you to run after checking `lsblk`.

Hardware safety rules still apply: no `quartus_pgm`, no JTAG, no writes to a
block device from a script (see `CONTRIBUTING.md`).

## What is tracked here

| File | Purpose |
| --- | --- |
| `boot.cmd` | U-Boot script: FPGA → bridges → Core 1 stub → CPU1 release → kernel |
| `build_boot_stack.sh` | reproducible out-of-tree build of every artifact |
| `mk_rootfs.sh` | minimal Debian `armhf` rootfs tarball, pre-populated for bring-up |
| `linux-us.fragment` | kernel config fragment on top of `socfpga_defconfig` |
| `README.md` | this file |

No binaries are committed. Every artifact lands in
`${SOCK_BUILD:-/media/igli/externaldrive/soc-build}/boot/`, and the rootfs
tarball in `${SOCK_BUILD}/rootfs/`, outside the work tree, so `git status` stays
clean and no `.rbf`/`zImage`/`.dtb`/`.ko`/`.tar` ever enters git history.

## Reproduce the whole stack

```sh
boot/build_boot_stack.sh              # all stages, -j8
boot/build_boot_stack.sh uboot        # one stage: uboot|linux|driver|daemon|core1|rbf|dtbo|script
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

## Artifacts (A1–A5 rebuild 2026-12-13; SPL/U-Boot from 2026-11-23)

| File | Size (B) | Source | Notes |
| --- | --- | --- | --- |
| `u-boot-with-spl.sfp` | 930,088 | U-Boot 2026.07 + our BSP | 4 × 64 KiB preloader + `u-boot.img` (667,944) |
| `zImage` | 6,576,848 | linux-socfpga 6.12.43 | release `6.12.43-g611cc4c36039` |
| `socfpga_cyclone5_de0_nano_soc.dtb` | 26,496 | same tree, built with `-@` | needs `__symbols__` for `fdt apply` |
| `us_beamformer.dtbo` | 1,603 | `sw/hps/driver/us_beamformer.dts` | overlay, compiled `-@` |
| `nano_soc_us.rbf` | 2,001,200 | `quartus_cpf -c … bitstream_compression=on` | compressed A1–A5 fit, sha256 `85e3e97f…` (ADR-0003 amendment 2026-12-12); FAT **p2** |
| `nano_soc_us_uncompressed.rbf` | 4,244,820 | `quartus_cpf -c` | for comparison/fallback |
| `core1.bin` | 24,596 | `sw/core1` (wall/lumen tracker) | crc32 `0x2d817b93`, sha256 `cf917cca…`; loaded by Linux (`core1_loader`), not by U-Boot |
| `core1_stub.bin` | 68 | `sw/core1` | linked at `0xFFFFFE00`, placed by U-Boot; FAT **p2** |
| `us_beamformer.ko` | 287,788 | `sw/hps/driver` | vermagic `6.12.43-g611cc4c36039 SMP preempt mod_unload ARMv7 p2v8` |
| `us_daemon` | 1,884,960 | `sw/hps/app` (`build_boot_stack.sh daemon`) | static armhf, sha256 `e9987221…`; display/control daemon |
| `c1_peek` | 488,764 | `build_boot_stack.sh c1_peek` (part of `all`) | static armhf, CRC-baked against this `core1.bin`/`core1_stub.bin`; Core 1 post-mortem; `--release` is manual hung-core recovery (ADR-0005 A1) |
| `boot.scr` | 6,313 | `boot.cmd` via `mkimage` | sha256 `2887e3c0…`; 64 B U-Boot header + 6,249 B data (6,241 B script); U-Boot loads it from FAT **p2** |

> The rootfs tarball was rebuilt on 2026-12-16 in the documented
> `debian:trixie` container from a freshly staged tree: it carries the fixed
> `us-beamformer.service` (one Core 1 release, no `c1_peek --release`), the
> `0x2d817b93` Core 1 image, `c1_peek` `1f978504…`, the current driver and
> `us_daemon` (`e9987221…`: it seeds `n_pw_`/`debug_x2_`/`gain_shift_` from
> `GET_INFO` at start). SHA-256
> `22417de4f0d128d0d0e595524865a10c5368bbd7a2bc98f2a15a7a90b2e3a756`.
> `boot.scr` and the `.rbf` are **p2 (FAT)** artifacts, so they are not inside
> the p3 rootfs tar; stage them on the FAT partition. `mk_rootfs.sh` accepts
> both the merged-/usr trixie (`usr/sbin/init`) and the older `sbin/init`
> layout.

`boot/mk_rootfs.sh` adds, in `${SOCK_BUILD}/rootfs/`:

| File | Size (B) | Notes |
| --- | --- | --- |
| `debian-trixie-armhf.tar` | 202,739,200 | minimal Debian trixie armhf rootfs, sha256 `22417de4…`; built 2026-12-16 in the container |
| `debian-trixie-armhf.tar.manifest` | 1,094 | package list, IP, sha256 of the tarball |

and these cross-built bring-up binaries inside it (all `-static`, so the tar
outlives a suite change):

| Path in rootfs | Size (B) |
| --- | --- |
| `/usr/local/bin/udp_ingest` | 1,005,960 |
| `/usr/local/bin/cpwc_neon.arm` | 641,472 |
| `/usr/local/bin/core1_loader` | 538,504 |
| `/usr/local/bin/setup_rt_ingest.sh` | 1,724 |
| `/usr/local/bin/us_daemon` | 1,884,960 |
| `/root/c1_peek`, `/usr/local/bin/c1_peek` | `build_boot_stack.sh c1_peek` (fingerprinted to the deployed image) |

## SD card layout

The Cyclone V BootROM reads the preloader from a **raw partition of type `0xA2`**
("custom partition, no file system"); the MBR at LBA0 holds the partition table,
and the first preloader image sits at the start of that partition (TRM 30
p.A-13/A-14, Figure A-5, Table A-9). `u-boot-with-spl.sfp` already has the
4 × 64 KiB preloader form the ROM expects.

`boot.cmd` hardcodes `mmc 0:2`, so the **FAT partition must be partition 2** and
the rootfs partition 3 (`bootargs` passes `root=/dev/mmcblk0p3`):

```
Device      Start      End  Sectors  Size Type
/dev/sdX1    2048    10239     8192    4M A2   Altera SOCFPGA (raw, no FS)
/dev/sdX2   10240  1058815  1048576  512M  b   W95 FAT32  (boot)  -> mmc 0:2
/dev/sdX3 1058816  ...          ...  ...  83   Linux ext4 (rootfs) -> mmcblk0p3
```

### Step by step (spare card, nothing on it you want)

Everything below is a manual step on purpose: no script in this repository
writes a block device (see `CONTRIBUTING.md`). **Check the device name with `lsblk` first
and substitute it for `/dev/sdX`.** On a 8 GB or larger card, give the rootfs
the rest of the device.

```sh
# 0. Identify the card. /dev/sdX must be the card, not your system disk.
lsblk -o NAME,SIZE,TYPE,MODEL,TRAN

# 1. One MBR table with three primary partitions.
sudo sfdisk /dev/sdX <<'EOF'
label: dos
start=2048,  size=8192,   type=a2
start=10240, size=1048576, type=b
start=1058816, type=83
EOF

# 2. Formats: FAT32 boot, ext4 root, no filesystem on the A2 partition.
sudo mkfs.vfat -F 32 -n us-boot  /dev/sdX2
sudo mkfs.ext4 -L us-rootfs     /dev/sdX3

# 3. Preloader + U-Boot into the A2 partition (not into the raw disk: the MBR
#    stays). u-boot-with-spl.sfp is exactly 4 x 64 KiB + u-boot.img.
cd /media/igli/externaldrive/soc-build/boot
sudo dd if=u-boot-with-spl.sfp of=/dev/sdX1 bs=64k conv=fsync

# 4. Boot files on the FAT partition. nano_soc_us.rbf is the *compressed* one.
sudo mount /dev/sdX2 /mnt
sudo cp zImage socfpga_cyclone5_de0_nano_soc.dtb us_beamformer.dtbo \
         nano_soc_us.rbf core1_stub.bin boot.scr /mnt/
sync
sudo umount /mnt

# 5. Rootfs: extract the tarball boot/mk_rootfs.sh produced.
sudo mount /dev/sdX3 /mnt
sudo tar -xpf /media/igli/externaldrive/soc-build/rootfs/debian-trixie-armhf.tar -C /mnt
sync
sudo umount /mnt
```

U-Boot's distro boot finds `boot.scr` on the FAT partition and sources it. The
kernel then mounts `mmcblk0p3` read-write and starts `systemd`; the rootfs
already carries `/boot/us_beamformer.ko`, `/boot/us_beamformer.dtbo`,
`/boot/core1.bin`, `/boot/core1_stub.bin` and the five bring-up binaries in
`/usr/local/bin/`.

## SW10 / MSEL on the DE0-Nano-SoC

`MSEL[4:0]` is set by DIP switch `SW10` (board manual p.12-13, Tables 3-1/3-2;
`docs/ARCHITECTURE.md`). The FPGA manager's own table is authoritative for what
each value means: **TRM FPGA Manager p.5-5, Table 5-1** (`Compression`,
`MSEL[4:0]`, `cfgwdth`, `cdratio`).

| `MSEL[4:0]` | Scheme | Compression | `cfgwdth`/`cdratio` | Image to put on the card |
| --- | --- | --- | --- | --- |
| `00000` | FPP ×16, Fast | **disabled** | 0 / 1 | `nano_soc_us_uncompressed.rbf` **only** |
| `00010` | FPP ×16, Fast | enabled | 0 / 4 | compressed, 16-bit path |
| `01000` | FPP ×32, Fast | **disabled** | 1 / 1 | uncompressed, 32-bit path |
| **`01010`** (factory default) | FPP ×32, Fast | **enabled** | 1 / 8 | **`nano_soc_us.rbf`** |

So the two combinations this repository ships are:

* **`01010` (the DE0-Nano-SoC factory default) + `nano_soc_us.rbf`** — the
  configuration this boot stack is built for. Compression is part of the MSEL
  encoding, not a property of the file, and U-Boot's `socfpga_gen5.c`
  `fpgamgr_program_init()` reads MSEL and sets `CFGWDTH` and `CDRATIO` from it
  (`msel & 0x8` selects 32-bit; `msel[1:0] == 2` selects x8), so `fpga load`
  works directly.
* **`00000` + `nano_soc_us_uncompressed.rbf`** — also valid, but *uncompressed
  only*: FPP ×16 has compression disabled in that MSEL encoding
  (`00010` would be the compressed 16-bit row). A compressed RBF on `00000`
  fails configuration.

The earlier revision of this file said `00000` was the setting for this boot
stack. That was wrong: it is the FPP ×16 row, and it only accepts the
uncompressed image. Leave `SW10` at its factory default `01010` and use the
compressed RBF.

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
| 6 | `bootz` with `maxcpus=1` | — | CONTRIBUTING.md #9 |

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
(`sw/README.md`, Core 1 image section). A U-Boot that parks CPU1 directly at `0xFFFF0000` would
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

## SDR PLL: root-caused and fixed in the generator

The handoff used to say `PLL_MEM_CLK_MULT 31 / DIV 4`, which
`cv_bsp_generator.py` turns into `CFG_HPS_SDRPLLGRP_VCO_DENOM 4 / NUMER 31`:
`25 MHz / 5 × 32 = 160 MHz` VCO and, with `DDRDQSCLK_CNT = 1`, an **80 MHz
SDRAM clock** — while the EMIF in the same handoff is timed for **400 MHz**
(`PLL_MEM_CLK_FREQ 400.0`, `AFI_RATE_RATIO 1`, `HALF_RATE 0`, 2.500 ns sampling
clock, `TREFI 3120` = 7.8 µs at 2.5 ns).

The cause was not the handoff. `altera_hps`'s **`REF_CLK_FREQ` defaults to
125.0 MHz** and the EMIF PLL solver believes it: `125 × 32 / 5 = 800 MHz` VCO is
a correct solution *for a 125 MHz reference*, which this board does not have.
The DE0-Nano-SoC drives 25 MHz into `HPS_CLK1` (`PIN_E20`; board manual p.22,
Table 3-5). `quartus/qsys/make_hps_subsys.tcl` now sets

```tcl
set_instance_parameter_value hps_0 REF_CLK_FREQ 25.0
```

and the same solver emits `PLL_MEM_CLK_MULT 31 / DIV 0` → `25 × 32 = 800 MHz`
VCO → 400 MHz SDRAM, i.e. `DENOM 0 / NUMER 31`. `hps_subsys.qsys` regenerates
byte-identically apart from that one parameter, so the fix is a single declared
fact, not a patch to a generated file.

The build script no longer warns about `DENOM 4`; it fails if the generated
`pll_config.h` is not `DENOM 0 / NUMER 31`. Confirm on the board anyway (Clock
Manager base `0xFFD04000`; SDRAM PLL group at offset `0xC0`, TRM 02 p.3-65 and
p.3-68):

```
md.l 0xFFD040C0 1     # SDR PLL vco: denom = bits [21:16], numer = bits [15:3]
md.l 0xFFD040C8 1     # SDR PLL ddrdqsclk: cnt = bits [8:0]
```

Expected after the preloader runs: `0x000000FA` (denom 0, numer 31, PLL enabled)
and `ddrdqsclk = 1`, i.e. `25 MHz × 32 / 2 = 400 MHz`. `0x000400FA` would mean
80 MHz and a DDR3 problem — that value no longer exists in any artifact this
tree produces.

## Root filesystem (`mk_rootfs.sh`)

`boot/mk_rootfs.sh` builds a minimal Debian `armhf` rootfs tarball, without root
and without writing a block device:

```sh
boot/mk_rootfs.sh                      # Debian trixie (default)
SUITE=bookworm boot/mk_rootfs.sh       # same builder, bookworm packages
ROOT_PASSWORD=… boot/mk_rootfs.sh      # console/ssh password (default: usbeamformer)
```

It uses `mmdebstrap --mode=unshare` (user namespaces + chroot) so no `sudo` is
needed. If `mmdebstrap` is not installed, the script fetches its `.deb` into
`${SOCK_BUILD}/tools/` and unpacks it there — still no root, no `apt install`.
It refuses to start unless `/proc/sys/fs/binfmt_misc/qemu-arm` is registered,
because that is how the armhf package maintainer scripts execute.

Output: `${SOCK_BUILD}/rootfs/debian-<suite>-armhf.tar` plus a `.manifest`.

The rootfs contains:

| Path | What |
| --- | --- |
| `boot/us_beamformer.ko` | driver, vermagic-matched to `zImage` |
| `boot/us_beamformer.dtbo` | overlay (`fdt apply`ed by U-Boot; also loadable at runtime) |
| `boot/core1.bin`, `boot/core1_stub.bin` | Core 1 image and OCRAM release stub |
| `lib/firmware/core1.bin` | the same image where a firmware lookup expects it |
| `usr/local/bin/core1_loader` | writes `core1.bin` to `0xFFFF0000`, sets the GO word |
| `usr/local/bin/c1_peek` | Core 1 post-mortem; `--release` is manual hung-core recovery only (resets `mpumodrst[1]`; never after `core1_loader`, ADR-0005 A1) |
| `usr/local/bin/udp_ingest` | MTU-1500 `recvmmsg()` ingest; `--selftest` covers 15 cases |
| `usr/local/bin/cpwc_neon.arm` | NEON Q26.6 compounding kernel, for the A9 |
| `usr/local/bin/setup_rt_ingest.sh` | CPU affinity / scheduling for the ingest thread |
| `usr/local/bin/us_daemon` | display/control daemon: UDP RF ingest -> TCP+UDP frame stream |
| `etc/network/interfaces` | loopback only; sources `interfaces.d/*` |
| `etc/network/interfaces.d/us-beamformer` | static `end0`/`eth0` `192.168.10.2/24`, gateway `192.168.10.1` |
| `etc/sysctl.d/99-us-beamformer.conf` | `rmem_max = 8388608`, `rmem_default = 4194304` |
| `etc/systemd/system/us-beamformer.service` | loads the module, releases Core 1 on cold boot, runs `us_daemon` |
| `root/install_on_board.sh` | re-applies all of the above to a running rootfs (no re-image) |
| `etc/ssh/sshd_config.d/10-us-bringup.conf` | root password login on the bench link |

`udev`, `ifupdown` and `systemd` are installed: Debian's default network stack
is ifupdown. Trixie names the Cyclone V EMAC `end0` (systemd predictable
names) while older images and the runbook below say `eth0`, so the fragment
carries both with `allow-hotplug`; ifupdown brings up the name that exists and
ignores the other. `systemd-getty-generator` starts a getty on the kernel
console (`ttyS0,115200`), so the UART is a login even before the network is up.

### Appliance bring-up on boot

`us-beamformer.service` (`WantedBy=multi-user.target`) is the whole boot
policy for the software side:

1. `modprobe us_beamformer` probes the CSR node, the reserved pools and IRQ 73.
2. On **cold boot only** (`/run/us-core1.loaded` is the marker: `/run` is a
   tmpfs, so it clears at reboot) it runs `core1_loader /boot/core1.bin`.
   That is the **only** release CPU1 gets. `core1_loader` zeroes the loader
   window, copies the image, stores the GO word and SEVs, which is exactly one
   release of the CPU1 that `boot.cmd` parked in the stub. The unit must never
   chain `c1_peek --release` after it: that tool pulses `rstmgr.mpumodrst[1]`
   and resets a CPU1 that is already running (ADR-0005 A1). A
   `systemctl restart` also leaves a live Core 1 alone: rewriting its OCRAM
   while CPU1 runs is not safe either.
3. `us_daemon --rf-port 5000 --listen 0.0.0.0:7000 --rt-priority 80`.

`Restart=on-failure`, `RestartSec=2`, `TimeoutStopSec=10`, and an explicit
`ExecStop=/bin/kill -TERM $MAINPID` (the daemon watches SIGTERM). With the
ADR-0004 arm gate on, a stalled RF sender produces **no new frames** rather
than a valid-CRC image of old DDR. Check it with:

```sh
systemctl status us-beamformer.service
journalctl -u us-beamformer.service -b
cat /sys/devices/platform/ff200000.beamformer/arm_on_demand \
    /sys/devices/platform/ff200000.beamformer/arm_refused
```

### Applying the appliance to an existing SD card (no re-image)

`mk_rootfs.sh` also writes the unit and config next to the artifacts, so the
whole `${SOCK_BUILD}/boot` directory is a self-contained bundle:

```sh
scp -r /media/igli/externaldrive/soc-build/boot root@192.168.10.2:/tmp/us
ssh root@192.168.10.2 /tmp/us/install_on_board.sh
```

`install_on_board.sh` stops the service, unloads an already-loaded
`us_beamformer` (`rmmod`) and `depmod`s before restarting, so the new .ko
takes effect in this boot; a new `core1.bin` still waits for reboot (ADR-0005
A1). It installs the .ko (into `/lib/modules/$(uname -r)/extra`
and `/boot`), `core1.bin` (`/boot` and `/lib/firmware`), `us_daemon`,
`core1_loader`, `c1_peek`, the unit, the sysctl and the ifupdown fragment,
enables the unit and restarts the daemon. It **does not** clear
`/run/us-core1.loaded`: CPU1 is already running Core 1, so a new `core1.bin`
takes effect at the next reboot, which is when the tmpfs marker disappears and
the unit's `ExecStartPre` loads it once. It is idempotent and never touches the
SD card layout. `scp`/`ssh` are run by the operator.

If a future environment cannot run user namespaces, `--mode=unshare` is not the
only path: the same script accepts `MMD_MODE=root` and then needs real root. The
one command is

```sh
sudo MMD_MODE=root boot/mk_rootfs.sh
```

### The container path used on this host

`unshare --map-root-user` alone is not enough for mmdebstrap: it maps a *range*
of uids through the setuid `newuidmap` helper so `dpkg` can create system users
(`sshd`, …), and this host has neither `uidmap` nor an `/etc/subuid` entry. The
tarball in this tree was produced by splitting the script: stage on the host
(which has the cross toolchain), build the filesystem in a throwaway Debian
container (which has `mmdebstrap`):

```sh
cd /media/igli/externaldrive/nano-soc-ultrasound

# 1. Stage: boot artifacts + cross-built tools + the customize hook.
STAGE_ONLY=1 boot/mk_rootfs.sh

# 2. Rootfs: mmdebstrap in a container, reusing that stage.
docker run --rm --privileged -e MMD_MODE=root -e REUSE_STAGE=1 \
  -v "$PWD:$PWD" \
  -v /media/igli/externaldrive/soc-build:/media/igli/externaldrive/soc-build \
  -w "$PWD" debian:trixie sh -c '
    mount -t binfmt_misc none /proc/sys/fs/binfmt_misc
    apt-get update -qq && apt-get install -y -qq mmdebstrap
    ./boot/mk_rootfs.sh'
```

The `binfmt_misc` mount is what lets the armhf maintainer scripts run: the
registrations are kernel-global and `qemu-arm` is pinned by the `F` flag, so the
host's registration is usable inside the container without `qemu-user-static`
being installed there. `--privileged` is needed only for `mount` and `chroot`;
the container sees no devices and nothing outside the two bind mounts. The
script's own `MMD_MODE=root` check refuses to run unless `id -u` is 0.

On a host that does have `uidmap` + `subuid` entries, `boot/mk_rootfs.sh` with
no arguments runs fully unprivileged in one step.

## Bring-up verification on the board

Console is `ttyS0` at 115200 8N1. In order:

```sh
# 1. Preloader + SDR PLL: must be 0x000000FA and ddrdqsclk 1 (400 MHz).
#    Do this in U-Boot *and* again once Linux is up (same physical registers).
md.l 0xFFD040C0 1
md.l 0xFFD040C8 1

# 2. Boot to a shell (log in as root), then check the fabric and the clocks.
dmesg | grep -iE 'fpga|bridge|sdram|emac|mmc'
cat /proc/interrupts | grep -i us_
fpga-manager: cat /sys/class/fpga_manager/fpga0/state        # operating

# 3. The CSR is alive before the driver binds: VERSION = 0x00020000, and the
#    geometry the driver probe insists on (256 x 768, 1792 samples).
devmem 0xFF200000 32     # 0x00020000
devmem 0xFF200040 32     # 0x00000100 (256)
devmem 0xFF200044 32     # 0x00000300 (768)
devmem 0xFF20004C 32     # 0x00000700 (1792)

# 4. Overlay + driver. The overlay is normally applied by U-Boot; if you boot a
#    stock image instead, apply the dtbo here and then load the module.
insmod /boot/us_beamformer.ko
dmesg | tail -20          # "ready: irq …, csr @0xff200000, pools rf_a@… "
ls -l /dev/us_beamformer
cat /sys/devices/platform/ff200000.beamformer/frames

# 5. Core 1: image into OCRAM, GO word, then confirm it is not in reset.
#    core1_loader IS the release: it zeroes the loader window, copies the
#    image, stores the GO word and SEVs. Never follow it with
#    `c1_peek --release` on a core that is already running (ADR-0005 A1):
#    that pulses mpumodrst[1] and resets Core 1 mid-run, which leaves PPI 29
#    ACTIVE and the tick dead. Core 1 starts FreeRTOS in 64 KiB at
#    0xFFFF0000 (CONTRIBUTING.md #9).
core1_loader /boot/core1.bin
/root/c1_peek            # post-mortem only: crc32 0x2d817b93, ALIVE, USTK v2

# 6. The NEON kernel on the A9: same checksum as x86-64.
cpwc_neon.arm --selftest          # 10 cases, checksum 48df73abf7c806f0

# 7. Host ingest loopback and the fabric in one shot.
udp_ingest --selftest             # 15 cases, no network needed
ip -br addr show eth0             # 192.168.10.2/24
sysctl net.core.rmem_max          # 8388608
```

If bits [21:16] of step 1 are non-zero (e.g. `0x000400F9`, `DENOM 4`), the
preloader on the card is older than this commit: rebuild `u-boot-with-spl.sfp`,
re-`dd` it, and re-check. The live read on the current card is `0x000000FA`
(`DENOM 0 / NUMER 31`, PLL enabled).

## Live bring-up and capture runbook

This runbook starts from a bit-exact full-system simulation and a signed-off
bitstream and takes the board to its first live frame. Nothing here programs hardware:
the card steps are yours to run, and every command below is read-only on the
device except the three `cp`/`install` lines that replace artefacts.

### What changed since the last boot

| Artefact | Where it lives on the card | Re-copy when |
| --- | --- | --- |
| `nano_soc_us.rbf` | FAT **p2** (U-Boot `mmc 0:2`) | the fabric RTL changed |
| `core1_stub.bin` | FAT **p2** (`fatload … 0xFFFFFE00`) | `sw/core1/boot_stub.S` changed |
| `core1.bin` | ext4 **p3**, `/boot/core1.bin` | `sw/core1/` changed (loaded by Linux) |
| `us_beamformer.ko` | ext4 **p3**, `/boot/us_beamformer.ko` | `sw/hps/driver/` or the kernel tree changed |
| `us_daemon` | ext4 **p3**, `/usr/local/bin/us_daemon` | `sw/hps/app/` changed |
| `boot.scr` | FAT **p2** | `boot/boot.cmd` changed |
| `zImage`, `.dtb`, `.dtbo` | FAT **p2** | kernel or overlay changed |

Build/refresh them first (nothing lands in the work tree):

```sh
boot/build_boot_stack.sh rbf        # .sof -> nano_soc_us.rbf (+ uncompressed)
boot/build_boot_stack.sh core1      # core1.bin + core1_stub.bin
boot/build_boot_stack.sh driver     # us_beamformer.ko against $SOCK_BUILD/linux
boot/build_boot_stack.sh daemon     # us_daemon, static armhf
```

Everything lands in `${SOCK_BUILD:-/media/igli/externaldrive/soc-build}/boot/`.

### 1. Update the card

**Fabric / boot files (FAT p2).** This is the usual iteration: the RBF is 1.9 MB
and U-Boot reads it from partition 2 (`boot.cmd` hardcodes `mmc 0:2`).

```sh
lsblk -o NAME,SIZE,TYPE,MODEL,TRAN       # confirm /dev/sdX is the card
sudo mount /dev/sdX2 /mnt
sudo cp /media/igli/externaldrive/soc-build/boot/nano_soc_us.rbf /mnt/
# only if they changed:
sudo cp /media/igli/externaldrive/soc-build/boot/core1_stub.bin \
        /media/igli/externaldrive/soc-build/boot/boot.scr /mnt/
sync && sudo umount /mnt
```

**Core 1 image and user space (ext4 p3).** Use this when only the ARM side
moved; it avoids rebuilding the whole rootfs.

```sh
sudo mount /dev/sdX3 /mnt
sudo install -m 0644 /media/igli/externaldrive/soc-build/boot/core1.bin        /mnt/boot/core1.bin
sudo install -m 0644 /media/igli/externaldrive/soc-build/boot/us_beamformer.ko /mnt/boot/us_beamformer.ko
sudo install -m 0755 /media/igli/externaldrive/soc-build/boot/us_daemon        /mnt/usr/local/bin/us_daemon
sudo install -m 0755 /media/igli/externaldrive/soc-build/boot/c1_peek          /mnt/root/c1_peek
sync && sudo umount /mnt
```

On the board, the Core 1 release is **one** command. `core1_loader` writes the
image into OCRAM, sets the GO word and SEVs; CPU1 is then running
`core1_main`.

```sh
core1_loader /root/core1.bin
/root/c1_peek            # verdict: 'Core 1 is ALIVE', halt_reason 0, USTK v2
```

`c1_peek --release` is **manual hung-core recovery only**, never part of a
normal bring-up or of boot. It re-installs and verifies the 8-byte CPU1
trampoline at DDR3 0x0 (U-Boot's `boot.cmd` writes it too, but a long-running
Linux can leave something else there — the L2 filter routes 0x0 to SDRAM, so
that page *is* CPU1's reset vector) and pulses `mpumodrst[1]`. On a CPU1 that
`core1_loader` has just started, that reset lands inside `core1_main`; if it
hits the tick handler, PPI 29 stays acknowledged-but-not-EOId, the GIC never
presents it again, and Core 1 publishes USBF/USTK but never ticks (ADR-0005
A1). Reach for it only after `c1_peek` reports a wedged core, and reboot after
using it.

**Whole rootfs (container, no root on this host).** `mmdebstrap` needs
`uidmap`/`newuidmap`, which this host does not have, so the filesystem half runs
in a throwaway Debian container that reuses the host-staged binaries:

```sh
STAGE_ONLY=1 boot/mk_rootfs.sh                       # cross-build + stage only
docker run --rm --privileged -e MMD_MODE=root -e REUSE_STAGE=1 \
  -v "$PWD:$PWD" \
  -v /media/igli/externaldrive/soc-build:/media/igli/externaldrive/soc-build \
  -w "$PWD" debian:trixie sh -c '
    mount -t binfmt_misc none /proc/sys/binfmt_misc
    apt-get update -qq && apt-get install -y -qq mmdebstrap
    ./boot/mk_rootfs.sh'

# then extract onto a *fresh* p3 (extracting over an old rootfs leaves stale
# files behind):
sudo mount /dev/sdX3 /mnt
sudo tar -xpf /media/igli/externaldrive/soc-build/rootfs/debian-trixie-armhf.tar -C /mnt
sync && sudo umount /mnt
```

`STAGE_ONLY=1` re-cross-builds `udp_ingest`, `core1_loader`, `cpwc_neon.arm`
and `us_daemon` into `$SOCK_BUILD/rootfs-stage/` and prints `file(1)` for each,
so a wrong architecture or a dynamic link is visible before the container runs.

### 2. Boot checks (UART, before anything is started)

```sh
# Preloader accepted the SDR PLL: 400 MHz, not the old 80 MHz solution.
md.l 0xFFD040C0 1                  # 0x000000FA
md.l 0xFFD040C8 1                  # ddrdqsclk 1

# The bitstream is configured and the bridges are up.
cat /sys/class/fpga_manager/fpga0/state              # operating
dmesg | grep -iE 'fpga|bridge|sdram'                 # no "configuration error"

# CSR identity + geometry, the four values the driver probe refuses to guess.
devmem 0xFF200000 32               # 0x00020000  VERSION (major 2)
devmem 0xFF200040 32               # 0x00000100  LATERAL 256
devmem 0xFF200044 32               # 0x00000300  DEPTH   768
devmem 0xFF20004C 32               # 0x00000700  SAMPLES 1792
devmem 0xFF200018 32               # 0x00000000  FRAME_SEQ, nothing armed yet

# Driver: probe gates on major version + geometry and maps the five arenas.
insmod /boot/us_beamformer.ko
dmesg | tail -5                    # "ready: irq 49, csr @0xff200000, pools …"
ls -l /dev/us_beamformer

# Core 1 comes up in 64 KiB of OCRAM and publishes the shared block at
# 0x3F585000 (US_POOL_PHYS_BASE + US_CORE1_SHARED_OFFSET); the tracker
# telemetry sits at +0x40, the ROI mailbox at +0x400 (us_display_proto.h).
core1_loader /boot/core1.bin
devmem 0x3F585000 32               # 0x55534246  'USBF' magic
devmem 0x3F58501C 32               # 0x00000000  halt_reason = NONE
```

With the image staged at `/root/core1.bin`, the release is the single command
`core1_loader /root/core1.bin`. Do **not** append `c1_peek --release`: it
re-installs and read-back-verifies the page-0 CPU1 trampoline and then pulses
`mpumodrst[1]`, which resets a CPU1 that is already running (ADR-0005 A1).
It is the recovery path for a hung core, not a release step. The page-0
trampoline matters because after a long uptime Linux may have reused that page
(observed `DDR3[4] = 0x00000004`) and CPU1's reset vector is DDR3 0x0.

`halt_reason` is at offset 28 and is the one field that tells you Core 1 died:
`1` = shared block unreachable, `2` = `configASSERT`. `frames_done` (offset 8)
and `irq_count` (offset 12) stay 0 until the fabric raises GIC 72.

### 3. Live capture

Board side, on the bench link (`eth0` = `192.168.10.2/24`):

```sh
sysctl net.core.rmem_max                          # 8388608 (from /etc/sysctl.d)
us_daemon --rf-port 5000 --listen 0.0.0.0:7000 --verbose --frames 0
#   --no-shared   if /dev/mem is restricted; frames still stream, telemetry off
#   --frames N    stop after N exported frames
```

Host side: the in-tree tools do the streaming, viewing and numerical
verification. Each one owns the single TCP display client while it runs, so run
them one at a time.

```sh
# Replay a source into the ingest, paced at the locked 18.0 / 18.0 / 19.0 ms per
# angle for N_pw 1/3/5 (probe.silicon_angle_period_ns), not the 15.73 ms DAS
# compute floor. This also
# sends the control packet (N_pw, the steered angle table, ROI) unless
# --no-control is given, so the fabric gets the same angles the samples carry.
uv run python -m host.replay --source chirp   --n-pw 1 --frames 240
uv run python -m host.replay --source carotid --n-pw 5 --loop

# Live viewer: threaded reader, one latest frame, 1:1 mm aspect, walls + ROI
# overlay, "Save PNG". --no-gui prints one HUD line per frame.
uv run python -m host.view --host 192.168.10.2 --n-pw 3 --show-roi
uv run python -m host.view --host 192.168.10.2 --no-gui --n-pw 0   # follow the stream

# Capture + gate: STALE_RF must be 0 while RF streams (under the arm gate it is
# a breach anywhere); after the sender stops, at most the --allow-post-stop 3
# already-armed frames may drain, all fresh. 0 CRC errors, 0 drops on every
# frame; distinct chirp vs carotid histograms; PNGs.
uv run python -m host.capture --suite --outdir host/out

# Hardware-vs-model parity: streams one fixed RF frame >= 6 times (so
# auto_peak latches that frame's peak), then scores the live frame against
# host/ref_fixed.py in LSB / PSNR / Pearson.
uv run python -m host.check_ref --source carotid --n-pw 1
uv run python -m host.check_ref --source carotid --n-pw 5 --png host/out/parity.png
```

`host/view.py --save-png PATH` writes the current frame with the same 1:1 mm
rendering as the Save PNG button, and `host/capture.py --vs-ref` writes the
three-panel `live_carotid_vs_ref.png` for clinical review.

Watch the fabric move while it runs (a second shell on the board):

```sh
while :; do
  printf 'seq=%d peak=%d status=0x%x\n' \
    $(( $(devmem 0xFF200018 32) )) $(( $(devmem 0xFF20009C 32) )) \
    $(( $(devmem 0xFF200008 32) ))
  sleep 1
done
cat /sys/devices/platform/ff200000.beamformer/{frames,irq_count,spurious_irq,fifo_overrun}
```

### 4. Pass criteria

| Signal | Where | Pass |
| --- | --- | --- |
| `FRAME_SEQ` | `0xFF200018` | completed-frame count: increments once per angle set, wraps at 65,536; the published frame is `FRAME_SEQ − 1` |
| Frame rate | `ΔFRAME_SEQ / Δt` | measured A4 ceiling on the deployed datapath **57.5 / 19.34 / 11.19 FPS** for `N_pw` 1/3/5 → 17.4 / 51.7 / 89.4 ms per compounded frame; the 63.6 / 21.2 / 12.7 FPS (15.73 ms/angle) figure is the raw DAS compute floor, not a target (ADR-0002 A6/A7). Host pacing is the locked 18.0 / 18.0 / 19.0 ms per angle = 55.56 / 18.52 / 10.53 FPS |
| `FRAME_COUNT` | `0xFF20005C` | equals sysfs `frames` equals `irq_count` (one IRQ per frame) |
| `FRAME_PEAK_ENV` | `0xFF20009C` | **non-zero** and within a few percent of the previous frame; 18-bit |
| `LOG_REF_PEAK` | `0xFF200098` | equals the *previous* frame's `FRAME_PEAK_ENV` once `auto_peak=1` is re-arming |
| `STATUS` | `0xFF200008` | bit1 IDLE between frames, bit2 `TABLE_LOADED`, bit3 `ACC_IN_DDR`, **bit4 `ERR_BVALID` clear** |
| sysfs | `/sys/devices/platform/ff200000.beamformer/` | `spurious_irq 0`, `fifo_overrun 0`, `started 1` |
| Core 1 | `0x3F585000` | magic `0x55534246`, `halt_reason 0`, `frames_done` tracks `irq_count` |
| `us_daemon` | stdout | `N frames, N × 196,704 B, telemetry valid > 0, 0 ingest drops, ≥1 calibration discarded` |
| Ingest | `udp_ingest` stats | `bad 0`, `seq_gaps 0`; `angles_complete` = `N_pw` per frame. One `bad` per oversize datagram is a `payload_len` mismatch, not a loss |
| Arm gate | control ACK + frame flags | `ARM_GATE` set on the ACK and every frame, `STALE_RF` clear while streaming, and at most `--allow-post-stop` (3) already-armed frames after the sender stops |

### 5. Three contract findings to read the numbers with

The contract audit recorded in `docs/BENCH_LOG.md` found three places where
software and the signed-off fabric disagreed. ADR-0003 amendment 2026-11-24 settles all three;
the runbook below is what the settled contract means in practice.

1. **Frame 0 is a calibration frame.** `LOG_REF_PEAK` is 0 until the first
   `FRAME_DONE`, and the fabric has no in-frame fallback: with a zero reference
   `log2(m) − log2(0)` is the absolute log2, so every pixel of frame 0 saturates
   to 255. `us_daemon` now **discards it**: the frame whose `FRAME_SEQ == 1` is
   counted in `frames_calibration` and never reaches the display wire, and its
   envelope peak is what frame 2 is compressed against. Expect
   `… calibration discarded` ≥ 1 in the daemon summary after a `START`.
2. **`FRAME_SEQ` counts completed frames, not the frame index in the pool.** The
   sequencer increments it in `FRAME_END`, so the first frame's pixels sit in
   bank A while `FRAME_SEQ` reads 1: the bank of record is
   `(FRAME_SEQ − 1) & 1` (`US_BANK_OF_COMPLETED_FRAME`), and `FRAME_SEQ == 0`
   means nothing has completed. The driver no longer keeps its own bank toggle:
   it derives the *next* bank from the register (`US_BANK_FROM_FRAME_SEQ`) on
   every arm, so a missed interrupt or a `STOP`/`START` cannot put the pool pair
   out of phase with the sequence the daemon is told. `FRAME_SEQ` on the wire is
   still the same number, so a viewer that assumed `FRAME_SEQ & 1` must switch to
   `(FRAME_SEQ − 1) & 1`.
3. **The arm is owned by the driver (ADR-0004), with a legacy fallback.**
   `US_IOCTL_ARM` (magic `'B'`, command 14) means "stream frame `s` is complete
   in bank `b`; the fabric may start one frame from it". `FRAME_DONE` publishes
   and does **not** re-arm when the gate is on, so the fabric cannot read a bank
   the receiver is filling. `us_daemon` arms once per completed RF frame and
   falls back to the old cadence on `-ENOTTY`; §6 is the sign-off. The legacy
   cadence below is what a driver/daemon pair that never arms still does:

   - number RF datagram frames `s = 1, 2, 3, …` and never renumber or restart the
     sequence while the fabric runs: datagram frame `s` lands in bank `s & 1`;
   - keep the sender at or above the fabric's frame rate — one compounded frame
     per RF frame ingested, 17.4 / 51.7 / 89.4 ms at `N_pw` 1/3/5 (the measured
     ceiling on the deployed datapath; the 15.73 ms/angle DAS floor is not reachable with DDR3 compounding);
   - that gives one whole frame of slack: bank 1 is filled by `s = 1` before the
     fabric starts frame 1, bank 0 by `s = 2` before frame 2, and so on. Frame 0
     reads a bank that is still being written and is the discarded calibration
     frame. The image lags ingest by one frame by construction;
   - if the sender is *slower*, the fabric re-reads a partially written bank and
     the image is torn or stale with no counter showing it: `DROP_COUNT` stays 0,
     because nothing was dropped. That is the symptom to look for.

### 6. Arm-gate sign-off (ADR-0004)

This is the release gate ADR-0004 §4 calls for. It passed on 2026-12-13 on the
deployed A1–A5 set: 600 s per mode, 33,330 / 11,108 / 6,313 frames at
55.556 / 18.519 / 10.526 FPS, 0 stale / 0 drops / 0 missed / `wrong_n_pw` 0 and
`check_ref` 0 LSB on every mode (`docs/BENCH_LOG.md`). Deploy the
`core1.bin` + `us_daemon` + `us_beamformer.ko` set from §1 first, start the
daemon from §3, then run it from the host:

```sh
make -C host                                   # build host/rf_send (C)
uv run python -m host.arm_gate_signoff --host 192.168.10.2
```

It runs the ADR's 10-minute window per `N_pw` and fails on the first:

- control ACK without `ARM_GATE` (the daemon did not enable the gate);
- `STALE_RF` while the sender is streaming, or a frame lacking `ARM_GATE`;
- payload CRC error, a frame carrying `drops` after the first, or `frames_missed`
  moving (the first frame may still carry the previous partial frame's count);
- more than `--allow-post-stop` frames after the sender stops (gated: only the
  already-armed in-flight frames may drain, and none may be `STALE_RF`);
- FPS below 90 % of the locked paced target 55.56 / 18.52 / 10.53 (the
  free-running measurement is 57.5 / 19.34 / 11.19);
- `check_ref` parity not 0 LSB against `host/ref_fixed.py`.

`rf_send` handles `SIGINT`/`SIGTERM` **between frames**, never mid-frame. A
truncated frame leaves the fabric busy on that bank, and the next stream's ARM
is refused as TORN, which ADR-0004 §4 makes fatal. `check_ref.RfSender` is
frame-atomic for the same reason.

Use `--seconds 30 --modes 1` for a quick smoke, `--no-check-ref` to skip the
parity half, and `--allow-post-stop 3` (the default) for the already-armed
in-flight frames. The JSON is `host/out/arm_gate_signoff_audit.json`. When all three modes
pass, the module default is already `arm_gate=1`; confirm once more from a cold boot.

## Verification performed on the built artifacts

```sh
file u-boot-with-spl.sfp zImage *.dtb *.dtbo *.rbf us_beamformer.ko boot.scr
mkimage -l boot.scr                       # CPWC boot, ARM Linux Script, 6,241 B
fdtoverlay -i <dtb> -o /tmp/merged.dtb us_beamformer.dtbo
fdtget /tmp/merged.dtb /cpus/cpu@1 status                # disabled
fdtget /tmp/merged.dtb /soc/sram@ffff0000 status         # disabled
fdtget /tmp/merged.dtb /soc/ethernet@ff702000 status     # okay
strings us_beamformer.ko | grep ^vermagic                # 6.12.43-g611cc4c36039 ...
```

The BSP really is in the SPL: `u-boot-spl.bin` contains exactly one word
`0x000000F8` (`SDR_VCO_BASE` for `DENOM 0`, `NUMER 31`) at offset `0xba80`,
inside `cm_default_cfg`. The old `0x000400F8` was the 125 MHz-reference
solution; it is gone by construction now.

## Not done here

Nothing writes an SD card automatically, nothing programs flash, and no JTAG or
`quartus_pgm` is used. Partitioning the card, the `dd` and the `tar` extraction
above are manual steps.
