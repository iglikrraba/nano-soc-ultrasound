#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""One-shot live validation of the fabric -> daemon -> host display path.

    uv run python -m host.check_live                 # 120 frames from .2:7000
    uv run python -m host.check_live --expect-npw 3 --png host/out/live
    uv run python -m host.check_live --static         # synthetic chirp source

It is deliberately a *checker*, not a viewer: every assertion is something the
wire can prove, so "the image looks plausible" is never the gate.

What it verifies, and what each check means
-------------------------------------------
crc          the daemon's payload_crc32 equals a local CRC of the pixels. The
             daemon snapshots the bank once and CRCs that snapshot, so a match
             also proves the header describes the bytes actually sent.
seq          frame_seq increases monotonically on the 16-bit circle (no reuse,
             no reset mid-run; 65535 -> 0 is a wrap, not a regression), and the
             calibration frame (FRAME_SEQ 1) never appears as the first frame.
telemetry    US_DISP_FLAG_TELEMETRY_VALID, and telemetry_frame_seq tracks the
             pixel frame_seq (<= 2 behind): Core 1 is running and its result is
             for this frame, not a much older one.
fresh        US_DISP_FLAG_STALE_RF is never set. That flag is raised when no RF
             frame completed since the previous export, i.e. when the fabric
             re-beamformed old DDR - a valid CRC for the wrong acquisition.
drops        `drops` is 0 on every frame after the first. It is a level (the
             last ingest frame's missing-datagram count), so a frame lost in
             the middle of a run has a valid CRC and plausible pixels and is
             only detectable here.
rate         wall-clock FPS matches the locked paced rate per mode within 20 %
             (`probe.silicon_n_pw_fps`: 55.56 / 18.52 / 10.53 FPS at the
             18 / 18 / 19 ms angle slot); the n_pw in the header is the
             fabric's compounding depth for that frame.
scan         every scan_us is non-zero and below one full frame of ROI reads,
             and frames_missed does not advance: Core 1 keeps up with the
             fabric (0 missed frames).
walls        the tracker result is plausible (diameter in 0..50 mm, span
             ordered) whenever it reports walls; low contrast is a warning.
pixels       how many frames share a payload CRC. A moving source must produce
             distinct images; a static source (chirp) must produce exactly one,
             and the run is only meaningful if frame_seq still advances.

Provenance (that the pixels are the FPGA's, not the sender's)
-------------------------------------------------------------
The RF sender writes DDR3 through the ingest; only the fabric's F2S_2 master
writes PIXEL_POOL. These three tests use that:

1. Stop the RF stream and keep the display open. Without the ADR-0004 arm
   gate, `frame_seq` keeps advancing (the driver re-arms on FRAME_DONE) and
   `STALE_RF` becomes set while the image freezes. With the gate on, `frame_seq`
   stops advancing instead: no new frame is armed, so nothing is exported. A
   host-side image generator would do neither.
2. Change the steering set (`N_pw` or angles) with the same RF frame. The image
   changes because the fabric reprograms its delay coefficients; the packet
   payload is identical, so this proves the image is computed, not forwarded.
3. `LOG_REF_PEAK` / `gain_shift` changes move the pixel histogram by their
   documented scale (0.235 vs 0.47 dB/LSB in debug x2) without touching the RF.

For the same numbers read independently, run `c1_peek` on the board while this
runs: its FRAME_SEQ / FRAME_PEAK_ENV / N_PW must match the wire header, and its
`USTK` block must report the same `scan_us`/`frames_missed`.
"""

from __future__ import annotations

import argparse
import socket
import sys
import time
from pathlib import Path

import numpy as np

from host import display as proto
from host import probe

# Compounded frame rate per mode at the locked production angle slot
# (probe.silicon_angle_period_ns: 18 / 18 / 19 ms = 55.56 / 18.52 / 10.53 FPS),
# the same single source check_ref / capture / arm_gate_signoff pace with.
EXPECTED_FPS = {n_pw: probe.silicon_n_pw_fps(n_pw) for n_pw in (1, 3, 5)}
CALIBRATION_SEQ = 1          # LOG_REF_PEAK = 0 frame, never exported
SEQ_MOD = 1 << 16            # FRAME_SEQ is a 16-bit completed-frame count


def serial_delta(a: int, b: int) -> int:
    """Signed distance a -> b on the 16-bit FRAME_SEQ circle.

    65535 -> 0 is +1, not -65535. The fabric publishes a 16-bit counter, so
    every ordering test on the wire has to use serial arithmetic.
    """
    d = (int(b) - int(a)) & (SEQ_MOD - 1)
    return d - SEQ_MOD if d >= SEQ_MOD // 2 else d


class Report:
    def __init__(self) -> None:
        self.failures = 0
        self.warnings = 0

    def _line(self, tag: str, text: str) -> None:
        print(f"{tag:<5} {text}")

    def ok(self, name: str, text: str = "") -> None:
        self._line("PASS", f"{name}{': ' + text if text else ''}")

    def fail(self, name: str, text: str) -> None:
        self.failures += 1
        self._line("FAIL", f"{name}: {text}")

    def warn(self, name: str, text: str) -> None:
        self.warnings += 1
        self._line("WARN", f"{name}: {text}")

    def check(self, cond: bool, name: str, text: str = "") -> bool:
        if cond:
            self.ok(name, text)
        else:
            self.fail(name, text)
        return cond


def collect(host: str, port: int, frames: int, timeout: float) -> list[proto.FrameRecord]:
    """Read exactly `frames` CRC-counted records (or fewer on timeout)."""
    reader = proto.RecordReader()
    out: list[proto.FrameRecord] = []
    deadline = time.monotonic() + timeout
    with socket.create_connection((host, port), timeout=5.0) as sock:
        sock.settimeout(0.5)
        while len(out) < frames and time.monotonic() < deadline:
            try:
                data = sock.recv(1 << 20)
            except socket.timeout:
                continue
            if not data:
                break
            out.extend(reader.feed(data))
    if reader.resyncs:
        print(f"note  {reader.resyncs} resync(s), {reader.bad_headers} bad "
              f"header(s), {reader.bad_crc} bad CRC(s)")
    return out


def check_frame_seq(rep: Report, recs: list[proto.FrameRecord]) -> None:
    seqs = [r.header.frame_seq for r in recs]
    rep.check(len(set(seqs)) == len(seqs), "seq",
              f"{len(seqs)} frames, all distinct")
    if any(serial_delta(a, b) <= 0 for a, b in zip(seqs, seqs[1:])):
        rep.fail("seq", f"not monotonic: {seqs[:6]} ...")
    elif any(b < a for a, b in zip(seqs, seqs[1:])):
        rep.ok("seq", f"{seqs[0]}..{seqs[-1]} monotonically increasing "
                       f"(wrapped once)")
    else:
        rep.ok("seq", f"{seqs[0]}..{seqs[-1]} monotonically increasing")
    # A seq of 1 is the calibration frame only at the start of the stream.
    # After the 16-bit wrap 65535 -> 0 -> 1 it is an ordinary frame; treating
    # it as calibration would fail a healthy run once every 65,536 frames.
    calibration = bool(seqs) and seqs[0] == CALIBRATION_SEQ
    if not calibration:
        calibration = any(
            s == CALIBRATION_SEQ and (i == 0 or seqs[i - 1] != 0)
            for i, s in enumerate(seqs))
    if calibration:
        rep.fail("seq", "the LOG_REF_PEAK=0 calibration frame was exported")
    else:
        rep.ok("seq", "calibration frame discarded")


def check_freshness(rep: Report, recs: list[proto.FrameRecord]) -> None:
    stale = [r.header.frame_seq for r in recs if r.header.stale_rf]
    if stale:
        rep.fail("fresh", f"STALE_RF on {len(stale)} frame(s), e.g. {stale[:3]} "
                          f"- the fabric re-beamformed old DDR")
    else:
        rep.ok("fresh", "no STALE_RF: every export followed a new RF frame")


def check_drops(rep: Report, recs: list[proto.FrameRecord]) -> None:
    """Every frame after the first must be complete.

    `drops` is the level the daemon last wrote with US_IOCTL_SET_DROPS, so
    the first record of a run may still carry the count of the partial frame
    that preceded it; any later frame with a count means an ingest frame was
    published incomplete and the fabric beamformed a bank with stale rows.
    """
    lossy = [r.header.frame_seq for r in recs[1:] if r.header.drops]
    if lossy:
        rep.fail("drops", f"{len(lossy)} frame(s) carry ingest drops, e.g. seq "
                          f"{lossy[:3]} - the RF bank was incomplete")
    else:
        rep.ok("drops", "no ingest drops: every frame after the first is "
                        "complete")


def check_telemetry(rep: Report, recs: list[proto.FrameRecord]) -> None:
    valid = [r for r in recs if r.header.telemetry_valid]
    rep.check(len(valid) == len(recs), "telemetry",
              f"{len(valid)}/{len(recs)} frames carry Core 1 telemetry")
    if not valid:
        return
    lag = [serial_delta(r.header.telemetry_frame_seq, r.header.frame_seq)
           for r in valid]
    rep.check(all(0 <= int(v) <= 2 for v in lag), "telemetry",
              f"telemetry_frame_seq tracks frame_seq (lag {min(lag)}..{max(lag)})")
    scans = [r.header.scan_us for r in valid]
    rep.check(all(0 < s < 20000 for s in scans), "scan",
              f"scan_us {min(scans)}..{max(scans)} us (non-zero, sub-frame)")
    missed = [r.header.frames_missed for r in valid]
    if missed[-1] != missed[0]:
        rep.fail("scan", f"frames_missed advanced {missed[0]} -> {missed[-1]}: "
                         f"Core 1 cannot keep up")
    else:
        rep.ok("scan", f"frames_missed constant at {missed[-1]}")


def check_rate(rep: Report, recs: list[proto.FrameRecord], expect_npw: int,
               elapsed: float) -> None:
    if len(recs) < 3:
        rep.warn("rate", "too few frames")
        return
    npw = recs[0].header.n_pw
    if expect_npw and npw != expect_npw:
        rep.fail("rate", f"header n_pw {npw}, expected {expect_npw}")
    else:
        rep.ok("rate", f"n_pw {npw}")
    if elapsed <= 0:
        return
    fps = (len(recs) - 1) / elapsed
    want = EXPECTED_FPS.get(npw)
    if want is None:
        return
    lo, hi = want * 0.8, want * 1.2
    if lo <= fps <= hi:
        rep.ok("rate", f"{fps:.1f} FPS (expected ~{want:.1f} for N_pw={npw})")
    else:
        rep.warn("rate", f"{fps:.1f} FPS, expected ~{want:.1f} for N_pw={npw}")


def check_pixels(rep: Report, recs: list[proto.FrameRecord], static: bool) -> None:
    crcs = {r.header.payload_crc32 for r in recs}
    if static:
        rep.check(len(crcs) == 1, "pixels",
                  f"static source: {len(crcs)} distinct image(s)")
    else:
        if len(crcs) == 1:
            rep.fail("pixels", "a moving source produced one repeated image: "
                               "the sender never landed in DDR")
        else:
            rep.ok("pixels", f"{len(crcs)} distinct images in {len(recs)} frames")
    if recs:
        img = recs[len(recs) // 2].image()
        rep.ok("pixels", f"mean {img.mean():.1f}, p1 {np.percentile(img, 1):.0f}, "
                         f"p99 {np.percentile(img, 99):.0f}, max {img.max()}")


def check_walls(rep: Report, recs: list[proto.FrameRecord]) -> None:
    found = [r for r in recs if r.header.has_walls]
    if not found:
        rep.warn("walls", "tracker never reported both walls (LOW_CONTRAST?)")
        return
    diam = [r.header.lumen_diameter_q6 * 1.0 / 64.0 for r in found]
    ant = [r.header.ant_depth_mm for r in found]
    post = [r.header.post_depth_mm for r in found]
    rep.check(all(0.0 < d < 50.0 for d in diam), "walls",
              f"diameter {min(diam):.2f}..{max(diam):.2f} mm over {len(found)} frames")
    rep.check(all(5.0 <= a < p <= 35.0 for a, p in zip(ant, post)), "walls",
              f"anterior {min(ant):.1f}..{max(ant):.1f} mm < posterior "
              f"{min(post):.1f}..{max(post):.1f} mm")


def parse_args(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--host", default="192.168.10.2")
    ap.add_argument("--port", type=int, default=7000)
    ap.add_argument("--frames", type=int, default=120)
    ap.add_argument("--timeout", type=float, default=30.0)
    ap.add_argument("--expect-npw", type=int, choices=(0, 1, 3, 5), default=0)
    ap.add_argument("--static", action="store_true",
                    help="the RF source is static (chirp): repeated images are expected")
    ap.add_argument("--png", default="",
                    help="save PNG(s) here (a filename prefix; 3 frames written)")
    return ap.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    t0 = time.monotonic()
    recs = collect(args.host, args.port, args.frames, args.timeout)
    elapsed = time.monotonic() - t0
    if not recs:
        print(f"FAIL  nothing received from {args.host}:{args.port} "
              f"in {args.timeout:.0f}s")
        return 1
    rep = Report()
    print(f"check_live: {len(recs)} frames from {args.host}:{args.port} "
          f"in {elapsed:.2f}s\n")

    bad = [r for r in recs if not r.crc_ok]
    rep.check(not bad, "crc", f"{len(recs) - len(bad)}/{len(recs)} payload CRCs match")
    check_frame_seq(rep, recs)
    check_freshness(rep, recs)
    check_drops(rep, recs)
    check_telemetry(rep, recs)
    check_rate(rep, recs, args.expect_npw, elapsed)
    check_pixels(rep, recs, args.static)
    check_walls(rep, recs)

    if args.png:
        Path(args.png).parent.mkdir(parents=True, exist_ok=True)
        for tag, idx in (("first", 0), ("mid", len(recs) // 2), ("last", len(recs) - 1)):
            rec = recs[idx]
            p = Path(f"{args.png}_{tag}.png")
            _save_png(rec, p)
            print(f"saved {p} (seq {rec.header.frame_seq}, "
                  f"mean {rec.image().mean():.1f})")

    print(f"\n{rep.failures} failure(s), {rep.warnings} warning(s)")
    return 0 if rep.failures == 0 else 1


def _save_png(rec: proto.FrameRecord, path: Path) -> None:
    import matplotlib
    matplotlib.use("Agg", force=True)
    import matplotlib.pyplot as plt

    fig, ax = plt.subplots(figsize=(4.2, 6.4), dpi=90)
    ax.imshow(rec.image(), cmap="gray", vmin=0, vmax=255,
              extent=(-19.05, 19.05, 35.0, 5.0), aspect="equal",
              interpolation="nearest")
    h = rec.header
    ax.set_xlabel("x [mm]")
    ax.set_ylabel("z [mm]")
    ax.set_title(f"FRAME_SEQ {h.frame_seq}, N_pw {h.n_pw}, "
                 f"peak {h.peak_env}", fontsize=8)
    for depth, colour in ((h.ant_depth_mm, "#4fc3f7"),
                          (h.post_depth_mm, "#ffb74d")):
        if h.has_walls and 5.0 <= depth <= 35.0:
            ax.axhline(depth, color=colour, linewidth=0.8)
    fig.tight_layout()
    fig.savefig(path)
    plt.close(fig)


if __name__ == "__main__":
    sys.exit(main())
