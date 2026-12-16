#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Replay RF into the DE0-Nano-SoC ingest, paced like the real front end.

    uv run python host/replay.py --source carotid --n-pw 3 --frames 300
    uv run python host/replay.py --source chirp  --n-pw 1 --loop

Two sources:

``chirp``
    The synthetic N_pw = 1 chirp from ``boot/README.md`` section 3. A static
    image, useful as a wire/CRC/plumbing check (it is not a phantom).

``carotid``
    ``data/tue_carotid/*.hdf5``: 21 plane-wave transmits at 0, +/-1.8 .. +/-18
    degrees. ``--n-pw`` picks the angles nearest the symmetric set and rejects
    anything outside the ratified +/-21 degree steering limit. Successive
    dataset frames are cycled for pulsatile wall motion.

The datapath has to see the *same* angle order that the fabric's ANGLE_TABLE
was programmed with, so this tool also sends one ``US_DISP_CTRL_SET`` (n_pw +
theta_q21 + gain + ROI) to the display port before streaming, unless
``--no-control`` is given. If a viewer already owns the display socket, set the
mode from the viewer instead: the daemon serves one display client at a time and
a second control connection would sit in the listen backlog.

Pacing is ``host.probe.FramePacer`` with slot 0 at ``--seq0`` (``SeqPacer``), so
a burst starting at 401 does not wait 401 frame periods before its first send.
"""

from __future__ import annotations

import argparse
import glob
import socket
import sys
import time
from pathlib import Path

import numpy as np

from host import display as proto
from host import probe

N_AX = probe.N_AX
N_EL = probe.N_EL
ANGLE_LIMIT_DEG = 21.0
SOURCE_DIR = Path("data/tue_carotid")

# Tracker strip (x0, x1, z0, z1) in fabric grid indices. The aligned set is the
# default since `--align-t0` became the default; the legacy set is what the
# unaligned stream needs. Wall windows live in `host.display.windows_for()`.
ROI_DEFAULT = (120, 151, 135, 295)
ROI_LEGACY = (120, 151, 143, 280)

# Target steering sets, degrees. The dataset's actual angles are chosen nearest.
TARGETS = {
    1: (0.0,),
    3: (-8.0, 0.0, 8.0),
    5: (-16.0, -8.0, 0.0, 8.0, 16.0),
}


class SeqPacer(probe.FramePacer):
    """FramePacer whose slot zero is the burst's first frame_seq."""

    def __init__(self, n_angles: int, seq0: int, *, angle_period_ns: int) -> None:
        super().__init__(n_angles, angle_period_ns=angle_period_ns)
        self.seq_base = seq0

    def slot_of(self, frame_seq: int, angle: int = 0) -> int:
        return super().slot_of(frame_seq - self.seq_base, angle)


def chirp_frame() -> np.ndarray:
    """The synthetic chirp from boot/README.md section 3, (1, n_ax, n_el)."""
    t = np.arange(N_AX, dtype=np.float64)
    s = np.sin(2 * np.pi * (0.02 * t + 1e-5 * t * t))
    apod = np.hanning(N_EL)
    frame = np.empty((1, N_AX, N_EL), np.int16)
    frame[0] = (9000.0 * np.outer(s, apod)).astype(np.int16)
    return frame


def select_angles(polar_rad: np.ndarray, n_pw: int,
                  plane_wave: np.ndarray | None = None) -> list[int]:
    """Index the plane-wave transmits nearest each target, in target order.

    ``plane_wave`` masks the eligible transmits (``focus_distances == 0``);
    without it only the +/-21 degree steering limit is applied. The tue-carotid
    track mixes 128 focused transmits at 0 degrees with 21 plane waves, and the
    focused ones are *not* usable through the plane-wave delay law, so the mask
    matters: without it "nearest 0 degrees" would pick a focused transmit.
    Returns indices in target order (negative, zero, positive), which is the
    order the fabric's ANGLE_TABLE is programmed in.
    """
    if n_pw not in TARGETS:
        raise ValueError(f"n_pw must be one of {tuple(TARGETS)}, got {n_pw}")
    deg = np.degrees(np.asarray(polar_rad, dtype=np.float64))
    ok = np.abs(deg) <= ANGLE_LIMIT_DEG
    if plane_wave is not None:
        ok &= np.asarray(plane_wave, dtype=bool)
    cand = np.flatnonzero(ok)
    if cand.size == 0:
        raise ValueError("dataset has no plane-wave angles inside +/-21 deg")

    picked: list[int] = []
    for want in TARGETS[n_pw]:
        best = int(cand[np.argmin(np.abs(deg[cand] - want))])
        if best in picked:
            raise ValueError(
                f"dataset has no distinct angle near {want:+.1f} deg "
                f"(picked {picked})")
        picked.append(best)
    return picked


class CarotidCycle:
    """Preload `cycle` dataset frames of the selected angles, int16 RF.

    ``align_t0`` re-references each angle to the delay model the fabric
    implements. The tue-carotid record is *leading-edge* referenced: every
    angle is triggered so its earliest element fires at t=0, which leaves a
    per-angle constant in ``t0_delays`` (0.64 us at 0 deg, 3.18 us at 16.2 deg,
    i.e. up to 2.5 mm of depth). Delay *differences* are untouched, so a single
    angle is fine, but compounding five angles at different depths blurs the
    wall and fills the lumen (live measurement: wall/lumen contrast 13.1 dB at
    N_pw 1 -> 4.0 dB at N_pw 5). Slicing each angle starting at its own
    constant removes it and restores 10.9 dB (docs/BENCH_LOG.md).
    """

    def __init__(self, path: Path, n_pw: int, cycle: int,
                 align_t0: bool = True) -> None:
        import h5py
        import hdf5plugin  # noqa: F401 - registers the Blosc filter

        self.path = path
        self.n_pw = n_pw
        self.align_t0 = align_t0
        with h5py.File(path, "r") as f:
            scan = "tracks/track_0/scan"
            polar = np.asarray(f[f"{scan}/polar_angles"][()], dtype=np.float64)
            focus = None
            if f"{scan}/focus_distances" in f:
                focus = np.asarray(f[f"{scan}/focus_distances"][()],
                                   dtype=np.float64)
                focus = np.isfinite(focus) & (np.abs(focus) < 1e-9)
            idx = select_angles(polar, n_pw, focus)
            self.angles_deg = [float(np.degrees(polar[i])) for i in idx]
            self.fs = float(np.asarray(f[f"{scan}/sampling_frequency"][()]))
            self.fc = float(np.asarray(
                f[f"{scan}/center_frequency"][()]
                if f"{scan}/center_frequency" in f
                else f["probe/probe_center_frequency"][()]))
            self.c = (float(np.asarray(f[f"{scan}/sound_speed"][()]))
                      if f"{scan}/sound_speed" in f else 1540.0)
            self.element_x = np.asarray(f["probe/probe_geometry"][()],
                                        dtype=np.float64)[:, 0].copy()

            self.shift_samples = [0] * n_pw
            if align_t0:
                self.shift_samples = self._t0_shift(f, scan, polar, idx)
            n_extra = max(0, max(self.shift_samples))

            raw = f["tracks/track_0/data/raw_data"]
            n_frames = int(raw.shape[0])
            take = max(1, min(cycle, n_frames))
            self.frames = np.zeros((take, n_pw, N_AX, N_EL), dtype=np.int16)
            # h5py needs increasing indices; read in stored order, then put
            # the rows back into target order.
            order = np.sort(np.asarray(idx))
            back = [int(np.flatnonzero(order == v)[0]) for v in idx]
            for k in range(take):
                # Only the selected transmits: a full frame is 149 x 2176 x 128
                # int16 (83 MB), five angles are 4.6 MB.
                slab = np.asarray(raw[k, order, :N_AX + n_extra, :, 0])
                if slab.shape != (n_pw, N_AX + n_extra, N_EL):
                    raise ValueError(
                        f"{path}: unexpected slab shape {slab.shape}")
                for j, n in enumerate(self.shift_samples):
                    if n >= 0:
                        self.frames[k, j] = slab[back[j], n:n + N_AX]
                    else:
                        self.frames[k, j, -n:] = slab[back[j], :N_AX + n]

    @staticmethod
    def _t0_shift(f, scan: str, polar: np.ndarray, idx: list[int]) -> list[int]:
        """Per-angle leading-edge constant, in RF samples (rounded)."""
        fs = float(np.asarray(f[f"{scan}/sampling_frequency"][()]))
        if f"{scan}/sound_speed" in f:
            c = float(np.asarray(f[f"{scan}/sound_speed"][()]))
        else:
            c = 1540.0
        geometry = np.asarray(f["probe/probe_geometry"][()], dtype=np.float64)
        element_x = geometry[:, 0]
        if f"{scan}/initial_times" in f:
            init = np.asarray(f[f"{scan}/initial_times"][()], dtype=np.float64)
        else:
            init = np.abs(element_x).max() * np.abs(np.sin(polar)) / c
        if f"{scan}/t0_delays" not in f:
            return [0] * len(idx)
        t0 = np.asarray(f[f"{scan}/t0_delays"][()], dtype=np.float64)
        sub = np.asarray(idx, dtype=np.intp)
        model = (init[sub][:, None]
                 + element_x[None, :] * np.sin(polar[sub])[:, None] / c)
        return [int(round(v)) for v in (t0[sub] - model).mean(axis=1) * fs]

    def frame(self, i: int) -> np.ndarray:
        return self.frames[i % self.frames.shape[0]]

    def dataset(self, i: int):
        """One cycle frame as a ``host.dataset.Dataset`` for ``ref_fixed``.

        ``t0_delays``/``initial_times`` are zero because the fabric (and
        ``ref_fixed``) apply no per-angle constant: the RF slices already carry
        the re-referencing, which is the whole point of ``align_t0``.
        """
        from host.dataset import Dataset

        return Dataset(
            name=f"{self.path.name} frame {i}",
            probe="l11-5v",
            fs=self.fs,
            fc=self.fc,
            c=self.c,
            element_x=self.element_x,
            angles=np.radians(np.asarray(self.angles_deg, dtype=np.float64)),
            t0_delays=np.zeros((self.n_pw, self.element_x.size)),
            initial_times=np.zeros(self.n_pw),
            samples=np.ascontiguousarray(self.frame(i), dtype=np.int16),
        )

    def __len__(self) -> int:
        return int(self.frames.shape[0])


def find_carotid() -> Path:
    paths = sorted(glob.glob(str(SOURCE_DIR / "*.hdf5")))
    if not paths:
        raise FileNotFoundError(f"no {SOURCE_DIR}/*.hdf5 on disk")
    return Path(paths[0])


def send_control(host: str, port: int, *, n_pw: int, angles_deg,
                 gain_shift: int, roi, log_ref_peak: int = 0,
                 timeout: float = 5.0) -> proto.ControlPacket:
    """One US_DISP_CTRL_SET; returns the ACK. Raises on a rejected command."""
    ctrl = proto.ControlPacket(
        seq=int(time.time() * 1000) & 0xFFFF,
        n_pw=n_pw,
        gain_shift=gain_shift,
        log_ref_peak=log_ref_peak,
        roi_x0=roi[0], roi_x1=roi[1], roi_z0=roi[2], roi_z1=roi[3],
        theta_q21=tuple(int(round(np.radians(a) * (1 << 21)))
                        for a in list(angles_deg) + [0.0] * (proto.ANGLES_MAX
                                                            - len(angles_deg))),
    )
    with socket.create_connection((host, port), timeout=timeout) as sock:
        sock.sendall(ctrl.to_bytes())
        buf = b""
        while len(buf) < proto.CTRL_LEN:
            part = sock.recv(proto.CTRL_LEN - len(buf))
            if not part:
                raise ConnectionError("display socket closed before the ACK")
            buf += part
    ack = proto.ControlPacket.from_bytes(buf)
    if not ack.ack_ok:
        raise RuntimeError(f"control rejected: {ack.acks()}")
    return ack


def stream_source(frames, n_pw: int, host: str, port: int, *, seq0: int,
                  frames_out: int, loop: bool, angle_ms: float,
                  report_every: int = 100) -> dict:
    """Pace and send frames; returns the send statistics."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 1 << 22)
    pacer = SeqPacer(n_pw, seq0, angle_period_ns=int(angle_ms * 1e6))
    one_pass = len(frames) if hasattr(frames, "__len__") else 1
    limit = frames_out if frames_out else (None if loop else one_pass)

    sent_bytes = 0
    sent_frames = 0
    t0 = time.monotonic()
    seq = seq0
    try:
        while limit is None or sent_frames < limit:
            rf = frames.frame(sent_frames) if hasattr(frames, "frame") else frames
            sent_bytes += probe.send_frame(sock, (host, port), rf,
                                           frame_seq=seq, pacer=pacer)
            sent_frames += 1
            if report_every and sent_frames % report_every == 0:
                dt = time.monotonic() - t0
                print(f"  {sent_frames} frames, {sent_frames / dt:.1f} FPS, "
                      f"seq {seq}", flush=True)
            seq = (seq + 1) & 0xFFFFFFFF
    except KeyboardInterrupt:
        pass
    finally:
        sock.close()
    dt = time.monotonic() - t0
    st = pacer.stats
    return {
        "frames": sent_frames,
        "bytes": sent_bytes,
        "elapsed_s": dt,
        "target_fps": pacer.fps,
        "pacing_fps": sent_frames / dt if dt else 0.0,
        "late_mean_ms": st.mean_late_ns / 1e6,
        "late_max_ms": st.max_late_ns / 1e6,
        "overruns": st.overruns,
        "bad": 0,
    }


def parse_args(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--host", default="192.168.10.2")
    ap.add_argument("--rf-port", type=int, default=5000)
    ap.add_argument("--display-port", type=int, default=7000)
    ap.add_argument("--source", choices=("chirp", "carotid"), default="carotid")
    ap.add_argument("--n-pw", type=int, choices=(1, 3, 5), default=1)
    ap.add_argument("--angle-ms", type=float, default=None,
                    help="per-angle pacing period (default: the locked production "
                         "slot, 18.0 / 18.0 / 19.0 ms for N_pw 1/3/5)")
    ap.add_argument("--frames", type=int, default=0,
                    help="frames to send (0 = one pass, or forever with --loop)")
    ap.add_argument("--loop", action="store_true",
                    help="keep sending (cycles the dataset frames)")
    ap.add_argument("--seq0", type=int, default=1,
                    help="first wire frame_seq of the burst")
    ap.add_argument("--cycle", type=int, default=24,
                    help="carotid: dataset frames preloaded for pulsatile motion")
    ap.add_argument("--file", default="", help="carotid: explicit .hdf5 path")
    ap.add_argument("--gain", type=int, default=0)
    ap.add_argument("--roi", type=lambda s: tuple(int(v) for v in s.split(",")),
                    default=None,
                    help=f"x0,x1,z0,z1 (default {ROI_DEFAULT} aligned, "
                         f"{ROI_LEGACY} with --no-align-t0)")
    ap.add_argument("--align-t0", action=argparse.BooleanOptionalAction,
                    default=True,
                    help="carotid: slice each angle at its own t0 constant so "
                         "N_pw > 1 compounding is depth-aligned (default on; "
                         "--no-align-t0 reproduces the legacy byte stream)")
    ap.add_argument("--no-control", action="store_true",
                    help="do not send US_DISP_CTRL_SET (a viewer owns the socket)")
    ap.add_argument("--dry-run", action="store_true",
                    help="build the source and report the angle set, send nothing")
    return ap.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    if args.angle_ms is None:
        args.angle_ms = probe.silicon_angle_period_ns(args.n_pw) / 1e6
    if args.roi is None:
        args.roi = ROI_DEFAULT if args.align_t0 else ROI_LEGACY
    if len(args.roi) != 4:
        print("--roi must be x0,x1,z0,z1", file=sys.stderr)
        return 2

    if args.source == "chirp":
        rf = chirp_frame()
        frames = rf
        angles: list[float] = [0.0]
        note = "synthetic chirp (boot/README.md section 3)"
    else:
        path = Path(args.file) if args.file else find_carotid()
        frames = CarotidCycle(path, args.n_pw, args.cycle,
                              align_t0=args.align_t0)
        angles = list(frames.angles_deg)
        note = (f"{path.name}: {len(frames)} frames cycled, angles "
                f"{', '.join(f'{a:+.1f}' for a in angles)} deg")
        if args.align_t0:
            note += f", t0 shift {frames.shift_samples} samples"

    print(f"source           {note}")
    print(f"mode             N_pw={args.n_pw}, {args.angle_ms:.2f} ms/angle, "
          f"{1e3 / (args.n_pw * args.angle_ms):.1f} FPS")

    if args.dry_run:
        return 0

    if not args.no_control:
        try:
            ack = send_control(args.host, args.display_port,
                               n_pw=args.n_pw, angles_deg=angles,
                               gain_shift=args.gain, roi=args.roi)
            print(f"control          ACK seq {ack.seq}: {ack.acks()}")
        except (OSError, RuntimeError) as exc:
            print(f"control FAILED: {exc}", file=sys.stderr)
            return 2

    print(f"streaming        {args.host}:{args.rf_port}, seq0 {args.seq0}")
    try:
        st = stream_source(frames, args.n_pw, args.host, args.rf_port,
                           seq0=args.seq0, frames_out=args.frames,
                           loop=args.loop, angle_ms=args.angle_ms)
    except OSError as exc:
        print(f"stream FAILED: {exc}", file=sys.stderr)
        return 2

    print(f"sent             {st['frames']} frames, {st['bytes'] / 1e6:.1f} MB, "
          f"{st['pacing_fps']:.1f} FPS (target {st['target_fps']:.1f}), "
          f"late mean {st['late_mean_ms']:.2f} ms max "
          f"{st['late_max_ms']:.2f} ms, overruns {st['overruns']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
