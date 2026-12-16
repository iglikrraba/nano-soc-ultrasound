"""Offline tests for the ADR-0004 sign-off driver.

The live run needs the board; the *decision* does not.  These tests build the
same ``Aggregate`` the live loop builds and check every failure mode, then run
``run_mode`` end to end against a fake display/RF endpoint so the socket and
subprocess plumbing is exercised without silicon.
"""

from __future__ import annotations

import json
import socket
import threading
import time
from pathlib import Path

import numpy as np
import pytest

from host import arm_gate_signoff as signoff
from host import display as proto

REPO_ROOT = Path(__file__).resolve().parents[2]
SENDER = REPO_ROOT / "host" / "rf_send"


def _ack(*, ok: bool = True, gate: bool = True) -> proto.ControlPacket:
    flags = 0
    if ok:
        flags |= proto.ACK_OK
    if gate:
        flags |= proto.ACK_ARM_GATE
    return proto.ControlPacket(type=proto.CTRL_ACK, flags=flags)


def _agg(npw: int = 1, frames: int = 60, **kw) -> signoff.Aggregate:
    want = signoff.expected_fps(npw)
    agg = signoff.Aggregate(
        frames=frames, gate_frames=frames, telemetry=frames,
        t_first=0.0, t_last=(frames - 1) / want,
        drops_first=0, drops_last=0, missed_first=0, missed_last=0,
    )
    for name, value in kw.items():
        setattr(agg, name, value)
    return agg


def test_clean_run_passes_for_every_mode() -> None:
    for npw in (1, 3, 5):
        result = signoff.evaluate(npw, _agg(npw), _ack())
        assert result.ok, result.failures
        assert result.observed_fps == pytest.approx(
            signoff.expected_fps(npw), rel=1e-9)


def test_missing_gate_is_a_failure() -> None:
    result = signoff.evaluate(1, _agg(), _ack(gate=False))
    assert not result.ok
    assert any("ARM_GATE" in f for f in result.failures)


def test_stale_frame_is_a_failure() -> None:
    result = signoff.evaluate(1, _agg(stale=1), _ack())
    assert not result.ok
    assert any("STALE_RF" in f for f in result.failures)


def test_post_stop_allowance_and_stale() -> None:
    # The fabric holds three already-armed frames under the gate: they may
    # drain cleanly, but no more, and none may carry STALE_RF.
    assert signoff.evaluate(1, _agg(post_stop=3), _ack()).ok
    result = signoff.evaluate(1, _agg(post_stop=4), _ack())
    assert not result.ok
    assert any("after the sender stopped" in f for f in result.failures)
    stale = signoff.evaluate(1, _agg(post_stop=2, post_stop_stale=1), _ack())
    assert not stale.ok
    assert any("STALE_RF" in f for f in stale.failures)


def test_crc_drops_and_missed_are_failures() -> None:
    for kw, needle in (
        ({"crc_bad": 1}, "CRC"),
        ({"drops_first": 4, "drops_last": 6}, "drops"),
        ({"missed_first": 10, "missed_last": 11}, "frames_missed"),
        ({"no_gate": 1, "gate_frames": 59}, "ARM_GATE"),
        ({"frames": 0, "gate_frames": 0}, "no fresh"),
    ):
        result = signoff.evaluate(1, _agg(**kw), _ack())
        assert not result.ok, kw
        assert any(needle in f for f in result.failures), (kw, result.failures)


def test_check_ref_failure_is_a_failure() -> None:
    result = signoff.evaluate(1, _agg(), _ack(), check_ref_ok=False)
    assert not result.ok
    assert any("check_ref" in f for f in result.failures)


def test_low_frame_rate_is_a_failure() -> None:
    slow = _agg(frames=10)
    slow.t_first, slow.t_last = 0.0, 0.5      # 18 FPS, below 90% of 55.5
    result = signoff.evaluate(1, slow, _ack())
    assert not result.ok
    assert any("FPS" in f for f in result.failures)


def test_write_raw_is_little_endian_and_round_trips(tmp_path) -> None:
    samples = (np.arange(3 * 4 * 2, dtype=np.int16) - 12).reshape(3, 4, 2)
    path = tmp_path / "rf.int16"
    signoff.write_raw(samples, path)
    back = np.fromfile(path, dtype="<i2").reshape(samples.shape)
    assert np.array_equal(back, samples)
    assert path.stat().st_size == samples.size * 2


class FakeBoard(threading.Thread):
    """Just enough of us_daemon and the RF sink for run_mode to finish."""

    def __init__(self, frames: int, interval: float = 0.01,
                 ack_ok: bool = True, gate: bool = True):
        super().__init__(daemon=True)
        self._stop = threading.Event()
        self.frames = frames
        self.interval = interval
        self.ack_ok = ack_ok
        self.gate = gate
        self._tcp = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self._tcp.bind(("127.0.0.1", 0))
        self._tcp.listen(1)
        self._tcp.settimeout(0.2)
        self.port = self._tcp.getsockname()[1]
        self._udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._udp.bind(("127.0.0.1", 0))
        self._udp.settimeout(0.2)
        self.rf_port = self._udp.getsockname()[1]
        self.rf_datagrams = 0

    def stop(self) -> None:
        self._stop.set()

    def _drain_udp(self) -> None:
        while not self._stop.is_set():
            try:
                self._udp.recvfrom(2048)
                self.rf_datagrams += 1
            except socket.timeout:
                continue

    def run(self) -> None:
        threading.Thread(target=self._drain_udp, daemon=True).start()
        try:
            conn, _ = self._tcp.accept()
        except socket.timeout:
            return
        with conn:
            conn.settimeout(2.0)
            ctrl = b""
            while len(ctrl) < proto.CTRL_LEN:
                chunk = conn.recv(proto.CTRL_LEN - len(ctrl))
                if not chunk:
                    return
                ctrl += chunk
            conn.sendall(_ack(ok=self.ack_ok, gate=self.gate).to_bytes())
            # A gated daemon only exports after RF arrives (the ARM comes
            # from the ingest), so wait for the sender before streaming.
            deadline = time.monotonic() + 2.0
            while self.rf_datagrams == 0 and time.monotonic() < deadline:
                if self._stop.is_set():
                    return
                time.sleep(0.005)
            payload = bytes(proto.PIX_BYTES)
            for i in range(self.frames):
                if self._stop.is_set():
                    return
                hdr = proto.FrameHeader(
                    frame_seq=i + 1, n_pw=1,
                    flags=proto.FLAG_ARM_GATE | proto.FLAG_TELEMETRY_VALID,
                    payload_crc32=proto.crc32_ieee(payload),
                    drops=0, frames_missed=0)
                conn.sendall(proto.FrameRecord(hdr, payload).to_bytes())
                time.sleep(self.interval)
            while not self._stop.is_set():
                time.sleep(0.02)


@pytest.mark.skipif(not SENDER.is_file(), reason="host/rf_send not built")
def test_run_mode_end_to_end_against_a_fake_board(tmp_path) -> None:
    board = FakeBoard(frames=30, interval=0.01)
    board.start()
    try:
        args = signoff._parse_args([
            "--host", "127.0.0.1",
            "--port", str(board.port),
            "--rf-port", str(board.rf_port),
            "--source", "chirp", "--modes", "1",
            "--seconds", "0.4", "--idle-seconds", "0.15",
            "--no-check-ref", "--sender", str(SENDER),
            "--json", str(tmp_path / "out.json"),
        ])
        result = signoff.run_mode(args, 1)
    finally:
        board.stop()

    assert result.ok, result.failures
    assert result.frames == 30
    assert result.stale == 0
    assert result.post_stop == 0
    assert board.rf_datagrams > 0, "rf_send never reached the fake ingest"


@pytest.mark.skipif(not SENDER.is_file(), reason="host/rf_send not built")
def test_run_mode_fails_fast_without_the_gate(tmp_path) -> None:
    """No ARM_GATE in the ACK: do not stream for --seconds to prove it."""
    board = FakeBoard(frames=30, interval=0.01, gate=False)
    board.start()
    t0 = time.monotonic()
    try:
        args = signoff._parse_args([
            "--host", "127.0.0.1", "--port", str(board.port),
            "--rf-port", str(board.rf_port), "--source", "chirp",
            "--modes", "1", "--seconds", "5", "--idle-seconds", "0.1",
            "--no-check-ref", "--sender", str(SENDER),
            "--json", str(tmp_path / "out.json"),
        ])
        result = signoff.run_mode(args, 1)
    finally:
        board.stop()
    elapsed = time.monotonic() - t0

    assert not result.ok
    assert any("fail-fast" in f for f in result.failures)
    assert elapsed < 2.0, f"streamed for {elapsed:.1f}s despite a bad ACK"
    assert board.rf_datagrams == 0, "rf_send started after the bad ACK"


def test_drain_runs_before_the_sender_starts() -> None:
    src = (REPO_ROOT / "host" / "arm_gate_signoff.py").read_text(encoding="utf-8")
    body = src[src.index("def run_mode("):]
    drain = body.index("_drain_buffered(sock, reader)")
    sender = body.index("subprocess.Popen(")
    assert drain < sender, (
        "frames left from the previous mode must be drained before rf_send "
        "starts, or they fail this window's freshness gate")


def test_wrong_n_pw_and_tracker_fields_are_recorded() -> None:
    agg = _agg()
    agg.wrong_n_pw = 2
    agg.walls_frames = 58
    agg.tracker_flags_last = proto.TRACK_ANT_FOUND | proto.TRACK_POST_FOUND
    result = signoff.evaluate(1, agg, _ack())
    assert not result.ok
    assert any("N_pw" in f for f in result.failures)
    d = result.as_dict()
    assert d["has_walls_frames"] == 58
    assert d["tracker_flags"] == (proto.TRACK_ANT_FOUND |
                                  proto.TRACK_POST_FOUND)
    assert d["wrong_n_pw"] == 2


def test_window_shorter_than_the_frame_minimum_fails() -> None:
    """A handful of frames in a ten-second window is not a pass."""
    result = signoff.evaluate(1, _agg(frames=60), _ack(), seconds=10.0)
    assert not result.ok
    assert any("minimum" in f for f in result.failures)


def test_default_json_name_matches_the_signed_off_audit() -> None:
    args = signoff._parse_args([])
    assert args.json == "host/out/arm_gate_signoff_audit.json"


def test_mid_window_dropped_datagrams_are_a_failure() -> None:
    """One incomplete frame inside the window must fail the sign-off.

    ``drops`` on the wire is a *level*: the daemon writes the missing count of
    the last ingest frame, so a frame lost in the middle of the window leaves
    ``drops_first`` and ``drops_last`` at 0 and the first/last delta cannot
    see it. Every observed frame after the first has to be complete.
    """
    want = signoff.expected_fps(1)
    clean = proto.FrameHeader(frame_seq=1, flags=proto.FLAG_ARM_GATE, drops=0)
    lossy = proto.FrameHeader(frame_seq=2, flags=proto.FLAG_ARM_GATE, drops=7)
    agg = signoff.Aggregate()

    for i in range(60):
        agg.observe(lossy if i == 30 else clean, True, i / want)

    assert agg.drops_delta == 0, "the level is back to 0 at the end of the window"
    result = signoff.evaluate(1, agg, _ack())
    assert not result.ok
    assert any("drops" in f for f in result.failures), result.failures
    assert result.as_dict()["drops_frames"] == 1


def test_inherited_drops_level_on_the_first_frame_is_tolerated() -> None:
    """The first record may still carry the previous partial frame's count."""
    want = signoff.expected_fps(1)
    agg = signoff.Aggregate()
    hdr = proto.FrameHeader(frame_seq=1, flags=proto.FLAG_ARM_GATE, drops=9)

    for i in range(30):
        agg.observe(hdr if i == 0 else
                    proto.FrameHeader(frame_seq=i + 2,
                                      flags=proto.FLAG_ARM_GATE, drops=0),
                    True, i / want)

    assert signoff.evaluate(1, agg, _ack()).ok


def test_json_audit_is_written_with_provenance(tmp_path) -> None:
    result = signoff.evaluate(1, _agg(), _ack())
    out = tmp_path / "audit.json"
    args = signoff._parse_args(["--json", str(out)])
    signoff._write_json(out, args, [result])
    payload = json.loads(out.read_text(encoding="utf-8"))
    assert payload["provenance"]["git_head"]
    assert payload["provenance"]["host"]
    assert payload["provenance"]["all_ok"] is True
    assert payload["results"][0]["n_pw"] == 1
