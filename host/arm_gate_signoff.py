#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""ADR-0004 arm-gate live sign-off, one command per N_pw.

This is the evidence step that is still open in ``docs/PROJECT_STATE.md``.  It
does not change the driver or the daemon; it just runs the board in the gated
mode and fails on the first wire-visible violation, so "it looked fine" is not
the gate.

For each ``N_pw`` in 1, 3, 5 it:

1. streams a fixed RF source with ``host/rf_send`` -- the C sender, because the
   Python probe cannot pace a 3/5-angle frame at the locked Path A slot of
   18.52 / 10.53 FPS (measured free-running 19.34 / 11.19 FPS);
2. sends one ``US_DISP_CTRL_SET`` with the exact steered angle table and the
   aligned carotid ROI, and requires the control ACK to carry ``ARM_GATE``;
3. reads fresh display frames for ``--seconds`` and checks, per frame:
   ``STALE_RF`` never set, ``ARM_GATE`` always set, CRC ok, no ``drops`` and no
   ``frames_missed`` delta;
4. stops the sender and requires the stream to go quiet without exporting a
   stale image (at most ``--allow-post-stop`` in-flight records, default 3:
   the frames the fabric had already armed);
5. reports the observed FPS against the locked 55.56 / 18.52 / 10.53 paced
   target (measured 57.5 / 19.34 / 11.19) and fails below
   ``--min-fps-ratio`` 0.90;
6. runs ``check_ref`` against the same source and requires **0 LSB** parity, so
   the ADR's "parity unchanged" half is evidence too (``--no-check-ref`` skips
   it for a dry run).

``frames_arm_refused`` has no wire field: ADR-0004 §4 makes a refusal fatal, so
a stream that keeps exporting frames for the whole window is itself the evidence
that no ``-EINVAL`` happened.  ``frames_stale`` is counted from the frame flag.

The module is importable and every assertion is a pure function of an
``Aggregate`` + the control ACK, so ``pytest`` exercises the whole decision
path offline.  ``--self-test`` runs those assertions with synthetic numbers and
touches no socket.

    uv run python -m host.arm_gate_signoff --host 192.168.10.2
    uv run python -m host.arm_gate_signoff --source chirp --modes 1 --seconds 10
    uv run python -m host.arm_gate_signoff --self-test
"""

from __future__ import annotations

import argparse
import json
import math
import os
import socket
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass, field
from datetime import datetime, timezone
from pathlib import Path

import numpy as np

from host import check_ref
from host import display as proto
from host import probe

REPO = Path(__file__).resolve().parents[1]
SENDER = REPO / "host" / "rf_send"
ROI_ALIGNED = (120, 151, 135, 295)          # check_ref / display defaults
ANGLE_PERIOD_NS = probe.ANGLE_PERIOD_NS
ANGLE_PERIOD_NS = probe.ANGLE_PERIOD_NS
MODES = (1, 3, 5)


def expected_fps(n_pw: int) -> float:
    """Compounded FPS at the locked Path A per-angle slot (ADR-0002 A6/A7).

    15.73 ms/angle is the raw DAS compute floor. The 768 KiB accumulator does
    not fit the A4's 337.5 KiB of M10K, so each compounded angle pays an F2S
    DDR3 round trip. Path A overlaps that round trip with the DAS row: the
    deployed bitstream measures 57.5 / 19.34 / 11.19 FPS, and the sender paces
    at the soak-verified 18.0 / 18.0 / 19.0 ms slot.
    """
    return probe.silicon_n_pw_fps(n_pw)


def write_raw(samples: np.ndarray, path: Path) -> None:
    """Write ``(n_pw, n_ax, n_el)`` int16 as the little-endian blob rf_send reads."""
    a = np.ascontiguousarray(samples)
    if a.ndim != 3 or a.dtype != np.int16:
        raise TypeError(f"samples must be (n_pw, n_ax, n_el) int16, got "
                        f"{a.shape} {a.dtype}")
    a.astype("<i2").tofile(path)


@dataclass
class Aggregate:
    """Everything the sign-off needs, accumulated without keeping frames."""

    frames: int = 0
    stale: int = 0
    crc_bad: int = 0
    gate_frames: int = 0
    no_gate: int = 0
    telemetry: int = 0
    drops_first: int | None = None
    drops_last: int = 0
    #: Frames after the first that carried a non-zero ``drops``. ``drops`` is
    #: a *level* - the daemon writes the missing-datagram count of the last
    #: ingest frame (``US_IOCTL_SET_DROPS``) - not a counter like
    #: ``frames_missed``: a frame lost in the middle of the window leaves
    #: ``drops_first == drops_last == 0``, which a first/last delta cannot
    #: see. The first record may inherit the previous partial frame's count
    #: and is not counted.
    drops_frames: int = 0
    missed_first: int | None = None
    missed_last: int = 0
    t_first: float | None = None
    t_last: float | None = None
    post_stop: int = 0
    post_stop_stale: int = 0
    walls_frames: int = 0
    tracker_flags_last: int = 0
    wrong_n_pw: int = 0

    def observe(self, hdr: proto.FrameHeader, crc_ok: bool, t: float,
                want_n_pw: int | None = None) -> None:
        first = self.frames == 0
        if first:
            self.drops_first = hdr.drops
            self.missed_first = hdr.frames_missed
            self.t_first = t
        self.frames += 1
        self.t_last = t
        self.drops_last = hdr.drops
        self.missed_last = hdr.frames_missed
        if not first and hdr.drops:
            self.drops_frames += 1
        self.stale += int(hdr.stale_rf)
        self.crc_bad += int(not crc_ok)
        self.gate_frames += int(hdr.arm_gate)
        self.no_gate += int(not hdr.arm_gate)
        self.telemetry += int(hdr.telemetry_valid)
        self.walls_frames += int(hdr.has_walls)
        self.tracker_flags_last = hdr.tracker_flags
        if want_n_pw is not None and hdr.n_pw != want_n_pw:
            self.wrong_n_pw += 1

    def observe_post_stop(self, hdr: proto.FrameHeader) -> None:
        self.post_stop += 1
        self.post_stop_stale += int(hdr.stale_rf)

    @property
    def drops_delta(self) -> int:
        """Signed change of the ``drops`` level, first frame to last.

        Reporting only: the gate is ``drops_frames`` (see the field comment).
        ``drops`` is a level, so the difference is signed - an inherited
        first-frame count that clears reads as a drop, not as 2**32 - n.
        """
        if self.drops_first is None:
            return 0
        return self.drops_last - self.drops_first

    @property
    def missed_delta(self) -> int:
        if self.missed_first is None:
            return 0
        return (self.missed_last - self.missed_first) & 0xFFFFFFFF

    @property
    def fps(self) -> float:
        if self.frames < 2 or self.t_first is None or self.t_last is None:
            return 0.0
        dt = self.t_last - self.t_first
        return (self.frames - 1) / dt if dt > 0 else 0.0


@dataclass
class ModeResult:
    npw: int
    expected_fps: float
    observed_fps: float
    frames: int
    stale: int
    gate_frames: int
    telemetry: int
    drops_delta: int
    drops_frames: int
    missed_delta: int
    post_stop: int
    gate_active: bool
    check_ref_ok: bool | None = None
    has_walls_frames: int = 0
    tracker_flags: int = 0
    wrong_n_pw: int = 0
    failures: list[str] = field(default_factory=list)

    @property
    def ok(self) -> bool:
        return not self.failures

    def as_dict(self) -> dict:
        return {
            "n_pw": self.npw,
            "expected_fps": round(self.expected_fps, 3),
            "observed_fps": round(self.observed_fps, 3),
            "frames": self.frames,
            "stale": self.stale,
            "gate_frames": self.gate_frames,
            "telemetry_valid": self.telemetry,
            "drops_delta": self.drops_delta,
            "drops_frames": self.drops_frames,
            "frames_missed_delta": self.missed_delta,
            "post_stop": self.post_stop,
            "gate_active": self.gate_active,
            "has_walls_frames": self.has_walls_frames,
            "tracker_flags": self.tracker_flags,
            "wrong_n_pw": self.wrong_n_pw,
            "check_ref_ok": self.check_ref_ok,
            "failures": list(self.failures),
            "ok": self.ok,
        }


def evaluate(n_pw: int, agg: Aggregate, ack: proto.ControlPacket, *,
             allow_post_stop: int = 3,
             min_fps_ratio: float = 0.90,
             seconds: float | None = None,
             check_ref_ok: bool | None = None) -> ModeResult:
    """Apply every ADR-0004 gate to one run.  Pure: no sockets, no timing."""
    fails: list[str] = []
    gate_active = bool(ack.arm_gate)
    want = expected_fps(n_pw)

    if not ack.ack_ok:
        fails.append(f"control rejected: {ack.acks()}")
    if not gate_active:
        fails.append("control ACK has no ARM_GATE: the daemon did not enable ADR-0004")
    if agg.frames == 0:
        fails.append("no fresh display frame arrived")
    elif seconds is not None and seconds > 0:
        # A short window must still produce its share of frames: a stream
        # that exported a handful and then stalled cannot pass on FPS alone.
        least = math.ceil(min_fps_ratio * seconds * want)
        if agg.frames < least:
            fails.append(
                f"{agg.frames} frame(s) in {seconds:.1f} s, below the "
                f"{least}-frame minimum ({min_fps_ratio:.0%} of {want:.2f} FPS)")
    if agg.stale:
        fails.append(f"{agg.stale} frame(s) exported STALE_RF while streaming")
    if agg.no_gate:
        fails.append(f"{agg.no_gate} frame(s) lacked ARM_GATE")
    if agg.crc_bad:
        fails.append(f"{agg.crc_bad} frame(s) failed the payload CRC")
    # `drops` is a per-frame level, not a counter: every frame after the
    # first has to be complete. (The first may inherit the count of the
    # partial frame that preceded this window.) A first/last delta misses a
    # frame lost in the middle of the window.
    if agg.drops_frames or (agg.frames > 1 and agg.drops_last):
        fails.append(f"{max(agg.drops_frames, 1)} frame(s) carried ingest "
                     "drops: the RF bank was incomplete")
    if agg.missed_delta:
        fails.append(f"frames_missed moved by {agg.missed_delta}")
    if agg.wrong_n_pw:
        fails.append(
            f"{agg.wrong_n_pw} frame(s) carried N_pw != {n_pw}; the run "
            f"mixed compounding modes")
    if agg.post_stop > allow_post_stop:
        fails.append(
            f"{agg.post_stop} frame(s) after the sender stopped "
            f"(allowed {allow_post_stop})")
    if agg.post_stop_stale:
        fails.append(f"{agg.post_stop_stale} post-stop frame(s) were STALE_RF")
    if agg.frames and agg.fps < min_fps_ratio * want:
        fails.append(
            f"observed {agg.fps:.2f} FPS, below {min_fps_ratio:.0%} of "
            f"the derived {want:.2f}")
    if check_ref_ok is False:
        fails.append("check_ref parity changed (not 0 LSB)")

    return ModeResult(
        npw=n_pw, expected_fps=want, observed_fps=agg.fps,
        frames=agg.frames, stale=agg.stale, gate_frames=agg.gate_frames,
        telemetry=agg.telemetry, drops_delta=agg.drops_delta,
        drops_frames=agg.drops_frames,
        missed_delta=agg.missed_delta, post_stop=agg.post_stop,
        gate_active=gate_active, check_ref_ok=check_ref_ok,
        has_walls_frames=agg.walls_frames,
        tracker_flags=agg.tracker_flags_last, wrong_n_pw=agg.wrong_n_pw,
        failures=fails,
    )


def _drain_buffered(sock: socket.socket, reader: proto.RecordReader,
                    budget: float = 0.25) -> None:
    """Discard frames queued before this mode's sender started.

    The previous mode's last armed frames (or a stale record from the mode
    switch) would otherwise be counted in this window and fail the freshness
    gate with a frame that belongs to the previous capture.
    """
    old = sock.gettimeout()
    sock.settimeout(0.02)
    deadline = time.monotonic() + budget
    try:
        while time.monotonic() < deadline:
            try:
                data = sock.recv(1 << 20)
            except socket.timeout:
                break
            if not data:
                break
            list(reader.feed(data))       # parse and drop; keep ACKs clean
    finally:
        sock.settimeout(old)


def _sender_argv(args: argparse.Namespace, raw: Path, npw: int,
                 samples: np.ndarray) -> list[str]:
    return [
        str(args.sender), "--file", str(raw), "--npw", str(npw),
        "--nax", str(samples.shape[1]), "--nel", str(samples.shape[2]),
        "--host", args.host, "--port", str(args.rf_port),
        "--repeat", "0", "--seq0", "1",
        "--angle-us", str(probe.silicon_angle_period_ns(npw) // 1000),
        "--quiet",
    ]


def run_mode(args: argparse.Namespace, npw: int) -> ModeResult:
    """One live N_pw run.  The board is the only external dependency."""
    if not Path(args.sender).is_file():
        raise FileNotFoundError(
            f"{args.sender} is missing; run `make -C host` first")
    src = check_ref.build_source(args.source, npw, dataset=args.dataset,
                                 frame=args.frame, align_t0=args.align_t0)
    ctrl = check_ref.control(src, ROI_ALIGNED, align_t0=args.align_t0)

    agg = Aggregate()
    ack = proto.ControlPacket(type=proto.CTRL_ACK)
    fatal: list[str] = []
    sender: subprocess.Popen | None = None
    with tempfile.TemporaryDirectory(prefix="us-signoff-") as tmp:
        raw = Path(tmp) / f"rf_npw{npw}.int16"
        write_raw(src.samples, raw)
        try:
            with socket.create_connection((args.host, args.port),
                                          timeout=5.0) as sock:
                sock.settimeout(0.5)
                # Raise the receive buffer to 4 MiB so a parser pause does
                # not close the TCP window and throttle the daemon. The
                # kernel caps it at net.core.rmem_max.
                try:
                    sock.setsockopt(socket.SOL_SOCKET,
                                    socket.SO_RCVBUF, 4 << 20)
                except OSError:
                    pass
                sock.sendall(ctrl.to_bytes())
                ack = proto.ControlPacket.from_bytes(
                    check_ref._recv_exact(sock, proto.CTRL_LEN))

                # Fail fast: a rejected SET or a daemon without the gate
                # cannot produce evidence, so do not spend --seconds
                # streaming into a run that is already known bad.
                if not ack.ack_ok or not ack.arm_gate:
                    result = evaluate(
                        npw, agg, ack,
                        allow_post_stop=args.allow_post_stop,
                        min_fps_ratio=args.min_fps_ratio,
                        seconds=args.seconds, check_ref_ok=None)
                    result.failures.insert(
                        0, "fail-fast: control ACK is not OK+ARM_GATE "
                           f"({ack.acks()}); sender never started")
                    return result

                # Start RF only after the control SET is acknowledged, so the
                # first counted frame is already in the requested mode (the
                # same ordering check_ref.capture uses).
                reader = proto.RecordReader()
                # Drop anything the previous mode left in flight before the
                # sender starts, or it fails this window's freshness gate.
                _drain_buffered(sock, reader)
                sender = subprocess.Popen(
                    _sender_argv(args, raw, npw, src.samples),
                    stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
                deadline = time.monotonic() + args.seconds
                while time.monotonic() < deadline:
                    if sender.poll() is not None:
                        fatal.append(
                            f"rf_send exited {sender.returncode} before the "
                            f"window closed")
                        break
                    try:
                        data = sock.recv(1 << 20)
                    except socket.timeout:
                        continue
                    if not data:
                        fatal.append("display stream closed")
                        break
                    for rec in reader.feed(data):
                        agg.observe(rec.header, rec.crc_ok,
                                    time.monotonic(), want_n_pw=npw)
                _stop(sender)
                idle = time.monotonic() + args.idle_seconds
                while time.monotonic() < idle:
                    try:
                        data = sock.recv(1 << 20)
                    except socket.timeout:
                        continue
                    if not data:
                        break
                    for rec in reader.feed(data):
                        agg.observe_post_stop(rec.header)
        finally:
            if sender is not None:
                _stop(sender)
                err = sender.stderr.read() if sender.stderr else ""
                if err.strip() and sender.returncode not in (0, -15):
                    fatal.append(f"rf_send: {err.strip()}")

    check_ok: bool | None = None
    if args.check_ref:
        argv = ["--host", args.host, "--port", str(args.port),
                "--rf-port", str(args.rf_port), "--source", args.source,
                "--n-pw", str(npw), "--frame", str(args.frame),
                "--max-lsb", "0"]
        if args.dataset:
            argv += ["--data", args.dataset]
        argv += ["--align-t0"] if args.align_t0 else ["--no-align-t0"]
        try:
            check_ok = check_ref.main(argv) == 0
        except Exception as exc:          # pragma: no cover - board only
            fatal.append(f"check_ref: {exc}")
            check_ok = False

    result = evaluate(npw, agg, ack, allow_post_stop=args.allow_post_stop,
                      min_fps_ratio=args.min_fps_ratio,
                      seconds=args.seconds, check_ref_ok=check_ok)
    result.failures.extend(fatal)
    return result


def _stop(proc: subprocess.Popen) -> None:
    if proc.poll() is None:
        proc.terminate()
        try:
            proc.wait(timeout=5.0)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=5.0)


def _self_test() -> int:
    """Prove the gate logic offline: one clean run and the six ways to fail."""
    good = Aggregate(frames=60, gate_frames=60, telemetry=60,
                     t_first=0.0, t_last=59 / expected_fps(1),
                     drops_first=0, drops_last=0,
                     missed_first=0, missed_last=0)
    ack = proto.ControlPacket(type=proto.CTRL_ACK,
                              flags=proto.ACK_OK | proto.ACK_ARM_GATE)
    ok = evaluate(1, good, ack, check_ref_ok=True)
    assert ok.ok, ok.failures

    cases = {
        "stale": (Aggregate(frames=2, stale=1, gate_frames=2,
                            t_first=0.0, t_last=0.016), ack, {}),
        "parity": (good, ack, {"check_ref_ok": False}),
        "no gate": (good, proto.ControlPacket(type=proto.CTRL_ACK,
                                              flags=proto.ACK_OK), {}),
        "post-stop": (Aggregate(frames=2, gate_frames=2, post_stop=4,
                                t_first=0.0, t_last=0.016), ack, {}),
        "drops": (Aggregate(frames=2, gate_frames=2, drops_first=0,
                            drops_last=3, t_first=0.0, t_last=0.016), ack, {}),
        "slow": (Aggregate(frames=2, gate_frames=2, t_first=0.0, t_last=0.1),
                 ack, {}),
    }
    for name, (agg, ack_case, kw) in cases.items():
        result = evaluate(1, agg, ack_case, **kw)
        assert not result.ok, f"{name} unexpectedly passed"
    print("arm_gate_signoff self-test: PASS (1 clean, 6 rejects)")
    return 0


def _parse_args(argv=None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--host", default="192.168.10.2")
    p.add_argument("--port", type=int, default=7000, help="display TCP port")
    p.add_argument("--rf-port", type=int, default=5000, help="RF UDP port")
    p.add_argument("--source", choices=("carotid", "chirp"), default="carotid")
    p.add_argument("--dataset", default="", help="carotid HDF5 override")
    p.add_argument("--frame", type=int, default=0)
    p.add_argument("--modes", default="1,3,5",
                   help="comma-separated N_pw values (default 1,3,5)")
    p.add_argument("--seconds", type=float, default=600.0,
                   help="measuring window per mode (ADR-0004: 10 min)")
    p.add_argument("--idle-seconds", type=float, default=3.0,
                   help="window after the sender stops")
    p.add_argument("--allow-post-stop", type=int, default=3,
                   help="in-flight records still allowed after the sender stops "
                        "(the fabric has 3 already-armed frames; default 3)")
    p.add_argument("--min-fps-ratio", type=float, default=0.90)
    p.add_argument("--check-ref", dest="check_ref", action="store_true",
                   default=True,
                   help="after the counters, require check_ref parity at 0 LSB")
    p.add_argument("--no-check-ref", dest="check_ref", action="store_false")
    p.add_argument("--sender", default=str(SENDER))
    p.add_argument("--align-t0", dest="align_t0", action="store_true",
                   default=True)
    p.add_argument("--no-align-t0", dest="align_t0", action="store_false")
    p.add_argument("--json", default="host/out/arm_gate_signoff_audit.json")
    p.add_argument("--self-test", action="store_true",
                   help="run the offline assertion self-test and exit")
    return p.parse_args(argv)


def _provenance(args: argparse.Namespace, results: list[ModeResult]) -> dict:
    try:
        head = subprocess.run(["git", "-C", str(REPO), "rev-parse", "HEAD"],
                              capture_output=True, text=True,
                              check=False).stdout.strip()
    except OSError:                     # pragma: no cover - git always present
        head = ""
    return {
        "generated_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "git_head": head,
        "host": args.host,
        "display_port": args.port,
        "rf_port": args.rf_port,
        "source": args.source,
        "dataset": args.dataset,
        "frame": args.frame,
        "seconds": args.seconds,
        "idle_seconds": args.idle_seconds,
        "allow_post_stop": args.allow_post_stop,
        "min_fps_ratio": args.min_fps_ratio,
        "align_t0": args.align_t0,
        "modes": [r.npw for r in results],
        "all_ok": all(r.ok for r in results),
    }


def _write_json(path: Path, args: argparse.Namespace,
                results: list[ModeResult]) -> None:
    """Atomic write: a killed run never leaves a truncated audit file."""
    path.parent.mkdir(parents=True, exist_ok=True)
    payload = {
        "provenance": _provenance(args, results),
        "results": [r.as_dict() for r in results],
    }
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    os.replace(tmp, path)


def main(argv=None) -> int:
    args = _parse_args(argv)
    if args.self_test:
        return _self_test()

    modes = [int(x) for x in args.modes.split(",") if x.strip()]
    bad = [m for m in modes if m not in MODES]
    if bad:
        print(f"arm_gate_signoff: N_pw {bad} not in {MODES}", file=sys.stderr)
        return 2

    out = Path(args.json)
    results: list[ModeResult] = []
    try:
        for npw in modes:
            print(f"\n=== N_pw {npw}: {expected_fps(npw):.2f} FPS derived, "
                  f"{args.seconds:.0f} s ===", flush=True)
            result = run_mode(args, npw)
            results.append(result)
            print(f"  frames {result.frames}, {result.observed_fps:.2f} FPS, "
                  f"stale {result.stale}, gate {result.gate_frames}/"
                  f"{result.frames}, drops +{result.drops_delta}, "
                  f"missed +{result.missed_delta}, post-stop "
                  f"{result.post_stop}", flush=True)
            for failure in result.failures:
                print(f"  FAIL: {failure}", flush=True)
            print(f"  {'PASS' if result.ok else 'FAIL'}", flush=True)
    finally:
        # The audit is the evidence: write whatever ran, even if a later mode
        # raised, and say which modes are missing by their absence.
        _write_json(out, args, results)
    print(f"\nwrote {out}")
    return 0 if all(r.ok for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())
