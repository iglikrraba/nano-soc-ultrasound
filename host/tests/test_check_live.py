"""check_live tests: a local fake daemon must pass every wire assertion."""

from __future__ import annotations

import socket
import threading
import time

import numpy as np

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
