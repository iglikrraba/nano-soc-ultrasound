#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
#
# mk_rootfs.sh - build a minimal Debian armhf rootfs tarball for the
# DE0-Nano-SoC, pre-populated with the CPWC boot artifacts.
#
#   boot/mk_rootfs.sh                       # trixie, unprivileged (unshare)
#   SUITE=bookworm boot/mk_rootfs.sh        # same builder, bookworm packages
#   ROOT_PASSWORD=secret boot/mk_rootfs.sh
#
# Output: ${ROOTFS_DIR:-$SOCK_BUILD/rootfs}/debian-<suite>-armhf.tar
#         plus a <tar>.manifest listing what went in.
#
# This script never writes a block device and never calls sudo. It builds a
# tarball that you extract onto a partition yourself (boot/README.md).
#
# Why mmdebstrap and not debootstrap: mmdebstrap can run as an unprivileged
# user with --mode=unshare (user namespaces + chroot), has no second-stage
# /dev/console problem, and produces the tarball directly. debootstrap would
# need real root. If mmdebstrap is missing, this script fetches the .deb into
# $SOCK_BUILD/tools and unpacks it there (no root, no install).
#
# armhf binaries run through the host's binfmt_misc qemu-arm registration, so
# package maintainer scripts execute without qemu-user-static being installed
# as a package. The check below refuses to start if that registration is absent.
set -eu

REPO=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
SOCK_BUILD=${SOCK_BUILD:-/media/igli/externaldrive/soc-build}
ROOTFS_DIR=${ROOTFS_DIR:-$SOCK_BUILD/rootfs}
ARTIFACTS=${ARTIFACTS:-$SOCK_BUILD/boot}
STAGE=${STAGE:-$SOCK_BUILD/rootfs-stage}
TOOLS=${TOOLS:-$SOCK_BUILD/tools}

# unshare is the unprivileged path. Inside a container (or when the host has
# newuidmap + /etc/subuid) --mode=root works too; set MMD_MODE=root there.
MMD_MODE=${MMD_MODE:-unshare}
SUITE=${SUITE:-trixie}
MIRROR=${MIRROR:-http://deb.debian.org/debian}
ARCH=armhf
CROSS=${CROSS:-arm-linux-gnueabihf-}

US_HOSTNAME=${US_HOSTNAME:-us-beamformer}
IPADDR=${IPADDR:-192.168.10.2}
PREFIXLEN=${PREFIXLEN:-24}
GATEWAY=${GATEWAY:-192.168.10.1}
ROOT_PASSWORD=${ROOT_PASSWORD:-usbeamformer}

PKGS="systemd,systemd-sysv,udev,ifupdown,openssh-server,kmod,iproute2,ethtool,net-tools,procps,libstdc++6,iputils-ping,ca-certificates"

TARBALL=$ROOTFS_DIR/debian-$SUITE-$ARCH.tar

say()  { printf '\n=== %s\n' "$*"; }
die()  { printf 'mk_rootfs: %s\n' "$*" >&2; exit 1; }
have() { command -v "$1" >/dev/null 2>&1; }

# ---------------------------------------------------------------------------
# Preflight. STAGE_ONLY=1 stops after staging (used when the cross toolchain and
# mmdebstrap live in different places); REUSE_STAGE=1 skips staging and builds
# from an existing $STAGE.
# ---------------------------------------------------------------------------
say "Preflight"
have tar    || die "tar not found"
have chown  || die "chown not found"
have openssl || die "openssl not found (needed for the root password hash)"

if [ "${STAGE_ONLY:-0}" != 1 ] && [ "${REUSE_STAGE:-0}" != 1 ]; then
	if [ "$MMD_MODE" = unshare ]; then
		if command -v newuidmap >/dev/null 2>&1; then
			echo "  newuidmap: ok"
		else
			die "mmdebstrap --mode=unshare needs newuidmap (uidmap package, setuid root) and an /etc/subuid entry. Use MMD_MODE=root (as root or in the container documented in boot/README.md), or install uidmap."
		fi
		unshare -r true 2>/dev/null || \
			die "user namespaces are not available (unshare -r failed)"
		echo "  user namespaces: ok"
	else
		[ "$(id -u)" = 0 ] || die "MMD_MODE=$MMD_MODE needs root"
		echo "  mode $MMD_MODE: running as root"
	fi

	if grep -q '^enabled' /proc/sys/fs/binfmt_misc/qemu-arm 2>/dev/null; then
		echo "  binfmt_misc qemu-arm: ok"
	else
		die "binfmt_misc qemu-arm is not registered (need qemu-user + binfmt-support, or qemu-arm-static); armhf maintainer scripts cannot run"
	fi

	[ -f /usr/share/keyrings/debian-archive-keyring.gpg ] || \
		die "missing /usr/share/keyrings/debian-archive-keyring.gpg"
fi

# ---------------------------------------------------------------------------
# mmdebstrap: prefer the host package, else fetch+unpack the .deb (no root)
# ---------------------------------------------------------------------------
find_mmdebstrap() {
	if have mmdebstrap; then
		MMD=$(command -v mmdebstrap)
		return
	fi
	if [ -x "$TOOLS/mmdebstrap/usr/bin/mmdebstrap" ]; then
		MMD=$TOOLS/mmdebstrap/usr/bin/mmdebstrap
		return
	fi
	say "mmdebstrap not installed; fetching the .deb into $TOOLS"
	mkdir -p "$TOOLS/mmdebstrap-deb" "$TOOLS/mmdebstrap"
	( cd "$TOOLS/mmdebstrap-deb" && apt-get download mmdebstrap ) || \
		die "apt-get download mmdebstrap failed (no network?)"
	dpkg-deb -x "$TOOLS"/mmdebstrap-deb/mmdebstrap_*.deb "$TOOLS/mmdebstrap"
	MMD=$TOOLS/mmdebstrap/usr/bin/mmdebstrap
	[ -x "$MMD" ] || die "unpacked mmdebstrap not found at $MMD"
}

# ---------------------------------------------------------------------------
# Stage the boot artifacts + cross-built bring-up tools
# ---------------------------------------------------------------------------
# ---------------------------------------------------------------------------
# Appliance files: one systemd unit plus the config it needs. Written twice -
# into $STAGE/appliance (installed into the image by customize.sh) and into
# $ARTIFACTS (so the whole soc-build/boot directory can be scp'd to a running
# board and applied with install_on_board.sh, without re-imaging). This is the
# single source of truth for both paths.
# ---------------------------------------------------------------------------
write_appliance() {
	out=$1
	mkdir -p "$out"

	cat > "$out/us-beamformer.service" <<'UNIT'
[Unit]
Description=CPWC ultrasound beamformer (Core 1 tracker + display daemon)
Documentation=file:///boot/README.md
# The fabric bitstream is loaded by U-Boot and the DT overlay is applied there,
# so by the time the rootfs runs, the platform device and the reserved pools
# exist. kmod is installed in the image; local-fs is needed for /boot.
After=local-fs.target systemd-modules-load.service
Wants=network.target
ConditionPathExists=/boot/us_beamformer.ko

[Service]
Type=simple
# 1. Load the driver (probes the CSR node, the RF/ACC/PIX pools and the IRQ).
ExecStartPre=/sbin/modprobe us_beamformer
# 2. Core 1, cold boot only. /run is a tmpfs, so the marker disappears at
#    reboot; on a service restart Core 1 is left alone because rewriting its
#    OCRAM while CPU1 runs is not safe.
#
#    core1_loader releases CPU1 on its own: it zeroes the loader window, copies
#    the image, stores the GO word and SEVs, which is exactly one release of a
#    CPU1 that boot.cmd parked in the release stub. Do NOT add
#    `c1_peek --release` here. That tool pulses rstmgr.mpumodrst[1] to reset a
#    wedged CPU1, so running it on a CPU1 that core1_loader has just started
#    resets the core in the middle of core1_main. A reset that lands inside the
#    tick handler leaves PPI 29 acknowledged-but-not-EOId (ACTIVE), the GIC
#    never presents it again, and Core 1 then boots, publishes USBF/USTK and
#    never ticks - frames_tracked 0, use_lines 0, ROI 0..0. Because boot.cmd
#    now read-modify-writes mpumodrst so only cpu1 leaves reset (ADR-0005), the
#    scuper domain - GIC and both private timers - is no longer reset between
#    boots, so that wedge survives a reboot. Measured on the deployed bitstream:
#    double release at boot = dead tracker every time; single release = 566
#    frames tracked, 0 missed, 1212 us scan. `c1_peek --release` stays the
#    manual recovery tool for a hung CPU1, not part of boot.
#    Best effort: a board without Core 1 still streams pixels, with
#    telemetry_valid = 0.
ExecStartPre=/bin/sh -c 'if [ ! -e /run/us-core1.loaded ]; then /usr/local/bin/core1_loader /boot/core1.bin && : > /run/us-core1.loaded; fi'
# 3. The daemon. It probes US_IOCTL_ARM (ADR-0004); with the gate on, the
#    fabric only runs a frame after a completed RF frame, so a stalled sender
#    produces no new image instead of a stale one.
ExecStart=/usr/local/bin/us_daemon --rf-port 5000 --listen 0.0.0.0:7000 --rt-priority 80
Restart=on-failure
RestartSec=2
TimeoutStopSec=10
# SIGTERM is what Daemon::run() watches; be explicit so a manual stop is the
# same path as a reboot.
ExecStop=/bin/kill -TERM $MAINPID
KillSignal=SIGTERM

[Install]
WantedBy=multi-user.target
UNIT

	# net.core.rmem_max: the kernel doubles a requested SO_RCVBUF, so the
	# daemon's 4 MiB request needs rmem_max >= 8 MiB.
	cat > "$out/99-us-beamformer.conf" <<'SYSCTL'
# Managed by boot/mk_rootfs.sh. Keep in step with udp_ingest.hpp's
# kRcvbufFloor and the daemon's --rf-port socket.
net.core.rmem_max = 8388608
net.core.rmem_default = 4194304
net.core.netdev_max_backlog = 1000
SYSCTL

	# ifupdown fragment. The Debian trixie kernel names the SoC EMAC `end0`
	# (systemd's predictable names); older images and the boot/README runbook
	# say `eth0`. `auto end0` is what ifup -a needs at boot: allow-hotplug
	# only fires on a udev add event, and the EMAC is already registered by
	# the time networking.service runs. eth0 stays as the legacy fallback.
	cat > "$out/interfaces-us-beamformer" <<NET
# Managed by boot/mk_rootfs.sh. end0 is the trixie predictable name for the
# Cyclone V EMAC1 (KSZ9031); eth0 is the legacy name. auto brings end0 up at
# boot (allow-hotplug alone misses an interface that is already registered).
auto end0
iface end0 inet static
	address $IPADDR/$PREFIXLEN
	gateway $GATEWAY

allow-hotplug eth0
iface eth0 inet static
	address $IPADDR/$PREFIXLEN
	gateway $GATEWAY
NET

	# Board-side applier for an already-running SD rootfs: no re-image.
	cat > "$out/install_on_board.sh" <<'INSTALL'
#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
#
# install_on_board.sh - apply the CPWC appliance config to a running rootfs.
#
# Copy this whole directory (soc-build/boot) to the board and run:
#
#   scp -r /media/igli/externaldrive/soc-build/boot root@192.168.10.2:/tmp/us
#   ssh root@192.168.10.2 /tmp/us/install_on_board.sh
#
# It is idempotent and never touches the SD card layout: it installs the
# artifacts, the module (into /lib/modules/$(uname -r)/extra), the systemd
# unit, the sysctl and the ifupdown fragment, then (re)starts the service.
set -eu

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
KREL=$(uname -r)

say() { printf '== %s\n' "$*"; }
need() { [ -e "$1" ] || { echo "missing: $1" >&2; exit 1; }; }

[ "$(id -u)" = 0 ] || { echo "run as root" >&2; exit 1; }

for f in us_beamformer.ko us_daemon core1.bin core1_loader c1_peek \
	 us-beamformer.service 99-us-beamformer.conf \
	 interfaces-us-beamformer; do
	need "$HERE/$f"
done

say "Artifacts"
install -D -m 0644 "$HERE/us_beamformer.ko" /boot/us_beamformer.ko
install -D -m 0644 "$HERE/us_beamformer.ko" "/lib/modules/$KREL/extra/us_beamformer.ko"
install -D -m 0644 "$HERE/core1.bin"        /boot/core1.bin
install -D -m 0644 "$HERE/core1.bin"        /lib/firmware/core1.bin
install -D -m 0755 "$HERE/core1_loader"     /usr/local/bin/core1_loader
install -D -m 0755 "$HERE/us_daemon"        /usr/local/bin/us_daemon
install -D -m 0755 "$HERE/c1_peek"          /usr/local/bin/c1_peek
if [ -f "$HERE/core1_stub.bin" ]; then
	install -D -m 0644 "$HERE/core1_stub.bin" /boot/core1_stub.bin
fi
depmod -a 2>/dev/null || true

say "Appliance config"
install -D -m 0644 "$HERE/us-beamformer.service" /etc/systemd/system/us-beamformer.service
install -D -m 0644 "$HERE/99-us-beamformer.conf" /etc/sysctl.d/99-us-beamformer.conf
install -D -m 0644 "$HERE/interfaces-us-beamformer" /etc/network/interfaces.d/us-beamformer

# ifupdown only reads interfaces.d when the main file sources it. Drop any
# stale `auto eth0` stanza first: the trixie kernel names the EMAC end0, so
# `ifup -a` would fail on the missing eth0 before it ever reaches the source
# line. Then add the source line once; leave an existing one alone.
mkdir -p /etc/network/interfaces.d
sed -i '/^auto eth0$/,/^$/d' /etc/network/interfaces 2>/dev/null || true
if ! grep -qs 'interfaces\.d' /etc/network/interfaces; then
	printf '\nsource /etc/network/interfaces.d/*\n' >> /etc/network/interfaces
fi
# The static address takes effect now if the link is down; harmless if up.
if ifquery --list 2>/dev/null | grep -qx end0; then
	ifup end0 2>/dev/null || true
elif ifquery --list 2>/dev/null | grep -qx eth0; then
	ifup eth0 2>/dev/null || true
fi
sysctl -q -p /etc/sysctl.d/99-us-beamformer.conf 2>/dev/null || true

say "Service"
systemctl daemon-reload
systemctl enable us-beamformer.service
# Stop the daemon before touching the module: the .ko on disk was just
# replaced, but a loaded module keeps running its old code. Unload it here so
# the restart below loads the new build in this boot instead of silently
# keeping the previous one until the next power cycle.
systemctl stop us-beamformer.service 2>/dev/null || true
if lsmod 2>/dev/null | grep -q '^us_beamformer '; then
	if ! rmmod us_beamformer; then
		echo "rmmod us_beamformer failed: a live frame cannot be detached" >&2
		echo "stop the daemon and retry, or reboot" >&2
		exit 1
	fi
fi
depmod -a 2>/dev/null || true
# A new core1.bin is applied on the next reboot, never in place. CPU1 is
# already running Core 1, and core1_loader memsets the OCRAM window and
# releases the core again: rewriting the image under a live CPU1 resets it in
# the middle of core1_main and wedges PPI 29 (ADR-0005 A1). The
# /run/us-core1.loaded marker is deliberately left set, so restarting the
# service here only restarts the daemon; once /run is cleared by a reboot the
# unit's ExecStartPre loads the new image exactly once.
say "Core 1: /boot/core1.bin installed; reboot to load it (CPU1 left running)"
say "Driver: reloaded from /lib/modules/$KREL/extra (no reboot needed)"
systemctl restart us-beamformer.service
systemctl --no-pager --full status us-beamformer.service || true

say "Telemetry"
# Always replace the console copy: a stale /root/c1_peek bakes in the old
# image fingerprint and then refuses --release on the image it was just given.
install -D -m 0755 "$HERE/c1_peek" /root/c1_peek
install -D -m 0644 "$HERE/core1.bin" /root/core1.bin
/root/c1_peek 2>/dev/null | head -20 || true
cat /proc/sys/net/core/rmem_max
INSTALL
	chmod 0755 "$out/install_on_board.sh"
}

if [ "${REUSE_STAGE:-0}" = 1 ]; then
	say "Reusing $STAGE"
	for f in fw/us_beamformer.ko fw/us_beamformer.dtbo fw/core1.bin \
		 fw/core1_stub.bin bin/core1_loader bin/udp_ingest bin/us_daemon \
		 bin/cpwc_neon.arm bin/setup_rt_ingest.sh bin/c1_peek customize.sh \
		 appliance/us-beamformer.service appliance/99-us-beamformer.conf \
		 appliance/interfaces-us-beamformer appliance/install_on_board.sh; do
		[ -f "$STAGE/$f" ] || die "$STAGE/$f missing (drop REUSE_STAGE or re-run with STAGE_ONLY=1)"
	done
	# The customize hook (and the password baked into it) comes from the
	# staging run; ROOT_PASSWORD has no effect with REUSE_STAGE=1.
else
say "Staging artifacts in $STAGE"
rm -rf "$STAGE"
mkdir -p "$STAGE/fw" "$STAGE/bin"

for f in us_beamformer.ko us_beamformer.dtbo core1.bin core1_stub.bin; do
	[ -f "$ARTIFACTS/$f" ] || die "missing $ARTIFACTS/$f - run boot/build_boot_stack.sh first"
	cp "$ARTIFACTS/$f" "$STAGE/fw/$f"
done
if [ -f "$ARTIFACTS/us_daemon" ]; then
	cp "$ARTIFACTS/us_daemon" "$STAGE/bin/us_daemon"
else
	die "missing $ARTIFACTS/us_daemon - boot/build_boot_stack.sh daemon builds it"
fi
# c1_peek is the Core 1 post-mortem tool and the morning release step
# (`/root/c1_peek --release`). build_boot_stack.sh builds it against the same
# core1.bin/core1_stub.bin it deploys (stage `c1_peek`, part of `all`), so the
# baked-in CRCs and the image on the board cannot drift.
if [ -f "$ARTIFACTS/c1_peek" ]; then
	cp "$ARTIFACTS/c1_peek" "$STAGE/bin/c1_peek"
else
	die "missing $ARTIFACTS/c1_peek - boot/build_boot_stack.sh c1_peek"
fi
cp "$REPO/sw/hps/app/setup_rt_ingest.sh" "$STAGE/bin/setup_rt_ingest.sh"

say "Cross-building udp_ingest and core1_loader (static, $ARCH)"
mkdir -p "$STAGE/src/sw/hps" "$STAGE/src/sw/core1"
cp -a "$REPO/sw/hps/app" "$STAGE/src/sw/hps/app"
cp -a "$REPO/sw/include" "$STAGE/src/sw/include"
cp "$REPO/sw/core1/core1_boot.h" "$STAGE/src/sw/core1/"
rm -f "$STAGE"/src/sw/hps/app/udp_ingest \
      "$STAGE"/src/sw/hps/app/core1_load \
      "$STAGE"/src/sw/hps/app/udp_ingest_test \
      "$STAGE"/src/sw/hps/app/core1_load_test \
      "$STAGE"/src/sw/hps/app/uapi_abi_test

# -static: the host cross toolchain is newer than any suite's glibc, and these
# are bring-up tools, so a version-pinned dynamic link would be a trap.
make -C "$STAGE/src/sw/hps/app" CXX="${CROSS}g++" \
	CXXFLAGS="-std=c++20 -O2 -g -Wall -Wextra -Wpedantic -Werror -static" \
	udp_ingest core1_load >/dev/null
cp "$STAGE/src/sw/hps/app/udp_ingest" "$STAGE/bin/udp_ingest"
cp "$STAGE/src/sw/hps/app/core1_load" "$STAGE/bin/core1_loader"

say "Cross-building cpwc_neon.arm"
"${CROSS}g++" -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -static \
	-march=armv7-a -mfpu=neon -mfloat-abi=hard -D__ARM_NEON \
	-I"$REPO/sw/hps/neon_baseline" -I"$REPO/sw/include" \
	-o "$STAGE/bin/cpwc_neon.arm" \
	"$REPO/sw/hps/neon_baseline/cpwc_neon.cpp"

for f in "$STAGE"/bin/*; do file "$f" | sed 's/^/  /'; done
fi

# The unit + config bundle is written for both roots: the image (via the
# customize hook) and the scp-able soc-build/boot directory.
write_appliance "$STAGE/appliance"
write_appliance "$ARTIFACTS"
# install_on_board.sh refuses to run without this, and the bundle is meant to
# be scp-able on its own. The image gets it from bin/ in the customize hook.
if [ -f "$STAGE/bin/core1_loader" ]; then
	cp "$STAGE/bin/core1_loader" "$ARTIFACTS/core1_loader"
fi
say "Appliance files staged in $STAGE/appliance and $ARTIFACTS"
ls -l "$ARTIFACTS/us-beamformer.service" "$ARTIFACTS/install_on_board.sh"


# ---------------------------------------------------------------------------
# customize hook: runs with $1 = chroot root, as fake root in the userns
# ---------------------------------------------------------------------------
if [ "${REUSE_STAGE:-0}" != 1 ]; then
ROOT_HASH=$(openssl passwd -6 "$ROOT_PASSWORD")

cat > "$STAGE/customize.sh" <<EOF
#!/bin/sh
set -eu
r=\$1
s=$STAGE

# --- boot artifacts -------------------------------------------------------
install -D -m 0644 "\$s/fw/us_beamformer.ko"   "\$r/boot/us_beamformer.ko"
install -D -m 0644 "\$s/fw/us_beamformer.dtbo" "\$r/boot/us_beamformer.dtbo"
install -D -m 0644 "\$s/fw/core1.bin"          "\$r/boot/core1.bin"
install -D -m 0644 "\$s/fw/core1.bin"          "\$r/lib/firmware/core1.bin"
install -D -m 0644 "\$s/fw/core1_stub.bin"     "\$r/boot/core1_stub.bin"

# --- bring-up tools -------------------------------------------------------
install -D -m 0755 "\$s/bin/core1_loader"       "\$r/usr/local/bin/core1_loader"
install -D -m 0755 "\$s/bin/udp_ingest"         "\$r/usr/local/bin/udp_ingest"
install -D -m 0755 "\$s/bin/setup_rt_ingest.sh" "\$r/usr/local/bin/setup_rt_ingest.sh"
install -D -m 0755 "\$s/bin/cpwc_neon.arm"      "\$r/usr/local/bin/cpwc_neon.arm"
if [ -f "\$s/bin/us_daemon" ]; then
	install -D -m 0755 "\$s/bin/us_daemon" "\$r/usr/local/bin/us_daemon"
fi
# The Core 1 post-mortem / release tool. /root/c1_peek is where the deploy
# runbook calls it; /usr/local/bin/c1_peek is for a PATH lookup.
install -D -m 0755 "\$s/bin/c1_peek" "\$r/root/c1_peek"
install -D -m 0755 "\$s/bin/c1_peek" "\$r/usr/local/bin/c1_peek"

# --- identity -------------------------------------------------------------
printf '%s\n' "$US_HOSTNAME" > "\$r/etc/hostname"
cat > "\$r/etc/hosts" <<'HOSTS'
127.0.0.1	localhost
127.0.1.1	us-beamformer
HOSTS

# --- static network (ifupdown; Debian's default network stack) -------------
# Only the loopback here: the bench link is in interfaces.d/us-beamformer,
# because trixie names the SoC EMAC end0 while older images say eth0.
cat > "\$r/etc/network/interfaces" <<'NET'
# Managed by boot/mk_rootfs.sh.
auto lo
iface lo inet loopback

source /etc/network/interfaces.d/*
NET
install -D -m 0644 "\$s/appliance/interfaces-us-beamformer" \
	"\$r/etc/network/interfaces.d/us-beamformer"

install -D -m 0644 "\$s/appliance/99-us-beamformer.conf" \
	"\$r/etc/sysctl.d/99-us-beamformer.conf"

printf 'nameserver %s\n' "$GATEWAY" > "\$r/etc/resolv.conf"

# --- appliance service ----------------------------------------------------
install -D -m 0644 "\$s/appliance/us-beamformer.service" \
	"\$r/etc/systemd/system/us-beamformer.service"
# The install target is wired by hand: systemctl enable cannot run in the
# chroot, because systemd is not PID 1 there.
mkdir -p "\$r/etc/systemd/system/multi-user.target.wants"
ln -sf /etc/systemd/system/us-beamformer.service \
	"\$r/etc/systemd/system/multi-user.target.wants/us-beamformer.service"
# The board-side applier travels with the image, so an operator can re-apply
# the config without a re-image.
install -D -m 0755 "\$s/appliance/install_on_board.sh" \
	"\$r/root/install_on_board.sh"

# --- fstab: root is /dev/mmcblk0p3 (boot.cmd passes root=) -----------------
cat > "\$r/etc/fstab" <<'FSTAB'
# <file system>        <mount point>  <type>  <options>          <dump> <pass>
/dev/mmcblk0p3         /              ext4    noatime,errors=remount-ro 0 1
/dev/mmcblk0p2         /boot          vfat    noauto,nofail      0 0
tmpfs                  /tmp           tmpfs   defaults,size=64m  0 0
FSTAB

# --- root password (console + ssh bring-up) ------------------------------
if grep -q '^root:' "\$r/etc/shadow"; then
	sed -i 's|^root:[^:]*:|root:$ROOT_HASH:|' "\$r/etc/shadow"
fi
mkdir -p "\$r/etc/ssh/sshd_config.d"
cat > "\$r/etc/ssh/sshd_config.d/10-us-bringup.conf" <<'SSH'
# Bench bring-up image: password login on the wired link only.
PermitRootLogin yes
PasswordAuthentication yes
SSH
chmod 0600 "\$r/etc/shadow"

# --- ownership ------------------------------------------------------------
chown -R 0:0 "\$r/boot" "\$r/lib/firmware/core1.bin" \
	"\$r/root/c1_peek" "\$r/root/install_on_board.sh" \
	"\$r/usr/local/bin" "\$r/etc/network" "\$r/etc/sysctl.d" \
	"\$r/etc/systemd/system" "\$r/etc/fstab" "\$r/etc/hosts" \
	"\$r/etc/hostname" "\$r/etc/shadow" "\$r/etc/resolv.conf" \
	"\$r/etc/ssh/sshd_config.d"
EOF
chmod +x "$STAGE/customize.sh"
fi

# ---------------------------------------------------------------------------
# STAGE_ONLY: stop here. The stage directory is self-contained (sources, the
# cross-built binaries and the customize hook), so the mmdebstrap half can run
# somewhere else (e.g. a container) with REUSE_STAGE=1.
# ---------------------------------------------------------------------------
if [ "${STAGE_ONLY:-0}" = 1 ]; then
	say "Staged only (STAGE_ONLY=1); not building a tarball"
	exit 0
fi

find_mmdebstrap
echo "  mmdebstrap: $MMD"

# ---------------------------------------------------------------------------
# Build
# ---------------------------------------------------------------------------
mkdir -p "$ROOTFS_DIR"
rm -f "$TARBALL"

say "mmdebstrap $SUITE/$ARCH -> $TARBALL"
"$MMD" \
	--mode="$MMD_MODE" \
	--architectures="$ARCH" \
	--variant=minbase \
	--components=main \
	--include="$PKGS" \
	--skip=check/qemu \
	--aptopt='Acquire::Retries "3"' \
	--customize-hook="$STAGE/customize.sh" \
	"$SUITE" "$TARBALL" "$MIRROR"

[ -s "$TARBALL" ] || die "mmdebstrap did not produce $TARBALL"

# ---------------------------------------------------------------------------
# Verify
# ---------------------------------------------------------------------------
say "Verify"
tar -tf "$TARBALL" | sed 's|^\./||' > "$TARBALL.list"
missing=0
# trixie is merged-/usr: /lib is a symlink to usr/lib, so the firmware copy
# lands at usr/lib/firmware/core1.bin in the tarball. The running board's
# /lib/firmware path resolves through the same symlink.
for p in boot/us_beamformer.ko boot/us_beamformer.dtbo boot/core1.bin \
	 boot/core1_stub.bin usr/lib/firmware/core1.bin \
	 usr/local/bin/core1_loader usr/local/bin/udp_ingest \
	 usr/local/bin/us_daemon root/c1_peek usr/local/bin/c1_peek \
	 root/install_on_board.sh \
	 usr/local/bin/cpwc_neon.arm usr/local/bin/setup_rt_ingest.sh \
	 etc/network/interfaces etc/network/interfaces.d/us-beamformer \
	 etc/sysctl.d/99-us-beamformer.conf \
	 etc/systemd/system/us-beamformer.service \
	 etc/systemd/system/multi-user.target.wants/us-beamformer.service \
	 usr/sbin/sshd usr/sbin/ethtool usr/sbin/insmod; do
	if grep -qx "$p" "$TARBALL.list"; then
		printf '  ok   %s\n' "$p"
	else
		printf '  MISS %s\n' "$p" >&2
		missing=1
	fi
done
# systemd-sysv entry points. trixie is merged-/usr: /sbin is a symlink to
# usr/sbin, so the tar carries usr/sbin/init, not sbin/init. Accept either
# layout rather than pinning the tarball to one package version.
for p in init reboot; do
	if grep -qx "sbin/$p" "$TARBALL.list" || \
	   grep -qx "usr/sbin/$p" "$TARBALL.list"; then
		printf '  ok   %s\n' "$p"
	else
		printf '  MISS %s\n' "$p" >&2
		missing=1
	fi
done
[ "$missing" = 0 ] || die "tarball is missing required paths"

{
	echo "suite:    $SUITE"
	echo "arch:     $ARCH"
	echo "mirror:   $MIRROR"
	echo "packages: $PKGS"
	echo "ip:       $IPADDR/$PREFIXLEN gw $GATEWAY"
	echo "hostname: $US_HOSTNAME"
	echo "root pw:  (set from ROOT_PASSWORD)"
	ls -l "$STAGE/fw" "$STAGE/bin"
	sha256sum "$TARBALL"
} > "$TARBALL.manifest"

say "Done"
ls -l "$TARBALL" "$TARBALL.manifest"
echo
echo "Extract onto the rootfs partition (see boot/README.md):"
echo "  sudo mkfs.ext4 -L us-rootfs /dev/sdX3"
echo "  sudo mount /dev/sdX3 /mnt"
echo "  sudo tar -xpf $TARBALL -C /mnt"
echo "  sync && sudo umount /mnt"
