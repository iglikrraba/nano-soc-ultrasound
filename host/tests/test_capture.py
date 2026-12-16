"""capture: the freshness/integrity gates and the archived B-mode PNG.

The suite itself is exercised live against the board; here the same code path
runs against a loopback daemon so a regression in the STALE_RF gate fails in
CI instead of at the bench.
"""

from __future__ import annotations

import pathlib
import socket

import numpy as np
import pytest

from host import capture as cap
from host import display as proto
from host.tests.test_check_ref import FakeDisplay, _record


def _result(fresh, stale, post_stop=(), gated=False):
    return {"fresh": fresh, "stale": stale, "post_stop": list(post_stop),
            "gated": gated, "fps": 58.0}


def test_validate_accepts_a_clean_capture():
    fresh = [_record(i) for i in range(1, 5)]
    stale = _record(5, stale=True)
    ok, st = cap.validate(_result(fresh, stale), 1)
    assert ok
    assert st["stale_when_idle"] is True
    assert st["crc_bad"] == 0
    assert st["drops"] == 0


def test_validate_rejects_a_capture_that_never_went_stale():
    fresh = [_record(i) for i in range(1, 5)]
    ok, st = cap.validate(_result(fresh, None), 1)
    assert not ok
    assert st["stale_when_idle"] is False


def test_validate_accepts_a_gated_capture_that_goes_quiet():
    """ADR-0004: with the arm gate on, a stopped sender exports nothing."""
    fresh = [_record(i, arm_gate=True) for i in range(1, 5)]
    ok, st = cap.validate({"fresh": fresh, "stale": None, "post_stop": [],
                           "gated": True, "fps": 58.0}, 1)
    assert ok and st["arm_gate"] is True
    assert st["stale_when_idle"] is False and st["post_stop"] == 0


def test_validate_allows_the_gated_in_flight_frames_after_stop():
    """The frames the fabric had already armed still complete (sign-off 3/2/2).

    They are fresh records, not stale ones: the gate proves it by keeping the
    post-stop count bounded instead of requiring immediate silence.
    """
    fresh = [_record(i, arm_gate=True) for i in range(1, 5)]
    post = [_record(i, arm_gate=True) for i in range(5, 8)]
    ok, st = cap.validate({"fresh": fresh, "stale": None, "post_stop": post,
                           "gated": True, "fps": 58.0}, 1)
    assert ok and st["post_stop"] == 3 and st["post_stop_stale"] == 0


def test_validate_rejects_excess_gated_post_stop_frames():
    """A gated daemon that keeps exporting after the stop is the C3 breach."""
    fresh = [_record(i, arm_gate=True) for i in range(1, 5)]
    post = [_record(i, arm_gate=True) for i in range(5, 9)]
    ok, st = cap.validate({"fresh": fresh, "stale": None, "post_stop": post,
                           "gated": True, "fps": 58.0}, 1)
    assert not ok and st["post_stop"] == 4


def test_validate_rejects_a_stale_gated_post_stop_frame():
    fresh = [_record(i, arm_gate=True) for i in range(1, 5)]
    post = [_record(5, arm_gate=True, stale=True)]
    ok, st = cap.validate({"fresh": fresh, "stale": None, "post_stop": post,
                           "gated": True, "fps": 58.0}, 1)
    assert not ok and st["post_stop_stale"] == 1


def test_validate_rejects_a_gated_shape_without_the_flag():
    fresh = [_record(1)]
    ok, _ = cap.validate({"fresh": fresh, "stale": None, "post_stop": [],
                          "gated": False, "fps": 58.0}, 1)
    assert not ok        # legacy daemon must still expose a stale frame


def test_validate_rejects_a_stale_frame_inside_the_stream():
    fresh = [_record(1), _record(2, stale=True)]
    ok, _ = cap.validate(_result(fresh, _record(3, stale=True)), 1)
    assert not ok


def _capture_main(daemon, udp_sink, frames="4"):
    return cap.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                     "--rf-port", str(udp_sink), "--source", "chirp",
                     "--n-pw", "1", "--frames", frames,
                     "--idle-timeout", "1.0"])


def test_validate_counts_the_stale_records_the_collector_skipped():
    """`_collect` never puts a STALE_RF record in `fresh`, so the per-record
    count in validate() alone is a tautology: the collector has to report
    what it skipped."""
    fresh = [_record(i, arm_gate=True) for i in (1, 3, 4, 5)]
    ok, st = cap.validate({"fresh": fresh, "stale": None, "post_stop": [],
                           "gated": True, "fps": 55.0, "stale_during": 1}, 1)
    assert not ok
    assert st["stale_during_stream"] == 1


def test_capture_fails_on_a_stale_frame_inside_the_stream(udp_sink, capsys):
    """A STALE_RF record between two fresh ones is a C3 breach, not warm-up.

    The collector used to skip every stale record, so `stale: during stream
    0 ... PASS` was printed for a run that had exported a frame of old DDR.
    """
    records = [_record(1, arm_gate=True), _record(2, arm_gate=True, stale=True)]
    records += [_record(i, arm_gate=True) for i in (3, 4, 5)]
    daemon = FakeDisplay(records)
    daemon.start()
    rc = _capture_main(daemon, udp_sink)
    daemon.join(timeout=2)
    out = capsys.readouterr().out
    assert rc == 1, out
    assert "during stream 1" in out


def test_capture_fails_on_a_stale_frame_under_the_gate_before_the_first_fresh_one(
        udp_sink, capsys):
    """Gated: no frame may run without an ARM, so even a leading STALE_RF
    record (which a legacy daemon exports while it re-arms) is a breach."""
    records = [_record(1, arm_gate=True, stale=True)]
    records += [_record(i, arm_gate=True) for i in (2, 3, 4, 5)]
    daemon = FakeDisplay(records, ack_flags=proto.ACK_OK | proto.ACK_ARM_GATE)
    daemon.start()
    rc = _capture_main(daemon, udp_sink)
    daemon.join(timeout=2)
    out = capsys.readouterr().out
    assert rc == 1, out
    assert "during stream 1" in out


def test_capture_still_tolerates_leading_stale_frames_from_a_legacy_daemon(
        udp_sink, capsys):
    """Legacy daemon: it re-arms on FRAME_DONE, so stale records *before* the
    new RF arrives are warm-up; the one after the sender stops is still the
    required proof that the stream went quiet."""
    records = [_record(1, stale=True)]
    records += [_record(i) for i in (2, 3, 4, 5)]
    records += [_record(6, stale=True)]
    daemon = FakeDisplay(records)               # ACK without ARM_GATE
    daemon.start()
    rc = _capture_main(daemon, udp_sink)
    daemon.join(timeout=2)
    out = capsys.readouterr().out
    assert rc == 0, out
    assert "during stream 0" in out and "when idle True" in out


def test_capture_fails_on_ingest_drops_inside_the_stream(udp_sink, capsys):
    """`drops` is the level of the last ingest frame, so a frame lost in the
    middle of the run leaves the last (scored) frame at drops == 0."""
    records = [_record(1, arm_gate=True), _record(2, arm_gate=True, drops=5)]
    records += [_record(i, arm_gate=True) for i in (3, 4, 5)]
    daemon = FakeDisplay(records)
    daemon.start()
    rc = _capture_main(daemon, udp_sink)
    daemon.join(timeout=2)
    out = capsys.readouterr().out
    assert rc == 1, out
    assert "1 frame(s) with drops in stream" in out


def test_validate_reports_frames_with_drops_after_the_first():
    fresh = [_record(1), _record(2, drops=3), _record(3, drops=3), _record(4)]
    ok, st = cap.validate(_result(fresh, _record(5, stale=True)), 1)
    assert not ok
    assert st["drops_frames"] == 2


def test_validate_uses_the_frames_missed_delta_not_the_boot_total():
    """A counter inherited from an earlier run is not this capture's loss."""
    fresh = [_record(i, missed=123) for i in range(1, 5)]
    ok, st = cap.validate(_result(fresh, _record(5, stale=True)), 1)
    assert ok, st
    assert st["frames_missed"] == 0
    assert st["frames_missed_total"] == 123

    fresh = [_record(1, missed=7), _record(2, missed=7),
             _record(3, missed=9), _record(4, missed=9)]
    ok, st = cap.validate(_result(fresh, _record(5, stale=True)), 1)
    assert not ok
    assert st["frames_missed"] == 2


def test_vs_ref_panel_is_gated_by_max_lsb():
    diff = {"max_abs_lsb": 0}
    assert cap.ref_within_bound(diff, 0)
    assert not cap.ref_within_bound({"max_abs_lsb": 1}, 0)
    args = cap.parse_args([])
    assert args.max_lsb >= 0
    # The default must be the sign-off number, not a silently loose bound.
    assert args.max_lsb == 0


def test_validate_rejects_the_wrong_n_pw():
    ok, st = cap.validate(_result([_record(1)], _record(2, stale=True)), 3)
    assert not ok and st["n_pw"] == 1


def test_save_bmode_writes_a_png(tmp_path):
    path = tmp_path / "b.png"
    cap.save_bmode(_record(4), str(path))
    blob = pathlib.Path(path).read_bytes()
    assert blob.startswith(b"\x89PNG\r\n\x1a\n")
    assert len(blob) > 5000


def test_capture_paces_at_the_silicon_angle_slot():
    """`capture --suite` must use the measured A4 slot, not the compute floor.

    RfSender is what `_collect()` constructs for every suite run. Its default
    has to be probe.silicon_angle_period_ns(n_pw); the old 15.73 ms
    ANGLE_PERIOD_NS and the 17.2 ms ceiling both send faster than the fabric
    can consume, which is exactly the C3 torn/stale-bank failure ADR-0004
    exists to prevent.
    """
    from host import check_ref, probe

    base = check_ref.build_source("chirp", 1)
    for n_pw, want_ns in ((1, 18_000_000), (3, 18_000_000),
                          (5, 19_000_000)):
        src = check_ref.RFSource(
            ds=base.ds, samples=np.repeat(base.samples, n_pw, axis=0),
            angles_deg=[0.0] * n_pw, description="pacing")
        sender = check_ref.RfSender("127.0.0.1", 9, src)
        assert sender.angle_ms * 1e6 == want_ns
        assert want_ns == probe.silicon_angle_period_ns(n_pw)
        assert want_ns != probe.ANGLE_PERIOD_NS


def test_align_t0_is_the_default_and_roi_follows_it():
    """`--align-t0` on by default; `--no-align-t0` restores the legacy ROI."""
    on = cap.parse_args([])
    off = cap.parse_args(["--no-align-t0"])
    assert on.align_t0 is True and off.align_t0 is False
    assert on.roi is None
    assert cap.ROI_DEFAULT == (120, 151, 135, 295)
    assert cap.ROI_LEGACY == (120, 151, 143, 280)

    aligned = proto.windows_for(True)
    legacy = proto.windows_for(False)
    assert aligned["roi_ant0"] == 135 and aligned["roi_post1"] == 255
    assert legacy["roi_ant0"] == 143 and legacy["roi_post1"] == 235
    # The dataclass defaults must be the aligned set, i.e. what Core 1 ships.
    packet = proto.ControlPacket()
    assert packet.roi_z0 == 135 and packet.roi_z1 == 295
    assert packet.roi_post1 == aligned["roi_post1"]


@pytest.fixture
def udp_sink():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("127.0.0.1", 0))
    yield s.getsockname()[1]
    s.close()


def test_single_capture_end_to_end(tmp_path, udp_sink, capsys):
    records = ([_record(i, fill=i) for i in range(1, 5)]
               + [_record(5, stale=True)])
    daemon = FakeDisplay(records)
    daemon.start()
    out = tmp_path / "live.png"
    rc = cap.main(["--host", "127.0.0.1", "--port", str(daemon.port),
                   "--rf-port", str(udp_sink), "--source", "chirp",
                   "--n-pw", "1", "--frames", "3", "--out", str(out),
                   "--idle-timeout", "2.0"])
    daemon.join(timeout=2)
    text = capsys.readouterr().out
    assert rc == 0, text
    assert "stale: during stream 0, when idle True" in text
    assert out.read_bytes().startswith(b"\x89PNG\r\n\x1a\n")


def test_validate_rejects_a_capture_with_frames_missed():
    """Core 1 dropped a frame: the image is still valid, the run is not."""
    fresh = [_record(i) for i in range(1, 5)]
    fresh[-1].header.frames_missed = 2
    ok, st = cap.validate(_result(fresh, _record(6, stale=True)), 1)
    assert not ok
    assert st["frames_missed"] == 2
