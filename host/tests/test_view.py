"""Viewer tests: the reader thread, the single-slot contract and the HUD.

No display is required: ``--no-gui`` exercises the same reader thread and HUD
path the Tk window uses, with a fake daemon on a loopback socket.
"""

from __future__ import annotations

import pathlib
import socket
import threading
import time

import pytest

from host import display as proto
from host import view


def _record(seq: int, *, stale: bool = False, walls: bool = True) -> proto.FrameRecord:
    pix = bytes((i * 3 + seq) & 0xFF for i in range(proto.PIX_BYTES))
    flags = proto.FLAG_TELEMETRY_VALID
    if stale:
        flags |= proto.FLAG_STALE_RF
    hdr = proto.FrameHeader(
        frame_seq=seq, n_pw=1, angle_mask=1, peak_env=1000 + seq,
        payload_crc32=proto.crc32_ieee(pix),
        tracker_flags=(proto.TRACK_ANT_FOUND | proto.TRACK_POST_FOUND
                       if walls else 0),
        lumen_diameter_q6=400, ant_depth_q6=1152, post_depth_q6=1600,
        scan_us=47000, flags=flags, telemetry_frame_seq=seq,
    )
    return proto.FrameRecord(hdr, pix)


class FakeDaemon(threading.Thread):
    """Serve N records over TCP exactly the way us_daemon does."""

    def __init__(self, records: list[proto.FrameRecord], chunk: int = 65536,
                 prelude: bytes = b""):
        super().__init__(daemon=True, name="fake-daemon")
        self.records = records
        self.chunk = chunk
        self.prelude = prelude
        self.srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.srv.bind(("127.0.0.1", 0))
        self.srv.listen(1)
        self.port = self.srv.getsockname()[1]
        self.ctrl = b""
        self.sent = 0

    def run(self) -> None:
        conn, _ = self.srv.accept()
        try:
            if self.prelude:
                conn.sendall(self.prelude)
            for rec in self.records:
                blob = rec.to_bytes()
                for off in range(0, len(blob), self.chunk):
                    conn.sendall(blob[off:off + self.chunk])
                self.sent += 1
                time.sleep(0.12)

            # The viewer sends its control packet shortly after connecting;
            # it sits in the socket buffer until we read it, so do that after
            # the record burst rather than racing a 50 ms per-record timeout.
            deadline = time.monotonic() + 1.5
            while len(self.ctrl) < proto.CTRL_LEN and time.monotonic() < deadline:
                conn.settimeout(0.1)
                try:
                    part = conn.recv(proto.CTRL_LEN - len(self.ctrl))
                except (socket.timeout, OSError):
                    continue
                if not part:
                    break
                self.ctrl += part
        finally:
            conn.close()
            self.srv.close()


def test_frame_slot_keeps_only_the_latest():
    slot = view.FrameSlot()
    for seq in range(1, 6):
        slot.put(_record(seq))
    got = slot.take()
    assert got is not None and got.header.frame_seq == 5
    assert slot.frames == 5
    # A second take returns the same latest frame, never a queue.
    assert slot.take().header.frame_seq == 5


def test_control_params_never_send_zero_angles():
    """N_pw > 1 must carry the angle table the fabric programs."""
    p1 = view.control_params(1, 0, (112, 143, 320, 620))
    assert p1["n_pw"] == 1 and p1["theta_q21"][0] == 0

    p3 = view.control_params(3, 4, (112, 143, 320, 620))
    assert p3["n_pw"] == 3
    assert p3["theta_q21"][:3] == tuple(view.deg_to_q21(a)
                                        for a in (-7.2, 0.0, 7.2))
    assert p3["theta_q21"][3] == 0

    p5 = view.control_params(5, 0, (112, 143, 320, 620))
    assert p5["theta_q21"][:5] == tuple(view.deg_to_q21(a)
                                        for a in (-16.2, -7.2, 0.0, 7.2, 16.2))

    # Explicit --angles overrides, but must match the mode and the limit.
    ok = view.control_params(3, 0, (112, 143, 320, 620),
                             angles_deg=(-9.0, 0.0, 9.0))
    assert ok["theta_q21"][2] == view.deg_to_q21(9.0)
    with pytest.raises(ValueError):
        view.control_params(3, 0, (112, 143, 320, 620), angles_deg=(0.0,))
    with pytest.raises(ValueError):
        view.control_params(1, 0, (112, 143, 320, 620), angles_deg=(30.0,))
    with pytest.raises(ValueError):
        view.control_params(2, 0, (112, 143, 320, 620))


def test_control_params_selects_the_matching_tracker_windows():
    """`--align-t0` picks the wall windows; `--no-align-t0` the legacy set."""
    on = view.control_params(1, 0, (120, 151, 135, 295))
    off = view.control_params(1, 0, (120, 151, 143, 280), align_t0=False)
    assert on["roi_z0"] == 135 and on["roi_ant0"] == 135
    assert on["roi_post1"] == 255 and on["roi_min_span"] == 40
    assert off["roi_ant0"] == 143 and off["roi_post1"] == 235
    args = view.parse_args(["--no-gui"])
    assert args.align_t0 is True and args.roi is None
    legacy = view.parse_args(["--no-gui", "--no-align-t0"])
    assert legacy.align_t0 is False


def test_npw_label_follows_the_stream_unless_pinned():
    hdr = proto.FrameHeader(n_pw=5)
    assert view.npw_label(hdr, "1", pinned=False) == "5"
    assert view.npw_label(hdr, "1", pinned=True) == "1"


def test_figure_aspect_matches_the_scan():
    # 38.1 mm x 30.0 mm; aspect="equal" needs a figure of the same order, or
    # the image is stretched vertically (the old 5.0 x 8.0 figure).
    assert view.SCAN_ASPECT == pytest.approx(38.1 / 30.0)
    fig_ratio = view.FIGURE_SIZE[0] / view.FIGURE_SIZE[1]
    assert abs(fig_ratio - view.SCAN_ASPECT) < 0.1


def test_reader_marks_the_slot_dead_when_the_peer_closes():
    daemon = FakeDaemon([_record(1)], chunk=4096)
    daemon.start()
    slot = view.FrameSlot()
    reader = view.DisplayReader(slot, "127.0.0.1", daemon.port, timeout=2.0)
    reader.start()
    try:
        deadline = time.monotonic() + 3.0
        while slot.running and time.monotonic() < deadline:
            time.sleep(0.02)
        assert not slot.running
        assert slot.last_error is not None
        assert "closed" in slot.last_error
        assert slot.take() is not None      # the frame that did arrive is kept
    finally:
        slot.stop()
        daemon.join(timeout=2)


def test_grid_extent_is_the_ratified_grid():
    left, right, bottom, top = view.grid_extent()
    assert left == pytest.approx(-19.05)
    assert right == pytest.approx(19.05)
    assert top == pytest.approx(5.0)      # imshow rows start at 5 mm
    assert bottom == pytest.approx(35.0)


def test_record_reader_parses_ctrl_ack_without_a_resync():
    """ACKs share the TCP stream; they are packets, not corrupt frames."""
    ack = proto.ControlPacket(type=proto.CTRL_ACK, flags=proto.ACK_OK)
    rec = _record(4)
    reader = proto.RecordReader()

    # Split the ACK so the parser has to buffer across feeds.
    blob = ack.to_bytes()
    assert list(reader.feed(blob[:7])) == []
    out = list(reader.feed(blob[7:] + rec.to_bytes()))

    assert len(out) == 1 and out[0].header.frame_seq == 4
    assert reader.resyncs == 0
    assert len(reader.acks) == 1
    assert reader.acks[0].type == proto.CTRL_ACK
    assert reader.acks[0].flags == proto.ACK_OK


def test_reader_surfaces_a_ctrl_ack_to_the_slot():
    ack = proto.ControlPacket(type=proto.CTRL_ACK, flags=proto.ACK_ROI_INVALID)
    daemon = FakeDaemon([_record(1)], chunk=4096, prelude=ack.to_bytes())
    daemon.start()
    slot = view.FrameSlot()
    reader = view.DisplayReader(slot, "127.0.0.1", daemon.port, timeout=2.0)
    reader.start()
    try:
        deadline = time.monotonic() + 3.0
        while slot.running and time.monotonic() < deadline:
            time.sleep(0.02)
        got = slot.take_ack()
        assert got is not None and got.type == proto.CTRL_ACK
        assert got.flags & proto.ACK_ROI_INVALID
        assert slot.ack_count == 1
    finally:
        slot.stop()
        daemon.join(timeout=2)


def test_lumen_strip_breaks_the_line_without_walls():
    strip = view.LumenStrip(maxlen=5)
    for seq in range(1, 8):
        strip.append(_record(seq, walls=(seq != 6)))
    assert len(strip.points) == 5          # deque(maxlen=600) semantics
    segs = strip.segments()
    # A dropout at seq 3/4 produces two separate polylines, never a chord
    # across the missing lumen.
    assert len(segs) == 2, segs
    assert all(ys for _xs, ys in segs)


def test_hud_shows_lumen_dash_and_tracker_tags():
    hdr = proto.FrameHeader(
        frame_seq=8, n_pw=1, peak_env=10,
        tracker_flags=(proto.TRACK_LOW_CONTRAST | proto.TRACK_ROI_INVALID
                       | proto.TRACK_HOLDOVER),
        flags=proto.FLAG_TELEMETRY_VALID,
    )
    rec = proto.FrameRecord(hdr, bytes(proto.PIX_BYTES))
    slot = view.FrameSlot()
    txt = view.hud_text(rec, slot)
    assert "lumen --" in txt
    assert "[LOW CONTRAST]" in txt
    assert "[ROI INVALID]" in txt
    assert "[HOLDOVER]" in txt
    lost = proto.FrameHeader(frame_seq=9, flags=proto.FLAG_TRACKER_LOST)
    assert "[TRACK LOST]" in view.hud_text(
        proto.FrameRecord(lost, bytes(proto.PIX_BYTES)), slot)


def test_reader_writes_telemetry_csv(tmp_path):
    daemon = FakeDaemon([_record(1), _record(2, walls=False)], chunk=8192)
    daemon.start()
    slot = view.FrameSlot()
    out = tmp_path / "telemetry.csv"
    reader = view.DisplayReader(slot, "127.0.0.1", daemon.port, timeout=2.0,
                                csv_path=str(out))
    reader.start()
    try:
        deadline = time.monotonic() + 3.0
        while slot.running and time.monotonic() < deadline:
            time.sleep(0.02)
    finally:
        slot.stop()
        reader.join(timeout=2)
        daemon.join(timeout=2)

    import csv as _csv
    rows = list(_csv.reader(out.open(encoding="utf-8")))
    assert rows[0][:3] == ["time_ns", "frame_seq", "n_pw"]
    assert len(rows) == 3                 # header + two frames
    assert rows[1][1] == "1" and rows[2][1] == "2"
    assert rows[2][9] == "0"              # has_walls for the dropout frame
    assert rows[1][10] != ""              # lumen logged when walls exist


def test_hud_reports_the_contract_fields():
    rec = _record(9, stale=True)
    slot = view.FrameSlot()
    slot.put(rec)
    txt = view.hud_text(rec, slot)
    for field in ("seq 9", "n_pw 1", "peak 1009", "scan 47000 us",
                  "lumen 6.25 mm", "wall +0.00 mm/s"):
        assert field in txt, (field, txt)


def test_hud_tags_stale_and_incomplete_frames():
    """A text HUD is the whole display over SSH: a frame of old or partial
    RF must be tagged, not left as `flags 0x11` / `drops 4` for the operator
    to decode."""
    slot = view.FrameSlot()
    assert "[STALE RF]" in view.hud_text(_record(9, stale=True), slot)
    lossy = _record(10)
    lossy.header.drops = 4
    txt = view.hud_text(lossy, slot)
    assert "[DROPS 4]" in txt and "drops 4" in txt
    clean = view.hud_text(_record(11), slot)
    assert "[STALE RF]" not in clean and "[DROPS" not in clean


def test_lumen_strip_breaks_the_line_on_stale_or_incomplete_frames():
    """A diameter measured on stale or partial RF is not a sample of the
    waveform: store a gap, exactly as for a frame without walls."""
    strip = view.LumenStrip(maxlen=8)
    for seq in range(1, 7):
        rec = _record(seq)
        if seq == 3:
            rec.header.flags |= proto.FLAG_STALE_RF
        if seq == 5:
            rec.header.drops = 2
        strip.append(rec)
    values = [v for _seq, v in strip.points]
    assert values == [6.25, 6.25, None, 6.25, None, 6.25]
    assert len(strip.segments()) == 3


def test_no_gui_reads_and_sends_control(capsys):
    records = [_record(i) for i in range(1, 4)]
    daemon = FakeDaemon(records, chunk=4096)   # forces header/payload splits
    daemon.start()
    try:
        rc = view.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                        "--no-gui", "--frames", "3", "--n-pw", "3",
                        "--roi", "112,143,320,620"])
    finally:
        daemon.join(timeout=2)

    out = capsys.readouterr().out
    assert rc == 0
    # The slot keeps one latest frame, so a 50 ms HUD poll may skip the first
    # one; what must not happen is a stale or out-of-order seq at the end.
    assert out.count("seq ") >= 2
    assert "seq 3 " in out
    assert daemon.sent == 3
    assert len(daemon.ctrl) == proto.CTRL_LEN
    ctrl = proto.ControlPacket.from_bytes(daemon.ctrl)
    assert ctrl.n_pw == 3 and ctrl.roi_z0 == 320
    assert ctrl.type == proto.CTRL_SET
    # The N_pw=3 control carries the -7.2/0/+7.2 table, not zeros.
    assert ctrl.theta_q21[0] == view.deg_to_q21(-7.2)
    assert ctrl.theta_q21[1] == 0
    assert ctrl.theta_q21[2] == view.deg_to_q21(7.2)


def test_cli_angles_reach_the_control_packet():
    daemon = FakeDaemon([_record(1)], chunk=65536)
    daemon.start()
    try:
        view.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                   "--no-gui", "--frames", "1", "--n-pw", "3",
                   "--angles", "-9,0,9"])
    finally:
        daemon.join(timeout=2)
    ctrl = proto.ControlPacket.from_bytes(daemon.ctrl)
    assert ctrl.theta_q21[:3] == (view.deg_to_q21(-9.0), 0,
                                  view.deg_to_q21(9.0))


def test_no_gui_without_a_server_fails_cleanly():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    rc = view.main(["--host", "127.0.0.1", "--port", str(port), "--no-gui",
                    "--frames", "1", "--connect-timeout", "0.3"])
    assert rc == 1


def test_no_gui_returns_when_the_daemon_closes():
    """The old loop condition slept forever on a disconnected peer."""
    daemon = FakeDaemon([_record(1)], chunk=4096)
    daemon.start()
    try:
        t0 = time.monotonic()
        rc = view.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                        "--no-gui"])          # no --frames: must still exit
        elapsed = time.monotonic() - t0
    finally:
        daemon.join(timeout=2)
    assert rc == 0
    assert elapsed < 5.0


def test_roi_rect_mm_is_the_pixel_roi_in_millimetres():
    rect = view.roi_rect_mm((112, 143, 320, 620))
    assert rect is not None
    x_left, x_right, z_top, z_bottom = rect
    # Symmetric about x=0: 112 and 143 are the same distance from 127.5.
    assert x_left == pytest.approx(-x_right, abs=1e-6)
    sx = (view.X_MAX_MM - view.X_MIN_MM) / (proto.WIDTH - 1)
    sz = (view.Z_MAX_MM - view.Z_MIN_MM) / (proto.HEIGHT - 1)
    assert x_left == pytest.approx(view.X_MIN_MM + 112 * sx)
    assert x_right == pytest.approx(view.X_MIN_MM + 143 * sx)
    assert z_top == pytest.approx(view.Z_MIN_MM + 320 * sz)
    assert z_bottom == pytest.approx(view.Z_MIN_MM + 620 * sz)
    # The carotid strip is 17.5..29.2 mm deep: the default ROI must sit on it.
    assert 17.0 < z_top < 18.0 and 29.0 < z_bottom < 30.0
    assert view.roi_rect_mm((10, 5, 320, 620)) is None
    assert view.roi_rect_mm(None) is None


def test_save_png_writes_a_measurable_image(tmp_path):
    rec = _record(7, walls=False)
    path = view.save_png(rec, str(tmp_path / "frame.png"),
                         roi=(112, 143, 320, 620))
    blob = pathlib.Path(path).read_bytes()
    assert blob.startswith(b"\x89PNG\r\n\x1a\n")
    assert len(blob) > 5000


def test_no_gui_save_png(tmp_path):
    daemon = FakeDaemon([_record(2)], chunk=4096)
    daemon.start()
    out = tmp_path / "cli.png"
    try:
        rc = view.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                        "--no-gui", "--save-png", str(out),
                        "--show-roi"])
    finally:
        daemon.join(timeout=2)
    assert rc == 0
    assert out.read_bytes().startswith(b"\x89PNG\r\n\x1a\n")


def test_save_filename_survives_the_frame_seq_wrap():
    """`view_{seq:06d}.png` overwrote an image every 65,536 frames."""
    rec = _record(1)
    first = view.default_save_path(rec, now_ns=1_700_000_000_000_000_000)
    second = view.default_save_path(rec, now_ns=1_700_000_000_000_000_001)
    assert first != second, "the same frame_seq saved twice must not overwrite"
    assert "000001" in first

    # A wrapped frame and the old one are also distinct.
    wrapped = view.default_save_path(_record(0),
                                     now_ns=1_700_000_000_000_000_002)
    assert len({first, second, wrapped}) == 3
