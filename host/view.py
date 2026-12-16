#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Live B-mode viewer for the DE0-Nano-SoC ultrasound daemon.

    uv run python host/view.py --host 192.168.10.2

Threading is the whole point of this file. ``us_daemon`` writes a 196,704-byte
record per compounded frame (11.6 MB/s at 58 FPS) into a blocking TCP socket.
If the GUI drew from that socket, a 100 ms repaint would stall the reader, the
daemon's ``send()`` would block, and the next frames would be late - the display
would become the frame-rate bottleneck. So:

* a **reader thread** owns the socket and does nothing but drain it at wire
  rate and decode records;
* it stores exactly one ``FrameRecord`` in a lock-guarded slot (never a list);
* the Tk main thread grabs whatever is current when it repaints.

The image is the 256 x 768 uint8 pixel bank, z-major, 0.235 dB/LSB (0.47 in
debug x2 mode). Physical extent is the ratified grid: x in +/-19.05 mm, z in
5..35 mm (docs/architecture/cpcw-datapath.md).

Without a display (``--no-gui``) it still decodes and prints a HUD line per
frame, which is how it is used over SSH or in a smoke test.
"""

from __future__ import annotations

import argparse
import csv
import os
import socket
import sys
import threading
import time
from collections import deque

import numpy as np

from host import display as proto

try:  # pragma: no cover - optional at import time
    from host import ref_fp64 as fx     # the grid model ref_fixed scores against
except Exception:  # noqa: BLE001 - numpy-only viewers still work
    fx = None

# Ratified grid (cpcw-datapath.md): 256 columns over +/-19.05 mm, 768 samples
# over 5..35 mm. extents are for imshow (left, right, bottom, top).
X_MIN_MM, X_MAX_MM = -19.05, 19.05
Z_MIN_MM, Z_MAX_MM = 5.0, 35.0
EXTENT = (X_MIN_MM, X_MAX_MM, Z_MAX_MM, Z_MIN_MM)

# The scan is 38.1 mm wide and 30.0 mm deep, so the image has to be drawn with
# aspect="equal" or it is stretched 2x vertically (the old 5.0 x 8.0 figure).
SCAN_ASPECT = (X_MAX_MM - X_MIN_MM) / (Z_MAX_MM - Z_MIN_MM)
FIGURE_SIZE = (7.5, 6.2)

# One point per exported frame. A None value (no walls in that frame) breaks
# the line instead of drawing a chord across a tracker dropout.
LUMEN_STRIP_POINTS = 600

# Steering presets in degrees, symmetric, inside the ratified +/-21 degree
# limit. They must match host/replay.py: the fabric's ANGLE_TABLE order has to
# be the order of the RF angles the sender streams.
ANGLE_PRESETS = {
    1: (0.0,),
    3: (-7.2, 0.0, 7.2),
    5: (-16.2, -7.2, 0.0, 7.2, 16.2),
}


def deg_to_q21(deg: float) -> int:
    """Q2.21 radians, the ANGLE_TABLE encoding."""
    return int(round(float(deg) * 3.141592653589793 / 180.0 * (1 << 21)))


def control_params(n_pw: int, gain: int, roi, angles_deg=None,
                   align_t0: bool = True) -> dict:
    """Keyword arguments for one US_DISP_CTRL_SET.

    ``theta_q21`` is never left at zero for N_pw > 1: the daemon programs the
    fabric's angle table from this packet, so a mode change without angles
    would beamform every angle at 0 degrees. ``angles_deg`` overrides the
    preset (it must have exactly ``n_pw`` entries). ``align_t0`` selects the
    tracker wall windows that match the streamed geometry; it does not change
    the RF path (the viewer never sends RF).
    """
    if n_pw not in ANGLE_PRESETS:
        raise ValueError(f"n_pw must be one of {tuple(ANGLE_PRESETS)}, got {n_pw}")
    if roi is None or len(roi) != 4:
        raise ValueError("roi must be x0,x1,z0,z1")

    if angles_deg is None:
        angles = ANGLE_PRESETS[n_pw]
    else:
        angles = tuple(float(a) for a in angles_deg)
        if len(angles) != n_pw:
            raise ValueError(
                f"--angles needs {n_pw} values for N_pw={n_pw}, got {len(angles)}")
        if any(abs(a) > 21.0 for a in angles):
            raise ValueError("angles outside the ratified +/-21 deg limit")

    theta = tuple(deg_to_q21(a) for a in angles)
    theta += (0,) * (proto.ANGLES_MAX - len(theta))
    params = {
        "n_pw": n_pw,
        "gain_shift": gain,
        "theta_q21": theta,
        "roi_x0": roi[0], "roi_x1": roi[1],
        "roi_z0": roi[2], "roi_z1": roi[3],
    }
    params.update(proto.windows_for(align_t0))
    return params


def npw_label(header: proto.FrameHeader, current: str, pinned: bool) -> str:
    """GUI N_pw label: follow the stream unless --n-pw pinned a mode."""
    return current if pinned else str(header.n_pw)


def grid_extent() -> tuple[float, float, float, float]:
    """Extent in mm, derived from ref_fixed's grid when it is importable."""
    if fx is not None:
        try:
            g = fx.Grid.from_roi(X_MIN_MM, X_MAX_MM, proto.WIDTH,
                                 Z_MIN_MM, Z_MAX_MM, proto.HEIGHT)
            return (float(g.x[0] * 1e3), float(g.x[-1] * 1e3),
                    float(g.z[-1] * 1e3), float(g.z[0] * 1e3))
        except Exception:  # noqa: BLE001
            pass
    return EXTENT


def roi_rect_mm(roi) -> tuple[float, float, float, float] | None:
    """Tracker ROI mailbox (x0, x1, z0, z1 in pixel indices) to mm.

    Returns (x_left, x_right, z_top, z_bottom) in the same physical frame as
    ``grid_extent()``, or None if the rectangle is not usable. The ROI is what
    Core 1 actually scans (``US_TRACKER_SHARED_OFFSET + 0x74`` in telemetry),
    so drawing it over the image is the only way to see that the tracker is
    looking at the vessel and not at fascia.
    """
    if roi is None or len(roi) != 4:
        return None
    x0, x1, z0, z1 = (int(v) for v in roi)
    if not (0 <= x0 < x1 < proto.WIDTH and 0 <= z0 < z1 < proto.HEIGHT):
        return None
    sx = (X_MAX_MM - X_MIN_MM) / (proto.WIDTH - 1)
    sz = (Z_MAX_MM - Z_MIN_MM) / (proto.HEIGHT - 1)
    return (X_MIN_MM + x0 * sx, X_MIN_MM + x1 * sx,
            Z_MIN_MM + z0 * sz, Z_MIN_MM + z1 * sz)


def default_save_path(rec: proto.FrameRecord, out_dir: str = "host/out",
                      now_ns: int | None = None) -> str:
    """A save filename that survives the 16-bit FRAME_SEQ wrap.

    ``view_{seq:06d}.png`` overwrote an earlier image every 65,536 frames.
    The epoch-stamp prefix makes each save unique even when the frame number
    repeats, while the sequence stays in the name for the operator.
    """
    stamp = time.time_ns() if now_ns is None else int(now_ns)
    return os.path.join(out_dir,
                        f"view_{stamp:020d}_{rec.header.frame_seq:06d}.png")


def save_png(rec: proto.FrameRecord, path: str, roi=None,
             dpi: int = 150) -> str:
    """Render one frame to a 1:1 mm PNG without a display.

    The aspect is the scan's own 38.1 x 30.0 mm, so a saved image can be
    measured with a ruler - which is the whole point of handing it to a
    clinician. ``roi`` draws the tracker rectangle when given.
    """
    import matplotlib

    matplotlib.use("Agg", force=True)
    from matplotlib.backends.backend_agg import FigureCanvasAgg
    from matplotlib.figure import Figure
    from matplotlib.patches import Rectangle

    fig = Figure(figsize=FIGURE_SIZE, dpi=dpi)
    canvas = FigureCanvasAgg(fig)
    ax = fig.add_subplot(111)
    im = ax.imshow(rec.image(), cmap="gray", vmin=0, vmax=255,
                   extent=grid_extent(), aspect="equal",
                   interpolation="nearest", origin="upper")
    ax.set_xlabel("x [mm]")
    ax.set_ylabel("z [mm]")
    rect = roi_rect_mm(roi)
    if rect is not None:
        x_left, x_right, z_top, z_bottom = rect
        ax.add_patch(Rectangle((x_left, z_top), x_right - x_left,
                               z_bottom - z_top, fill=False,
                               edgecolor="#4fc3f7", linewidth=1.0))
    h = rec.header
    title = f"frame {h.frame_seq}  N_pw {h.n_pw}  peak {h.peak_env}"
    if h.stale_rf:
        title += "  [STALE RF]"
    if h.tracker_lost:
        title += "  [TRACKER LOST]"
    ax.set_title(title)
    fig.colorbar(im, ax=ax, label="dB / LSB", fraction=0.035)
    fig.tight_layout()

    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    canvas.print_figure(path, dpi=dpi)
    return path


class FrameSlot:
    """One latest-frame slot shared by the reader thread and the GUI."""

    def __init__(self) -> None:
        self._lock = threading.Lock()
        self._record: proto.FrameRecord | None = None
        self.frames = 0
        self.crc_errors = 0
        self.resyncs = 0
        self.t0 = time.monotonic()
        self.last_error: str | None = None
        self.running = True
        self._ack: proto.ControlPacket | None = None
        self.ack_count = 0

    def put(self, rec: proto.FrameRecord) -> None:
        with self._lock:
            self._record = rec
            self.frames += 1
            if not rec.crc_ok:
                self.crc_errors += 1

    def put_ack(self, ack: proto.ControlPacket) -> None:
        with self._lock:
            self._ack = ack
            self.ack_count += 1

    def take(self) -> proto.FrameRecord | None:
        with self._lock:
            return self._record

    def take_ack(self) -> proto.ControlPacket | None:
        with self._lock:
            return self._ack

    @property
    def fps(self) -> float:
        dt = time.monotonic() - self.t0
        return self.frames / dt if dt > 0 else 0.0

    def stop(self) -> None:
        self.running = False


class DisplayReader(threading.Thread):
    """Drain the TCP display stream into a FrameSlot. Never allocates a list."""

    def __init__(self, slot: FrameSlot, host: str, port: int,
                 timeout: float = 5.0, csv_path: str | None = None) -> None:
        super().__init__(daemon=True, name="display-rx")
        self.slot = slot
        self.host = host
        self.port = port
        self.timeout = timeout
        self.csv_path = csv_path
        self.ctrl_lock = threading.Lock()
        self.sock: socket.socket | None = None
        self.next_ctrl_seq = 1
        # send_control() waits on this instead of a fixed sleep: a slow
        # connect used to lose the first control packet (and a fast one paid
        # 200 ms for nothing).
        self.ready = threading.Event()

    def run(self) -> None:
        csv_log: TelemetryCsv | None = None
        try:
            self.sock = socket.create_connection((self.host, self.port),
                                                 timeout=self.timeout)
            self.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            self.sock.settimeout(0.5)
            self.ready.set()
            if self.csv_path:
                csv_log = TelemetryCsv(self.csv_path)
        except OSError as exc:
            self.slot.last_error = f"connect: {exc}"
            self.slot.running = False
            self.ready.set()
            return

        reader = proto.RecordReader()
        self.slot.resyncs = 0
        try:
            while self.slot.running:
                try:
                    data = self.sock.recv(1 << 20)
                except socket.timeout:
                    continue
                if not data:
                    self.slot.last_error = "display stream closed"
                    break
                for rec in reader.feed(data):
                    self.slot.put(rec)
                    if csv_log is not None:
                        csv_log.write(rec)
                for ack in reader.acks:
                    self.slot.put_ack(ack)
                reader.acks.clear()
                self.slot.resyncs = reader.resyncs
        except OSError as exc:
            self.slot.last_error = f"recv: {exc}"
        finally:
            if csv_log is not None:
                csv_log.close()
            self.slot.running = False
            if self.sock is not None:
                self.sock.close()

    def send_control(self, **kw) -> proto.ControlPacket:
        """Send one US_DISP_CTRL_SET (see control_params()) and return it."""
        if not self.ready.wait(self.timeout) or self.sock is None:
            raise RuntimeError("display socket is not connected")
        ctrl = proto.ControlPacket(seq=self.next_ctrl_seq, **kw)
        with self.ctrl_lock:
            self.sock.sendall(ctrl.to_bytes())
            self.next_ctrl_seq = (self.next_ctrl_seq + 1) & 0xFFFF
        return ctrl


class NullSink:
    """--no-gui HUD printer."""

    def start(self, reader: DisplayReader) -> None:
        pass


def frame_status(h: proto.FrameHeader) -> str:
    """Tags for a frame whose RF is not trustworthy, whatever the tracker says.

    ``STALE_RF``: the fabric re-beamformed old DDR (no new RF arrived).
    ``DROPS``: an ingest frame was published incomplete, so the bank held
    stale rows where datagrams were missing. Both have a valid payload CRC -
    only these fields say the pixels are not the current acquisition, so the
    text HUD must carry them as words, not as ``flags 0x11`` / ``drops 4``.
    """
    tags = []
    if h.stale_rf:
        tags.append("[STALE RF]")
    if h.drops:
        tags.append(f"[DROPS {h.drops}]")
    return " ".join(tags)


def tracker_status(h: proto.FrameHeader) -> str:
    """Short operator tags for a tracker frame, in severity order."""
    tags = []
    if h.tracker_lost:
        tags.append("[TRACK LOST]")
    if h.tracker_flags & proto.TRACK_LOW_CONTRAST:
        tags.append("[LOW CONTRAST]")
    if h.tracker_flags & proto.TRACK_ROI_INVALID:
        tags.append("[ROI INVALID]")
    if h.tracker_flags & proto.TRACK_HOLDOVER:
        tags.append("[HOLDOVER]")
    return " ".join(tags)


class LumenStrip:
    """Rolling lumen-diameter waveform with gaps where the tracker has none.

    ``deque(maxlen=600)`` keeps ~11 s at 58 FPS without unbounded growth. A
    frame without both walls stores ``None`` so ``segments()`` breaks the line
    instead of interpolating across a dropout.
    """

    def __init__(self, maxlen: int = LUMEN_STRIP_POINTS) -> None:
        self.points: deque[tuple[int, float | None]] = deque(maxlen=maxlen)

    def append(self, rec: proto.FrameRecord) -> None:
        h = rec.header
        # A diameter measured on stale or partial RF is not a sample of the
        # waveform: leave a gap, exactly as for a frame without walls, rather
        # than drawing a chord (or a flat line) through data that is not a
        # measurement of the current acquisition.
        usable = h.has_walls and not h.stale_rf and not h.drops
        self.points.append(
            (h.frame_seq, h.lumen_diameter_mm if usable else None))

    def segments(self) -> list[tuple[list[int], list[float]]]:
        out: list[tuple[list[int], list[float]]] = []
        xs: list[int] = []
        ys: list[float] = []
        for i, (_seq, value) in enumerate(self.points):
            if value is None:
                if xs:
                    out.append((xs, ys))
                    xs, ys = [], []
                continue
            xs.append(i)
            ys.append(value)
        if xs:
            out.append((xs, ys))
        return out


class TelemetryCsv:
    """Per-frame telemetry log written on the reader thread."""

    FIELDS = (
        "time_ns", "frame_seq", "n_pw", "peak_env", "scan_us", "drops",
        "frames_missed", "flags", "tracker_flags", "has_walls", "lumen_mm",
        "ant_mm", "post_mm", "wall_vel_mm_s", "lumen_vel_mm_s",
    )

    def __init__(self, path: str) -> None:
        parent = os.path.dirname(path)
        if parent:
            os.makedirs(parent, exist_ok=True)
        self._file = open(path, "w", newline="", encoding="utf-8")
        self._writer = csv.writer(self._file)
        self._writer.writerow(self.FIELDS)

    def write(self, rec: proto.FrameRecord) -> None:
        h = rec.header
        lumen = f"{h.lumen_diameter_mm:.4f}" if h.has_walls else ""
        self._writer.writerow([
            time.time_ns(), h.frame_seq, h.n_pw, h.peak_env, h.scan_us,
            h.drops, h.frames_missed, f"0x{h.flags:04x}",
            f"0x{h.tracker_flags:02x}", int(h.has_walls), lumen,
            f"{h.ant_depth_mm:.4f}", f"{h.post_depth_mm:.4f}",
            f"{h.wall_velocity_mm_s:.4f}", f"{h.lumen_velocity_mm_s:.4f}",
        ])
        self._file.flush()

    def close(self) -> None:
        self._file.close()


def hud_text(rec: proto.FrameRecord | None, slot: FrameSlot) -> str:
    if rec is None:
        return "waiting for the first frame..."
    h = rec.header
    lumen = f"{h.lumen_diameter_mm:.2f} mm" if h.has_walls else "--"
    text = (
        f"seq {h.frame_seq}  {slot.fps:5.1f} FPS  n_pw {h.n_pw}  "
        f"peak {h.peak_env}  scan {h.scan_us} us  drops {h.drops}  "
        f"missed {h.frames_missed}  crc_err {slot.crc_errors}  "
        f"flags 0x{h.flags:02x}  lumen {lumen}  "
        f"wall {h.wall_velocity_mm_s:+.2f} mm/s"
    )
    status = " ".join(s for s in (frame_status(h), tracker_status(h)) if s)
    return f"{text}  {status}" if status else text


def run_no_gui(args) -> int:
    slot = FrameSlot()
    reader = DisplayReader(slot, args.host, args.port, args.connect_timeout,
                           csv_path=args.csv or None)
    reader.start()
    if args.n_pw:
        try:
            reader.send_control(**control_params(args.n_pw, args.gain,
                                                 args.roi,
                                                 args.angles_list,
                                                 align_t0=args.align_t0))
        except (OSError, RuntimeError, ValueError) as exc:
            print(f"view: control failed: {exc}", file=sys.stderr)
    seen = 0
    last_rec = None
    try:
        while True:
            rec = slot.take()
            if rec is not None and slot.frames != seen:
                seen = slot.frames
                last_rec = rec
                print(hud_text(rec, slot), flush=True)
                if args.frames and seen >= args.frames:
                    break
            if not slot.running:
                # Print the final frame even if the peer closed immediately
                # after it, then leave: the old `slot.take() is not None` loop
                # slept forever on a disconnected daemon.
                rec = slot.take()
                if rec is not None and slot.frames != seen:
                    seen = slot.frames
                    last_rec = rec
                    print(hud_text(rec, slot), flush=True)
                break
            time.sleep(0.05)
    except KeyboardInterrupt:
        pass
    finally:
        slot.stop()
        if args.save_png and last_rec is not None:
            try:
                save_png(last_rec, args.save_png,
                         args.roi if args.show_roi else None)
                print(f"view: saved {args.save_png}", file=sys.stderr)
            except Exception as exc:  # noqa: BLE001 - report, do not mask
                print(f"view: save failed: {exc}", file=sys.stderr)
        if slot.last_error:
            print(f"view: {slot.last_error}", file=sys.stderr)
    return 0 if seen else 1


def run_gui(args) -> int:  # pragma: no cover - needs a display
    import tkinter as tk

    import matplotlib
    from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
    from matplotlib.figure import Figure

    matplotlib.use("TkAgg", force=True)

    slot = FrameSlot()
    reader = DisplayReader(slot, args.host, args.port, args.connect_timeout,
                           csv_path=args.csv or None)
    reader.start()

    root = tk.Tk()
    root.title("nano-soc-ultrasound - live B-mode")
    # Match the figure: 7.5 x 6.2 in at 100 dpi plus the HUD/controls.
    root.geometry("780x760")

    fig = Figure(figsize=FIGURE_SIZE, dpi=100)
    ax = fig.add_subplot(211)
    ax.set_xlabel("x [mm]")
    ax.set_ylabel("z [mm]")
    ax.set_title("waiting for the first frame")
    strip_ax = fig.add_subplot(212)
    strip_ax.set_ylabel("lumen [mm]")
    strip_ax.set_xlabel("frame")
    strip_ax.set_title("carotid lumen")
    lumen = LumenStrip()
    strip_lines: list = []
    blank = np.zeros((proto.HEIGHT, proto.WIDTH), dtype=np.uint8)
    image = ax.imshow(blank, cmap="gray", vmin=0, vmax=255,
                      extent=grid_extent(), aspect="equal",
                      interpolation="nearest", origin="upper")
    ant_line, = ax.plot([], [], color="#4fc3f7", linewidth=0.8, label="walls")
    post_line, = ax.plot([], [], color="#ffb74d", linewidth=0.8)
    from matplotlib.patches import Rectangle

    roi_patch = Rectangle((0, 0), 0, 0, fill=False, edgecolor="#81c784",
                          linewidth=1.0, linestyle="--",
                          label="tracker ROI", visible=False)
    ax.add_patch(roi_patch)
    ax.legend(loc="lower right", fontsize=7)
    fig.colorbar(image, ax=ax, label="dB / LSB", fraction=0.035)
    fig.tight_layout()
    canvas = FigureCanvasTkAgg(fig, master=root)
    canvas.get_tk_widget().pack(fill="both", expand=True)

    hud = tk.StringVar(value="waiting for the first frame...")
    tk.Label(root, textvariable=hud, anchor="w", justify="left",
             font=("TkFixedFont", 9)).pack(fill="x")

    def send(**_kw):
        try:
            reader.send_control(**_kw)
        except (OSError, RuntimeError) as exc:
            hud.set(f"control failed: {exc}")

    def current_npw() -> int:
        try:
            return int(npw.get())
        except ValueError:
            return args.n_pw or 1

    def on_n_pw(value):
        try:
            args.n_pw = int(value)
        except (TypeError, ValueError):
            hud.set(f"N_pw must be 1, 3 or 5 (got {value!r})")
            return
        _send_mode()

    def on_gain(value):
        try:
            args.gain = int(float(value))
        except (TypeError, ValueError):
            hud.set(f"gain must be 0..31 (got {value!r})")
            return
        _send_mode()

    def on_roi(_evt=None):
        r = roi_var.get().split(",")
        if len(r) != 4:
            hud.set("ROI must be x0,x1,z0,z1")
            return
        try:
            roi = tuple(int(v) for v in r)
        except ValueError:
            hud.set(f"ROI must be integers (got {roi_var.get()!r})")
            return
        args.roi = roi
        update_roi()
        _send_mode()

    def _send_mode():
        try:
            send(**control_params(current_npw(), args.gain, args.roi,
                                  args.angles_list,
                                  align_t0=args.align_t0))
        except ValueError as exc:
            hud.set(str(exc))

    bar = tk.Frame(root)
    bar.pack(fill="x")
    tk.Label(bar, text="N_pw").pack(side="left")
    npw = tk.StringVar(value=str(args.n_pw or 1))
    tk.OptionMenu(bar, npw, "1", "3", "5", command=on_n_pw).pack(side="left")
    tk.Label(bar, text="gain").pack(side="left")
    gain = tk.Scale(bar, from_=0, to=31, orient="horizontal", length=110,
                    command=on_gain)
    gain.set(args.gain)
    gain.pack(side="left")
    tk.Label(bar, text="ROI x0,x1,z0,z1").pack(side="left")
    roi_var = tk.StringVar(value=",".join(str(v) for v in args.roi))
    ent = tk.Entry(bar, textvariable=roi_var, width=16)
    ent.pack(side="left")
    ent.bind("<Return>", on_roi)
    tk.Button(bar, text="apply", command=on_roi).pack(side="left")

    def on_save():
        rec = slot.take()
        if rec is None:
            hud.set("nothing to save yet")
            return
        path = args.save_png or default_save_path(rec)
        try:
            save_png(rec, path, args.roi if args.show_roi else None)
            hud.set(f"saved {path}")
        except Exception as exc:  # noqa: BLE001 - show it, do not crash Tk
            hud.set(f"save failed: {exc}")

    tk.Button(bar, text="Save PNG", command=on_save).pack(side="left")

    last = {"n": 0}

    def update_roi():
        rect = roi_rect_mm(args.roi) if args.show_roi else None
        if rect is None:
            roi_patch.set_visible(False)
            return
        x_left, x_right, z_top, z_bottom = rect
        roi_patch.set_xy((x_left, z_top))
        roi_patch.set_width(x_right - x_left)
        roi_patch.set_height(z_bottom - z_top)
        roi_patch.set_visible(True)

    update_roi()

    def pump():
        rec = slot.take()
        n = slot.frames
        if rec is not None and n != last["n"]:
            last["n"] = n
            image.set_data(rec.image())
            h = rec.header
            hud.set(hud_text(rec, slot))
            title = f"frame {h.frame_seq}"
            status = frame_status(h)
            if status:
                title += "  " + status
            status = tracker_status(h)
            if status:
                title += "  " + status
            ax.set_title(title, color="#d32f2f" if h.stale_rf else "black")
            npw.set(npw_label(h, npw.get(), args.n_pw != 0))
            if h.has_walls:
                ant_line.set_data([X_MIN_MM, X_MAX_MM],
                                  [h.ant_depth_mm, h.ant_depth_mm])
                post_line.set_data([X_MIN_MM, X_MAX_MM],
                                   [h.post_depth_mm, h.post_depth_mm])
            else:
                ant_line.set_data([], [])
                post_line.set_data([], [])
            # Rolling lumen waveform: a frame with no walls breaks the line.
            lumen.append(rec)
            for line in strip_lines:
                line.remove()
            strip_lines.clear()
            for xs, ys in lumen.segments():
                line, = strip_ax.plot(xs, ys, color="#4fc3f7",
                                      linewidth=1.0)
                strip_lines.append(line)
            strip_ax.relim()
            strip_ax.autoscale_view()
            strip_ax.set_title("carotid lumen --" if not h.has_walls
                               else "carotid lumen")
            canvas.draw_idle()
        if slot.running:
            root.after(15, pump)
        else:
            # The reader thread only clears `running` when the socket closes
            # or errors, so this is the disconnect path: say so instead of
            # freezing on the last image.
            hud.set(f"stream ended: {slot.last_error or 'closed'}")

    root.protocol("WM_DELETE_WINDOW", lambda: (slot.stop(), root.destroy()))
    root.after(50, pump)

    def initial_control():
        # No fixed sleep: wait for the reader thread to finish connecting so
        # the first SET cannot be sent into an unconnected socket.
        if not reader.ready.is_set() and slot.running:
            root.after(50, initial_control)
            return
        if args.n_pw:
            on_n_pw(str(args.n_pw))

    root.after(50, initial_control)
    root.mainloop()
    slot.stop()
    return 0


def _join_negative_angle_values(argv: list[str]) -> list[str]:
    """Turn ``--angles -9,0,9`` into ``--angles=-9,0,9``.

    argparse reads a value that starts with '-' as an option, and the first
    angle of a symmetric set is negative. Both spellings work after this.
    """
    out: list[str] = []
    i = 0
    while i < len(argv):
        if (argv[i] == "--angles" and i + 1 < len(argv)
                and "," in argv[i + 1]):
            out.append("--angles=" + argv[i + 1])
            i += 2
        else:
            out.append(argv[i])
            i += 1
    return out


def parse_args(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--host", default="192.168.10.2")
    ap.add_argument("--port", type=int, default=7000)
    ap.add_argument("--connect-timeout", type=float, default=5.0)
    ap.add_argument("--no-gui", action="store_true",
                    help="decode and print a HUD line per frame instead of drawing")
    ap.add_argument("--frames", type=int, default=0,
                    help="--no-gui: stop after N frames (0 = forever)")
    ap.add_argument("--n-pw", type=int, choices=(1, 3, 5), default=0,
                    help="send US_DISP_CTRL_SET with this compounding depth")
    ap.add_argument("--gain", type=int, default=0, help="gain_shift 0..31")
    ap.add_argument("--angles", default="",
                    help="comma-separated steering angles in degrees, one per "
                         "angle of --n-pw (default: the symmetric presets)")
    ap.add_argument("--roi", type=lambda s: tuple(int(v) for v in s.split(",")),
                    default=None,
                    help="x0,x1,z0,z1 for the tracker ROI mailbox "
                         "(default: aligned 120,151,135,295; "
                         "--no-align-t0 switches to 120,151,143,280)")
    ap.add_argument("--align-t0", action=argparse.BooleanOptionalAction,
                    default=True,
                    help="select the tracker windows that match the RF "
                         "replay geometry (default on)")
    ap.add_argument("--show-roi", action="store_true",
                    help="draw the tracker ROI rectangle over the image")
    ap.add_argument("--save-png", default="",
                    help="save the current frame as a 1:1 mm PNG (the GUI's "
                         "'Save PNG' button uses this path when given)")
    ap.add_argument("--csv", default="",
                    help="write per-frame telemetry to this CSV (recreated on "
                         "every start), on the reader thread so the GUI "
                         "cannot drop rows")
    if argv is None:
        argv = sys.argv[1:]
    args = ap.parse_args(_join_negative_angle_values(list(argv)))
    args.angles_list = (tuple(float(v) for v in args.angles.split(","))
                        if args.angles else None)
    return args


def main(argv=None) -> int:
    args = parse_args(argv)
    if args.roi is None:
        from host import replay

        args.roi = replay.ROI_DEFAULT if args.align_t0 else replay.ROI_LEGACY
    if len(args.roi) != 4:
        print("--roi must be x0,x1,z0,z1", file=sys.stderr)
        return 2
    return run_no_gui(args) if args.no_gui else run_gui(args)


if __name__ == "__main__":
    sys.exit(main())
