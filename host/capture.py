#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Capture, validate and archive a live B-mode frame from us_daemon.

    uv run python -m host.capture --source chirp   --n-pw 1 --out host/out/live_chirp.png
    uv run python -m host.capture --source carotid --n-pw 3 --out host/out/live_carotid_npw3.png
    uv run python -m host.capture --suite --outdir host/out

What it asserts (each one is a wire fact, not an opinion):

freshness   every frame captured *while RF is streaming* has ``STALE_RF == 0``.
            A ``STALE_RF`` record after the first fresh frame fails the capture
            (under the arm gate, any ``STALE_RF`` record at all does: no frame
            runs without an ``ARM``). Only a legacy daemon's *leading* stale
            records are skipped: it re-arms on ``FRAME_DONE`` and keeps
            re-beamforming the old bank until the new RF arrives.
            After the sender stops, exactly one of two things must happen:
            with the ADR-0004 arm gate on (frame flag ``ARM_GATE``) the frames
            the fabric had already armed still complete, so at most
            ``--allow-post-stop`` (default 3) in-flight records are allowed and
            every one of them must be fresh; a gated frame beyond that bound,
            or any post-stop ``STALE_RF``, is a gate breach. Without the gate
            the driver keeps re-arming and the daemon must export one
            ``STALE_RF == 1`` frame, which is the C3 detection.
integrity   ``crc_ok`` on every frame; ``drops == 0`` on every frame after the
            first and ``frames_missed`` unchanged over the capture, in the
            header that Core 0 fills from the fabric. ``drops`` is a *level*
            (the last ingest frame's missing-datagram count), so a frame lost
            in the middle of the run does not show on the scored frame and
            every frame has to be judged.
image       1:1 mm aspect (38.1 x 30.0 mm), the actual pixel bank, with the
            tracker walls drawn when the header carries them.

``--suite`` runs the four sign-off captures (chirp N_pw 1, carotid N_pw 1/3/5)
one after another - us_daemon serves one display client at a time, so a suite
that opened the sockets in parallel would just queue in the listen backlog -
and prints a table of peak_env / mean / FPS so chirp and carotid are visibly
different acquisitions. The carotid suite also writes
``live_carotid_vs_ref.png`` (FPGA | ref_fixed | difference).
"""

from __future__ import annotations

import argparse
import json
import sys
import time
from pathlib import Path

import numpy as np

from host import check_ref
from host import display as proto

ROI_DEFAULT = (120, 151, 135, 295)      # --align-t0 (the default)
ROI_LEGACY = (120, 151, 143, 280)


def _collect(host: str, port: int, ctrl: proto.ControlPacket,
             src: check_ref.RFSource, *, frames: int, idle_timeout: float,
             timeout: float, rf_port: int = 5000,
             allow_post_stop: int = 3) -> dict:
    """One connection: control, N fresh frames, then stop the sender.

    What "stopped" must look like depends on the daemon: with the ADR-0004
    arm gate on, the frames the fabric had already armed still complete
    after the sender stops (the sign-off's post-stop 3/2/2). They are
    in-flight, not stale, so a bounded number is allowed and every one of
    them must be fresh. Without the gate the driver keeps re-arming and the
    daemon must export one ``STALE_RF`` frame.
    """
    import socket

    reader = proto.RecordReader()
    fresh: list[proto.FrameRecord] = []
    fresh_t: list[float] = []
    post_stop: list[proto.FrameRecord] = []
    stale: proto.FrameRecord | None = None
    # STALE_RF records seen while RF was streaming. The collector cannot put
    # them in `fresh` (the legacy path needs the non-stale ones), but it must
    # not hide them either: skipping them silently made "stale: during stream
    # 0" a tautology and a C3 breach a PASS.
    stale_during = 0
    gated = False
    sender = None
    with socket.create_connection((host, port), timeout=5.0) as sock:
        sock.settimeout(0.5)
        sock.sendall(ctrl.to_bytes())
        ack = proto.ControlPacket.from_bytes(
            check_ref._recv_exact(sock, proto.CTRL_LEN))
        if not ack.ack_ok:
            raise RuntimeError(f"control rejected: {ack.acks()}")

        # RfSender paces every angle at probe.silicon_angle_period_ns(n_pw),
        # the locked production slot (18.0 / 18.0 / 19.0 ms), never the 15.73 ms
        # compute floor: a sender faster than the fabric is the C3 failure.
        sender = check_ref.RfSender(host, rf_port, src)
        sender.start()
        deadline = time.monotonic() + timeout
        try:
            while len(fresh) < frames and time.monotonic() < deadline:
                try:
                    data = sock.recv(1 << 20)
                except socket.timeout:
                    continue
                if not data:
                    raise ConnectionError("display stream closed")
                for rec in reader.feed(data):
                    if rec.header.stale_rf:
                        # A legacy daemon re-arms on FRAME_DONE, so records
                        # before the first fresh frame are the old bank it
                        # kept re-beamforming until the new RF arrived: warm-
                        # up, not a breach. After the first fresh frame - and
                        # under the arm gate, where no frame runs without an
                        # ARM, from the very first record - a stale record is
                        # the C3 failure this capture exists to catch.
                        if fresh or ack.arm_gate:
                            stale_during += 1
                        continue
                    fresh.append(rec)
                    fresh_t.append(time.monotonic())
            if len(fresh) < frames:
                raise TimeoutError(
                    f"only {len(fresh)}/{frames} fresh frames in "
                    f"{timeout:.0f}s")
            gated = bool(fresh[-1].header.arm_gate)

            sender.stop()
            sender.join(timeout=2.0)
            sender = None
            # Gated: the already-armed frames still complete; require every
            # post-stop record to be fresh and the count to stay within the
            # in-flight bound. Legacy: wait for the one STALE_RF record.
            t_idle = time.monotonic() + idle_timeout
            while time.monotonic() < t_idle:
                try:
                    data = sock.recv(1 << 20)
                except socket.timeout:
                    continue
                if not data:
                    break
                for rec in reader.feed(data):
                    if gated:
                        post_stop.append(rec)
                        if len(post_stop) > allow_post_stop:
                            break
                    elif rec.header.stale_rf:
                        stale = rec
                        break
                if ((gated and len(post_stop) > allow_post_stop)
                        or stale is not None):
                    break
        finally:
            if sender is not None:
                sender.stop()
                sender.join(timeout=2.0)

    span = fresh_t[-1] - fresh_t[0] if len(fresh_t) > 1 else 0.0
    fps = (len(fresh) - 1) / span if span > 0 else 0.0
    return {"fresh": fresh, "stale": stale, "post_stop": post_stop,
            "gated": gated, "fps": fps, "stale_during": stale_during}


def validate(result: dict, n_pw: int,
             allow_post_stop: int = 3) -> tuple[bool, dict]:
    fresh, stale = result["fresh"], result["stale"]
    post_stop = result.get("post_stop", [])
    gated = bool(result.get("gated", False))
    hdr = fresh[-1].header
    crc_bad = sum(0 if r.crc_ok else 1 for r in fresh)
    # `stale_during` is what _collect() skipped; a stale record inside
    # `fresh` cannot come from the collector, but a hand-built result (a
    # test, or a future caller) must still fail on one.
    stale_during = max(sum(1 for r in fresh if r.header.stale_rf),
                       int(result.get("stale_during", 0)))
    post_stop_stale = sum(1 for r in post_stop if r.header.stale_rf)
    drops = hdr.drops
    # `drops` is a level: the missing-datagram count of the last ingest
    # frame, copied into every frame the fabric completes until the next
    # ingest completion. A frame lost in the middle of the run therefore
    # leaves the scored (last) frame at drops == 0, so judge every frame
    # after the first (the first may inherit the previous partial frame).
    drops_frames = sum(1 for r in fresh[1:] if r.header.drops != 0)
    # frames_missed is cumulative since the daemon started; a sign-off run
    # must not fail because an earlier acquisition missed a frame, nor pass
    # because the counter was already high. Only the delta over this capture
    # is the property under test.
    missed_total = hdr.frames_missed
    missed = ((fresh[-1].header.frames_missed -
               fresh[0].header.frames_missed) & 0xFFFFFFFF)
    if gated:
        idle_ok = (len(post_stop) <= allow_post_stop and
                   post_stop_stale == 0)
    else:
        idle_ok = stale is not None
    ok = (crc_bad == 0 and stale_during == 0 and idle_ok
          and drops == 0 and drops_frames == 0 and missed == 0
          and hdr.n_pw == n_pw)
    stats = {
        "frames": len(fresh), "crc_bad": crc_bad,
        "stale_during_stream": stale_during,
        "stale_when_idle": stale is not None,
        "arm_gate": gated,
        "post_stop": len(post_stop),
        "post_stop_stale": post_stop_stale,
        "idle_export": bool(post_stop),
        "drops": drops, "drops_frames": drops_frames,
        "frames_missed": missed,
        "frames_missed_total": missed_total,
        "peak_env": hdr.peak_env, "mean": float(fresh[-1].image().mean()),
        "p1": float(np.percentile(fresh[-1].image(), 1)),
        "p99": float(np.percentile(fresh[-1].image(), 99)),
        "fps": round(result["fps"], 1), "n_pw": hdr.n_pw,
        "telemetry_valid": hdr.telemetry_valid,
        "frame_seq": hdr.frame_seq,
    }
    return ok, stats


def ref_within_bound(diff: dict, max_lsb: int) -> bool:
    """The vs-ref panel is a gate, not decoration: LSB parity must hold."""
    return int(diff["max_abs_lsb"]) <= int(max_lsb)


def save_bmode(rec: proto.FrameRecord, path: str) -> None:
    """1:1 mm B-mode PNG with the tracker walls and the ROI, for a clinician."""
    import matplotlib

    matplotlib.use("Agg", force=True)
    from matplotlib.figure import Figure
    from matplotlib.backends.backend_agg import FigureCanvasAgg
    from matplotlib.patches import Rectangle

    from host import view

    fig = Figure(figsize=view.FIGURE_SIZE, dpi=150)
    canvas = FigureCanvasAgg(fig)
    ax = fig.add_subplot(111)
    im = ax.imshow(rec.image(), cmap="gray", vmin=0, vmax=255,
                   extent=view.grid_extent(), aspect="equal",
                   interpolation="nearest", origin="upper")
    ax.set_xlabel("x [mm]")
    ax.set_ylabel("z [mm]")
    h = rec.header
    title = (f"{h.frame_seq}  N_pw {h.n_pw}  peak {h.peak_env}  "
             f"mean {rec.image().mean():.1f}")
    if h.stale_rf:
        title += "  [STALE RF]"
    ax.set_title(title)
    if h.has_walls:
        for depth, colour in ((h.ant_depth_mm, "#4fc3f7"),
                              (h.post_depth_mm, "#ffb74d")):
            if 5.0 <= depth <= 35.0:
                ax.axhline(depth, color=colour, linewidth=0.8)
    r = view.roi_rect_mm(ROI_DEFAULT)
    if r is not None:
        ax.add_patch(Rectangle((r[0], r[2]), r[1] - r[0], r[3] - r[2],
                               fill=False, edgecolor="#81c784",
                               linewidth=0.8, linestyle="--"))
    fig.colorbar(im, ax=ax, label="dB / LSB", fraction=0.035)
    fig.tight_layout()
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    canvas.print_figure(path, dpi=150)


def run_capture(args, source: str, n_pw: int, out: str,
                *, vs_ref: bool = False) -> dict:
    src = check_ref.build_source(source, n_pw, dataset=args.data,
                                 frame=args.frame, align_t0=args.align_t0)
    ctrl = check_ref.control(src, args.roi, gain=args.gain,
                             align_t0=args.align_t0)
    print(f"\n== {source} N_pw {n_pw}: {src.description}")
    result = _collect(args.host, args.port, ctrl, src,
                      frames=args.frames, idle_timeout=args.idle_timeout,
                      timeout=args.timeout, rf_port=args.rf_port,
                      allow_post_stop=args.allow_post_stop)
    ok, st = validate(result, n_pw, allow_post_stop=args.allow_post_stop)
    print(f"   frames {st['frames']} @ {st['fps']} FPS, "
          f"peak {st['peak_env']}, mean {st['mean']:.2f} "
          f"(p1 {st['p1']:.0f}, p99 {st['p99']:.0f}), drops {st['drops']} "
          f"({st['drops_frames']} frame(s) with drops in stream), "
          f"missed {st['frames_missed']}, crc_bad {st['crc_bad']}")
    if st["arm_gate"]:
        print(f"   stale: during stream {st['stale_during_stream']}, "
              f"post-stop {st['post_stop']} in-flight "
              f"(stale {st['post_stop_stale']}) (ADR-0004 gate)  -> "
              f"{'PASS' if ok else 'FAIL'}")
    else:
        print(f"   stale: during stream {st['stale_during_stream']}, "
              f"when idle {st['stale_when_idle']}  -> "
              f"{'PASS' if ok else 'FAIL'}")
    if out:
        save_bmode(result["fresh"][-1], out)
        print(f"   wrote {out}")
    if vs_ref:
        rec = result["fresh"][-1]
        model, _res = check_ref.model_display(src, rec.header.peak_env)
        diff = check_ref.compare(rec.image(), model)
        check_ref.save_png(rec.image(), model, args.vs_ref_out,
                           f"{source} N_pw {n_pw}: max "
                           f"{diff['max_abs_lsb']} LSB, PSNR "
                           f"{diff['psnr_db']:.1f} dB")
        print(f"   vs ref: max {diff['max_abs_lsb']} LSB, "
              f"PSNR {diff['psnr_db']:.2f} dB, Pearson "
              f"{diff['pearson_r']:.6f}")
        print(f"   wrote {args.vs_ref_out}")
        st["ref"] = diff
        if not ref_within_bound(diff, args.max_lsb):
            ok = False
            print(f"   vs ref FAIL: max {diff['max_abs_lsb']} LSB > "
                  f"--max-lsb {args.max_lsb}")
    st["ok"] = ok
    st["source"] = source
    st["out"] = out
    return st


def parse_args(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--host", default="192.168.10.2")
    ap.add_argument("--port", type=int, default=7000)
    ap.add_argument("--rf-port", type=int, default=5000)
    ap.add_argument("--source", choices=("chirp", "carotid"), default="carotid")
    ap.add_argument("--n-pw", type=int, choices=(1, 3, 5), default=1)
    ap.add_argument("--data", default="")
    ap.add_argument("--frame", type=int, default=0)
    ap.add_argument("--align-t0", action=argparse.BooleanOptionalAction,
                    default=True,
                    help="carotid: per-angle t0 alignment for N_pw > 1 "
                         "(default on; --no-align-t0 is the legacy stream)")
    ap.add_argument("--gain", type=int, default=0)
    ap.add_argument("--roi", type=lambda s: tuple(int(v) for v in s.split(",")),
                    default=None,
                    help=f"x0,x1,z0,z1 (default {ROI_DEFAULT} aligned, "
                         f"{ROI_LEGACY} with --no-align-t0)")
    ap.add_argument("--frames", type=int, default=24)
    ap.add_argument("--timeout", type=float, default=25.0)
    ap.add_argument("--idle-timeout", type=float, default=3.0)
    ap.add_argument("--allow-post-stop", type=int, default=3,
                    help="gated: in-flight frames still allowed after the "
                         "sender stops (they were armed before it stopped)")
    ap.add_argument("--out", default="", help="B-mode PNG path")
    ap.add_argument("--suite", action="store_true",
                    help="chirp N_pw 1 then carotid N_pw 1/3/5, archived")
    ap.add_argument("--outdir", default="host/out")
    ap.add_argument("--vs-ref", action="store_true",
                    help="also write the FPGA | ref_fixed | diff panel")
    ap.add_argument("--vs-ref-out", default="host/out/live_carotid_vs_ref.png")
    ap.add_argument("--max-lsb", type=int, default=0,
                    help="vs-ref gate: max |FPGA - ref_fixed| in LSB "
                         "(sign-off measures 0; raise only to diagnose)")
    ap.add_argument("--json", default="", help="write the stats as JSON")
    return ap.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    if args.roi is None:
        args.roi = ROI_DEFAULT if args.align_t0 else ROI_LEGACY
    if len(args.roi) != 4:
        print("--roi must be x0,x1,z0,z1", file=sys.stderr)
        return 2

    suite: list[dict] = []
    try:
        if args.suite:
            outdir = Path(args.outdir)
            runs = (("chirp", 1, outdir / "live_chirp.png", False),
                    ("carotid", 1, outdir / "live_carotid_npw1.png", True),
                    ("carotid", 3, outdir / "live_carotid_npw3.png", False),
                    ("carotid", 5, outdir / "live_carotid_npw5.png", False))
            for source, n_pw, out, vs_ref in runs:
                suite.append(run_capture(args, source, n_pw, str(out),
                                         vs_ref=vs_ref))
        else:
            suite.append(run_capture(args, args.source, args.n_pw, args.out,
                                     vs_ref=args.vs_ref))
    except (OSError, RuntimeError, TimeoutError, ConnectionError,
            ValueError) as exc:
        print(f"capture: {exc}", file=sys.stderr)
        return 1

    print("\n== summary")
    for st in suite:
        idle = (f"post-stop {st['post_stop']}"
                if st["arm_gate"] else f"stale/idle {st['stale_when_idle']}")
        print(f"   {st['source']:<8} N_pw {st['n_pw']}  peak {st['peak_env']:>6}  "
              f"mean {st['mean']:6.2f}  drops {st['drops']}  "
              f"{idle}  "
              f"{'PASS' if st['ok'] else 'FAIL'}")
    if len(suite) > 1:
        chirp = next((s for s in suite if s["source"] == "chirp"), None)
        car = next((s for s in suite if s["source"] == "carotid"), None)
        if chirp and car:
            # peak_env comes from Core 1 telemetry; with Core 1 not loaded the
            # header carries 0 for both, so the histogram (mean and p99) is
            # what proves chirp and carotid are different acquisitions.
            distinct = (abs(chirp["mean"] - car["mean"]) > 1.0
                        and abs(chirp["p99"] - car["p99"]) > 1.0)
            if chirp["peak_env"] and car["peak_env"]:
                distinct = distinct and chirp["peak_env"] != car["peak_env"]
            print(f"   chirp vs carotid distinct: {distinct} "
                  f"(mean {chirp['mean']:.1f} vs {car['mean']:.1f}, "
                  f"p99 {chirp['p99']:.0f} vs {car['p99']:.0f})")
            for st in suite:
                st["distinct_from_chirp"] = distinct

    if args.json:
        Path(args.json).parent.mkdir(parents=True, exist_ok=True)
        Path(args.json).write_text(json.dumps(suite, indent=1))
        print(f"   wrote {args.json}")
    return 0 if all(s["ok"] for s in suite) else 1


if __name__ == "__main__":
    sys.exit(main())
