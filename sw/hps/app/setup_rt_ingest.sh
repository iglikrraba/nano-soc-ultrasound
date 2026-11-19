#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
#
# setup_rt_ingest.sh - one-shot rootfs hardening for the RF ingest path.
#
# Run as root on the DE0-Nano-SoC once per boot (or from systemd):
#   sw/hps/app/setup_rt_ingest.sh
#
# It fixes the two kernel limits the ingest cannot raise from user space:
#   net.core.rmem_max      the ceiling for SO_RCVBUF; below 4 MiB a 5-angle
#                          burst (2.29 MB) can overrun the socket between two
#                          recvmmsg() calls.
#   net.core.netdev_max_backlog  keep the NIC queue from dropping bursts
#                          before the socket sees them.
#
# SCHED_FIFO is *not* configured here: udp_ingest tries it itself and falls back
# to SCHED_OTHER with a warning. Run the receiver as root to get RT.
set -eu

RMEM=4194304
BACKLOG=4096
BINDIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
INGEST="$BINDIR/udp_ingest"

if [ "$(id -u)" -ne 0 ]; then
	echo "$0: must run as root (sysctl net.core.rmem_max)" >&2
	exit 1
fi

current=$(sysctl -n net.core.rmem_max)
if [ "$current" -lt "$RMEM" ]; then
	echo "net.core.rmem_max: $current -> $RMEM"
	sysctl -w "net.core.rmem_max=$RMEM" >/dev/null
else
	echo "net.core.rmem_max: $current (>= $RMEM)"
fi

current=$(sysctl -n net.core.rmem_default)
if [ "$current" -lt "$RMEM" ]; then
	sysctl -w "net.core.rmem_default=$RMEM" >/dev/null
fi

current=$(sysctl -n net.core.netdev_max_backlog)
if [ "$current" -lt "$BACKLOG" ]; then
	echo "net.core.netdev_max_backlog: $current -> $BACKLOG"
	sysctl -w "net.core.netdev_max_backlog=$BACKLOG" >/dev/null
fi

if [ -x "$INGEST" ]; then
	echo "ready: $INGEST --arena --prio 80 --port <port>"
else
	echo "warning: $INGEST not built; run make -C sw/hps/app" >&2
fi
