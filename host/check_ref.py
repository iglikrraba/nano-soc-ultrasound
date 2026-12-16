#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Hardware-vs-model numerical parity check for the CPWC datapath.

    uv run python -m host.check_ref --source carotid --n-pw 3
    uv run python -m host.check_ref --source chirp --n-pw 1
    uv run python -m host.check_ref --source carotid --n-pw 5 --png host/out/parity.png

What it proves, and why each step is there:

* The same int16 RF frame is streamed over UDP :5000 **at least six times**.
  Five identical frames make ``auto_peak`` latch ``LOG_REF_PEAK`` to that
  frame's exact ``FRAME_PEAK_ENV`` before the frame we score, so the comparison
  is not off by the documented one-frame peak lag.
* One ``US_DISP_CTRL_SET`` programmes ``N_pw``, the exact steered
  ``theta_q21`` table, ``gain_shift = 0``, ``debug_x2 = 0`` and
  ``log_ref_peak = 0`` (auto). Sending the angle table is not optional: the
  daemon writes it into the fabric's ANGLE_TABLE, and a zero table would
  beamform every angle at 0 degrees.
* A fresh display frame is captured (``STALE_RF == 0``, ``crc_ok``,
  ``drops == 0``) and compared with ``host/ref_fixed.py`` - the integer model
  the fabric was signed off against - on the fabric's own 256 x 768 grid.
  ``FixedResult.display`` is ``(x, z)``; the wire payload is ``(z, x)``, so the
  model is transposed before scoring.

Output is deliberately numeric: ``max_abs_lsb``, ``mean_abs_lsb``, PSNR and
Pearson. "The image looks right" is never the gate.

Offline mode (``--offline``) skips the board and scores the model against
itself (0 LSB), so the scoring path and the CLI are testable in CI.
"""

from __future__ import annotations

import argparse
import socket
import sys
import threading
import time
from dataclasses import dataclass
from pathlib import Path

import numpy as np

from host import display as proto
from host import probe
from host import ref_fixed as fx
from host import ref_fp64 as fp

GRID_X, GRID_Z = 256, 768
X0_MM, X1_MM, Z0_MM, Z1_MM = -19.05, 19.05, 5.0, 35.0
#: Per-angle pacing comes from ``probe.silicon_angle_period_ns``: the locked
#: production slot (18.0 / 18.0 / 19.0 ms), not the 15.73 ms DAS compute floor.
#: ``ANGLE_MS`` is only the N_pw 1 slot, kept for callers that predate the map.
ANGLE_MS = 18.0
MIN_FRAMES = 6


# --------------------------------------------------------------------------
# RF source: what is streamed and what the model beamforms
# --------------------------------------------------------------------------
@dataclass
class RFSource:
    ds: object                  # host.dataset.Dataset (for ref_fixed)
    samples: np.ndarray         # (n_pw, n_ax, n_el) int16, streamed verbatim
    angles_deg: list[float]
    description: str

    @property
    def n_pw(self) -> int:
        return int(self.samples.shape[0])


def _dataset(samples, angles_deg, *, name, fs=31.25e6, fc=7.8125e6,
             c=1540.0, n_el=128, pitch=0.3e-3):
    from host.dataset import Dataset

    samples = np.ascontiguousarray(samples, dtype=np.int16)
    n_ang = samples.shape[0]
    x = (np.arange(n_el) - (n_el - 1) / 2.0) * pitch
    angles = np.radians(np.asarray(angles_deg, dtype=np.float64))
    return Dataset(
        name=name, probe="l11-5v", fs=fs, fc=fc, c=c,
        element_x=x, angles=angles,
        t0_delays=np.zeros((n_ang, n_el)),
        initial_times=np.zeros(n_ang),
        samples=samples,
    )


def build_source(source: str, n_pw: int, *, dataset: str = "",
                 frame: int = 0, align_t0: bool = True) -> RFSource:
    """The chirp or one fixed carotid frame, in the fabric's angle order."""
    from host import replay

    if source == "chirp":
        samples = replay.chirp_frame()
        if n_pw != 1:
            raise ValueError("the synthetic chirp is a single 0 degree frame")
        angles = [0.0]
        desc = "synthetic chirp (boot/README.md section 3)"
    elif source == "carotid":
        path = Path(dataset) if dataset else replay.find_carotid()
        cyc = replay.CarotidCycle(path, n_pw, 1, align_t0=align_t0)
        samples = np.ascontiguousarray(cyc.frames[frame % len(cyc)])
        angles = list(cyc.angles_deg)
        desc = (f"{path.name} frame {frame}: "
                + ", ".join(f"{a:+.1f}" for a in angles) + " deg")
        if align_t0:
            desc += f" (t0-aligned {cyc.shift_samples})"
    else:
        raise ValueError(f"unknown source {source!r}")

    ds = _dataset(samples, angles, name=source)
    return RFSource(ds=ds, samples=np.ascontiguousarray(samples),
                    angles_deg=[float(a) for a in angles],
                    description=desc)


# --------------------------------------------------------------------------
# UDP RF sender
# --------------------------------------------------------------------------
class RfSender(threading.Thread):
    """Stream one fixed RF frame forever (until stop()) at the real pace."""

    def __init__(self, host: str, port: int, source: RFSource,
                 seq0: int = 1, angle_ms: float | None = None) -> None:
        super().__init__(daemon=True, name="rf-sender")
        self.host = host
        self.port = port
        self.source = source
        self.seq0 = seq0
        if angle_ms is None:
            angle_ms = probe.silicon_angle_period_ns(source.n_pw) / 1e6
        self.angle_ms = angle_ms
        self.sent = 0
        self.error: str | None = None
        self._stop = threading.Event()

    def stop(self) -> None:
        self._stop.set()

    def run(self) -> None:
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 4 << 20)
        pacer = probe.FramePacer(self.source.n_pw,
                                 angle_period_ns=int(self.angle_ms * 1e6))
        seq = self.seq0
        try:
            while not self._stop.is_set():
                probe.send_frame(sock, (self.host, self.port),
                                 self.source.samples, frame_seq=seq,
                                 pacer=pacer)
                seq = (seq + 1) & 0xFFFFFFFF
                self.sent += 1
        except OSError as exc:          # pragma: no cover - board only
            self.error = str(exc)
        finally:
            sock.close()


# --------------------------------------------------------------------------
# Display side
# --------------------------------------------------------------------------
def control(source: RFSource, roi, *, gain: int = 0, debug_x2: int = 0,
            seq: int = 1, align_t0: bool = True,
            windows: dict | None = None) -> proto.ControlPacket:
    theta = tuple(deg_to_q21(a) for a in source.angles_deg)
    theta += (0,) * (proto.ANGLES_MAX - len(theta))
    w = dict(proto.windows_for(align_t0) if windows is None else windows)
    w.update(roi_x0=roi[0], roi_x1=roi[1], roi_z0=roi[2], roi_z1=roi[3])
    return proto.ControlPacket(
        seq=seq, type=proto.CTRL_SET, n_pw=source.n_pw,
        gain_shift=gain, debug_x2=debug_x2, log_ref_peak=0,
        theta_q21=theta,
        **w,
    )


def deg_to_q21(deg: float) -> int:
    return int(round(float(deg) * np.pi / 180.0 * (1 << 21)))


def capture(host: str, port: int, ctrl: proto.ControlPacket, source: RFSource,
            *, min_frames: int = MIN_FRAMES, timeout: float = 20.0,
            expect_npw: int | None = None, rf_port: int = 5000):
    """Send control, stream RF, and return (record, frames_seen, fps).

    One display client at a time: the socket is opened once, used for the
    control SET and the records, then closed. The RF sender is started after
    the control ACK so the fabric is already in the requested mode.
    """
    reader = proto.RecordReader()
    seen: list[proto.FrameRecord] = []
    fresh: list[tuple[float, proto.FrameRecord]] = []
    t0 = time.monotonic()
    with socket.create_connection((host, port), timeout=5.0) as sock:
        sock.settimeout(0.5)
        sock.sendall(ctrl.to_bytes())
        ack = proto.ControlPacket.from_bytes(_recv_exact(sock, proto.CTRL_LEN))
        if not ack.ack_ok:
            raise RuntimeError(f"control rejected: {ack.acks()}")

        sender = RfSender(host, rf_port, source)
        sender.start()
        try:
            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                try:
                    data = sock.recv(1 << 20)
                except socket.timeout:
                    continue
                if not data:
                    raise ConnectionError("display stream closed")
                for rec in reader.feed(data):
                    seen.append(rec)
                    if rec.header.stale_rf or not rec.crc_ok:
                        continue
                    fresh.append((time.monotonic(), rec))
                    if (len(fresh) >= min_frames
                            and rec.header.drops == 0
                            and (expect_npw is None
                                 or rec.header.n_pw == expect_npw)):
                        span = fresh[-1][0] - fresh[0][0]
                        fps = (len(fresh) - 1) / span if span > 0 else 0.0
                        return rec, len(fresh), fps
        finally:
            sender.stop()
            sender.join(timeout=2.0)
    if not seen:
        raise TimeoutError(f"no display frame in {timeout:.0f}s")
    raise TimeoutError(
        f"no fresh frame in {timeout:.0f}s ({len(seen)} records, "
        f"{len(fresh)} fresh; last stale_rf={seen[-1].header.stale_rf} "
        f"drops={seen[-1].header.drops} crc_ok={seen[-1].crc_ok})")


def _recv_exact(sock: socket.socket, n: int) -> bytes:
    buf = b""
    while len(buf) < n:
        part = sock.recv(n - len(buf))
        if not part:
            raise ConnectionError("display socket closed before the ACK")
        buf += part
    return buf


# --------------------------------------------------------------------------
# Model and scoring
# --------------------------------------------------------------------------
def fabric_grid() -> fp.Grid:
    return fp.Grid.from_roi(X0_MM, X1_MM, GRID_X, Z0_MM, Z1_MM, GRID_Z)


def model_display(source: RFSource, peak_env: int, *, gain_shift: int = 0,
                  debug_x2: int = 0) -> tuple[np.ndarray, object]:
    """``ref_fixed`` display, transposed to the wire's (768, 256) layout."""
    cfg = fx.FixedConfig(
        gain_shift=int(gain_shift),
        ref_peak=int(peak_env) if peak_env else None,
        db_per_lsb=0.235 if not debug_x2 else 0.47,
    )
    res = fx.beamform_fixed(source.ds, fabric_grid(), cfg=cfg)
    return np.ascontiguousarray(res.display.T), res


def compare(live: np.ndarray, model: np.ndarray) -> dict:
    """Integer/LSB parity statistics for two uint8 images of the same shape."""
    a = np.asarray(live).astype(np.int16)
    b = np.asarray(model).astype(np.int16)
    if a.shape != b.shape:
        raise ValueError(f"shape mismatch: live {a.shape} vs model {b.shape}")
    diff = a - b
    mse = float(np.mean(diff.astype(np.float64) ** 2))
    psnr = float("inf") if mse == 0.0 else float(10.0 * np.log10(255.0 ** 2 / mse))
    a_std = float(a.std())
    b_std = float(b.std())
    if a.size > 1 and (a_std == 0.0 or b_std == 0.0):
        # Two constant images compare equal in every LSB statistic. That is
        # a vacuous pass, not evidence that the fabric and the model agree.
        raise ValueError(
            "vacuous comparison: live std %.3f, model std %.3f LSB; "
            "a constant image cannot prove parity" % (a_std, b_std))
    if a.size > 1:
        pearson = float(np.corrcoef(a.ravel(), b.ravel())[0, 1])
    else:
        pearson = float("nan")
    return {
        "max_abs_lsb": int(np.abs(diff).max(initial=0)),
        "mean_abs_lsb": float(np.abs(diff).mean()),
        "rmse_lsb": float(np.sqrt(mse)),
        "psnr_db": psnr,
        "pearson_r": pearson,
        "exact_fraction": float(np.mean(diff == 0)),
        "live_mean": float(a.mean()),
        "model_mean": float(b.mean()),
    }


def save_png(live, model, path, title=""):
    import matplotlib

    matplotlib.use("Agg", force=True)
    import matplotlib.pyplot as plt

    diff = np.abs(live.astype(np.int16) - model.astype(np.int16))
    ext = (X0_MM, X1_MM, Z1_MM, Z0_MM)
    fig, ax = plt.subplots(1, 3, figsize=(13.0, 5.6))
    for a, img, t, lim in (
        (ax[0], live, "FPGA", (0, 255)),
        (ax[1], model, "ref_fixed", (0, 255)),
        (ax[2], diff, "|FPGA - model| [LSB]", (0, max(1, int(diff.max())))),
    ):
        im = a.imshow(img, cmap="gray", vmin=lim[0], vmax=lim[1],
                      extent=ext, aspect="equal", interpolation="nearest",
                      origin="upper")
        a.set_title(t)
        a.set_xlabel("x [mm]")
        a.set_ylabel("z [mm]")
        fig.colorbar(im, ax=a, fraction=0.035)
    if title:
        fig.suptitle(title, fontsize=10)
    fig.tight_layout()
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(path, dpi=130)
    plt.close(fig)


# --------------------------------------------------------------------------
# CLI
# --------------------------------------------------------------------------
ROI_DEFAULT = (120, 151, 135, 295)      # --align-t0 (the default)
ROI_LEGACY = (120, 151, 143, 280)       # --no-align-t0


def telemetry_peak_error(h: proto.FrameHeader) -> str | None:
    """A gated frame must carry Core 1's live peak, not a model fallback.

    ``model_display(source, 0)`` silently substitutes the model's own envelope
    peak when telemetry is missing, which turns the ref_peak half of the
    parity check into a tautology. Under the arm gate the frame is armed by a
    real ingest, so a zero/invalid peak is a telemetry failure that must be
    reported, not papered over.
    """
    if not h.arm_gate:
        return None
    if not h.telemetry_valid:
        return ("arm-gated frame has FLAG_TELEMETRY_VALID clear: Core 1 "
                "peak_env is unavailable, refusing to score against a "
                "model-derived reference")
    if h.peak_env == 0:
        return ("arm-gated frame carries peak_env = 0: Core 1 telemetry "
                "has no FRAME_PEAK_ENV, refusing to score against a "
                "model-derived reference")
    return None


def run_live(args) -> int:
    src = build_source(args.source, args.n_pw, dataset=args.data,
                       frame=args.frame, align_t0=args.align_t0)
    ctrl = control(src, args.roi, gain=args.gain, align_t0=args.align_t0)
    print(f"source   {src.description}")
    print(f"control  N_pw {src.n_pw}, angles "
          f"{[round(np.degrees(t / (1 << 21)), 1) for t in ctrl.theta_q21[:src.n_pw]]}"
          f" deg, gain {ctrl.gain_shift}, log_ref_peak 0 (auto)")
    rec, n, fps = capture(args.host, args.port, ctrl, src,
                          min_frames=args.min_frames, timeout=args.timeout,
                          expect_npw=args.n_pw, rf_port=args.rf_port)
    h = rec.header
    print(f"capture  {n} frames, {fps:.1f} FPS, seq {h.frame_seq}, "
          f"N_pw {h.n_pw}, peak_env {h.peak_env}, drops {h.drops}, "
          f"crc_ok {rec.crc_ok}, stale_rf {h.stale_rf}")
    if h.stale_rf or not rec.crc_ok or h.drops != 0:
        print("FAIL: the captured frame is not clean", file=sys.stderr)
        return 1
    peak_error = telemetry_peak_error(h)
    if peak_error is not None:
        print(f"FAIL: {peak_error}", file=sys.stderr)
        return 1

    model, res = model_display(src, h.peak_env, gain_shift=ctrl.gain_shift,
                               debug_x2=ctrl.debug_x2)
    if h.peak_env and int(res.stats["env_peak_mag"]) != int(h.peak_env):
        print(f"note: model envelope peak {res.stats['env_peak_mag']} != "
              f"FRAME_PEAK_ENV {h.peak_env}")
    st = compare(rec.image(), model)
    print(f"parity   max {st['max_abs_lsb']} LSB, mean "
          f"{st['mean_abs_lsb']:.3f} LSB, RMSE {st['rmse_lsb']:.3f}, "
          f"PSNR {st['psnr_db']:.2f} dB, Pearson {st['pearson_r']:.6f}, "
          f"exact {100.0 * st['exact_fraction']:.2f}%")
    if args.png:
        save_png(rec.image(), model, args.png,
                 f"{args.source} N_pw {src.n_pw}: max {st['max_abs_lsb']} LSB, "
                 f"PSNR {st['psnr_db']:.1f} dB")
        print(f"wrote    {args.png}")
    ok = (st["max_abs_lsb"] <= args.max_lsb
          and st["psnr_db"] >= args.min_psnr)
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1


def run_offline(args) -> int:
    src = build_source(args.source, args.n_pw, dataset=args.data,
                       frame=args.frame, align_t0=args.align_t0)
    model, _ = model_display(src, 0)
    st = compare(model, model)
    print(f"offline  {src.description}: model vs itself -> "
          f"max {st['max_abs_lsb']} LSB, PSNR {st['psnr_db']}, "
          f"Pearson {st['pearson_r']}")
    return 0 if st["max_abs_lsb"] == 0 else 1


def parse_args(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--host", default="192.168.10.2")
    ap.add_argument("--port", type=int, default=7000)
    ap.add_argument("--rf-port", type=int, default=5000)
    ap.add_argument("--source", choices=("chirp", "carotid"), default="carotid")
    ap.add_argument("--n-pw", type=int, choices=(1, 3, 5), default=1)
    ap.add_argument("--data", default="", help="carotid: explicit .hdf5 path")
    ap.add_argument("--frame", type=int, default=0,
                    help="carotid: dataset frame to stream (fixed for the run)")
    ap.add_argument("--align-t0", action=argparse.BooleanOptionalAction,
                    default=True,
                    help="carotid: per-angle t0 alignment for N_pw > 1 "
                         "(default on; --no-align-t0 is the legacy stream)")
    ap.add_argument("--gain", type=int, default=0)
    ap.add_argument("--roi", type=lambda s: tuple(int(v) for v in s.split(",")),
                    default=None,
                    help=f"x0,x1,z0,z1 (default {ROI_DEFAULT} aligned, "
                         f"{ROI_LEGACY} with --no-align-t0)")
    ap.add_argument("--min-frames", type=int, default=MIN_FRAMES,
                    help="frames streamed before the scored one (auto_peak lag)")
    ap.add_argument("--timeout", type=float, default=25.0)
    ap.add_argument("--png", default="", help="write a 3-panel parity PNG")
    ap.add_argument("--max-lsb", type=int, default=1,
                    help="pass threshold on max |diff| (sign-off is 0)")
    ap.add_argument("--min-psnr", type=float, default=60.0)
    ap.add_argument("--offline", action="store_true",
                    help="score the model against itself; no board")
    return ap.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    if args.roi is None:
        args.roi = ROI_DEFAULT if args.align_t0 else ROI_LEGACY
    if len(args.roi) != 4:
        print("--roi must be x0,x1,z0,z1", file=sys.stderr)
        return 2
    try:
        return run_offline(args) if args.offline else run_live(args)
    except (OSError, RuntimeError, TimeoutError, ConnectionError,
            ValueError) as exc:
        print(f"check_ref: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
