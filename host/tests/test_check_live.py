"""check_live tests: a local fake daemon must pass every wire assertion."""

from __future__ import annotations

import socket
import threading
import time

import numpy as np
import pytest

from host import check_live, display as proto


def _record(seq: int, *, pixels: bytes, stale: bool = False) -> proto.FrameRecord:
    hdr = proto.FrameHeader(
        frame_seq=seq, n_pw=1, angle_mask=1, peak_env=1000 + seq,
        payload_crc32=proto.crc32_ieee(pixels),
        tracker_flags=proto.TRACK_ANT_FOUND | proto.TRACK_POST_FOUND,
        lumen_diameter_q6=400, ant_depth_q6=1152, post_depth_q6=1600,
        scan_us=2600, frames_missed=0, flags=proto.FLAG_TELEMETRY_VALID
        | (proto.FLAG_STALE_RF if stale else 0),
        telemetry_frame_seq=max(2, seq - 1), reserved0=0,
    )
    return proto.FrameRecord(hdr, pixels)


class FakeDaemon(threading.Thread):
    def __init__(self, records):
        super().__init__(daemon=True)
        self.records = records
        self.srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.srv.bind(("127.0.0.1", 0))
        self.srv.listen(1)
        self.port = self.srv.getsockname()[1]

    def run(self):
        conn, _ = self.srv.accept()
        try:
            for rec in self.records:
                blob = rec.to_bytes()
                try:
                    for off in range(0, len(blob), 65536):
                        conn.sendall(blob[off:off + 65536])
                except (BrokenPipeError, ConnectionResetError):
                    return      # the client only reads the frames it asked for
                time.sleep(0.01)
            time.sleep(0.2)
        finally:
            conn.close()
            self.srv.close()


def _pixels(seed: int) -> bytes:
    img = np.full((proto.HEIGHT, proto.WIDTH), 40 + seed, dtype=np.uint8)
    return img.tobytes()


def test_live_run_passes(capsys):
    recs = [_record(seq, pixels=_pixels(seq)) for seq in range(2, 8)]
    daemon = FakeDaemon(recs)
    daemon.start()
    try:
        rc = check_live.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                              "--frames", "5", "--timeout", "5"])
    finally:
        daemon.join(timeout=2)
    out = capsys.readouterr().out
    assert rc == 0, out
    assert "PASS  crc" in out
    assert "PASS  seq" in out
    assert "PASS  fresh" in out
    assert "PASS  telemetry" in out
    assert "PASS  drops" in out
    assert "PASS  scan" in out
    assert "0 failure(s)" in out


def test_stale_rf_is_a_failure(capsys):
    recs = [_record(seq, pixels=_pixels(seq), stale=True) for seq in range(2, 6)]
    daemon = FakeDaemon(recs)
    daemon.start()
    try:
        rc = check_live.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                              "--frames", "4", "--timeout", "5"])
    finally:
        daemon.join(timeout=2)
    out = capsys.readouterr().out
    assert rc == 1
    assert "FAIL  fresh" in out
    assert "STALE_RF" in out


def test_static_source_expects_one_image(capsys):
    same = _pixels(0)
    recs = [_record(seq, pixels=same) for seq in range(2, 6)]
    daemon = FakeDaemon(recs)
    daemon.start()
    try:
        rc = check_live.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                              "--frames", "4", "--timeout", "5", "--static"])
    finally:
        daemon.join(timeout=2)
    out = capsys.readouterr().out
    assert rc == 0, out
    assert "static source: 1 distinct image" in out


def test_frame_seq_wrap_is_not_a_regression_or_a_calibration_frame():
    """65535 -> 0 -> 1 is one healthy run, not a reset plus frame 1."""
    rep = check_live.Report()
    recs = [_record(seq, pixels=_pixels(seq & 0x3F))
            for seq in (65534, 65535, 0, 1)]
    check_live.check_frame_seq(rep, recs)
    assert rep.failures == 0


def test_first_frame_one_is_still_the_calibration_frame():
    rep = check_live.Report()
    recs = [_record(seq, pixels=_pixels(seq)) for seq in (1, 2, 3)]
    check_live.check_frame_seq(rep, recs)
    assert rep.failures == 1


def test_telemetry_lag_survives_the_wrap():
    """Core 1's counter and the fabric's can straddle 65535 -> 0."""
    rep = check_live.Report()
    recs = [_record(seq, pixels=_pixels(seq & 0x3F)) for seq in (65535, 0)]
    recs[0].header.telemetry_frame_seq = 65534
    recs[1].header.telemetry_frame_seq = 65535
    check_live.check_telemetry(rep, recs)
    assert rep.failures == 0


def test_ingest_drops_are_a_failure(capsys):
    """A frame with missing datagrams still has a valid CRC and plausible
    pixels; `drops` is the only wire fact that says it is incomplete."""
    recs = []
    for seq in range(2, 7):
        rec = _record(seq, pixels=_pixels(seq))
        rec.header.drops = 12 if seq == 4 else 0
        recs.append(rec)
    daemon = FakeDaemon(recs)
    daemon.start()
    try:
        rc = check_live.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                              "--frames", "5", "--timeout", "5"])
    finally:
        daemon.join(timeout=2)
    out = capsys.readouterr().out
    assert rc == 1
    assert "FAIL  drops" in out


def test_rate_expectation_is_the_locked_paced_slot():
    """check_live must not print an expected rate from a retired slot.

    17.2 ms/angle predates the production pacing; the live tools all pace at
    probe.silicon_angle_period_ns (18 / 18 / 19 ms = 55.56 / 18.52 / 10.53
    FPS), and check_live's expected rate has to come from the same place.
    """
    from host import probe

    for n_pw in (1, 3, 5):
        assert check_live.EXPECTED_FPS[n_pw] == pytest.approx(
            probe.silicon_n_pw_fps(n_pw))
    assert check_live.EXPECTED_FPS[1] == pytest.approx(55.56, abs=0.01)
