"""check_ref: parity scoring, the control packet, and the capture protocol.

The board is not involved. A loopback daemon serves real 196,704-byte display
records, so the parts that can be wrong on this side of the wire - the ACK
handshake, the freshness gate, the transpose and the LSB statistics - are
covered without hardware. ``--offline`` additionally runs the actual integer
model once, to prove the scoring path sees a (768, 256) image.
"""

from __future__ import annotations

import socket
import threading
import time

import numpy as np
import pytest

from host import check_ref
from host import display as proto


def _record(seq: int, *, stale: bool = False, fill: int = 0,
            arm_gate: bool = False,
            missed: int = 0, drops: int = 0) -> proto.FrameRecord:
    pix = bytes([fill]) * proto.PIX_BYTES
    flags = 0
    if stale:
        flags |= proto.FLAG_STALE_RF
    if arm_gate:
        flags |= proto.FLAG_ARM_GATE
    if drops:
        flags |= proto.FLAG_FRAME_INCOMPLETE
    hdr = proto.FrameHeader(
        frame_seq=seq, n_pw=1, angle_mask=1, peak_env=1234,
        payload_crc32=proto.crc32_ieee(pix), scan_us=1000, flags=flags,
        frames_missed=missed, drops=drops,
    )
    return proto.FrameRecord(hdr, pix)


class FakeDisplay(threading.Thread):
    """Accept one client, ACK its control, stream records, then close."""

    def __init__(self, records, *, ack: bool = True,
                 linger: float = 0.0, ack_flags: int | None = None) -> None:
        super().__init__(daemon=True)
        self.records = records
        self.ack = ack
        self.linger = linger
        self.ack_flags = ack_flags
        self.srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.srv.bind(("127.0.0.1", 0))
        self.srv.listen(1)
        self.port = self.srv.getsockname()[1]
        self.ctrl = b""

    def run(self) -> None:
        conn, _ = self.srv.accept()
        try:
            conn.settimeout(2.0)
            while len(self.ctrl) < proto.CTRL_LEN:
                part = conn.recv(proto.CTRL_LEN - len(self.ctrl))
                if not part:
                    return
                self.ctrl += part
            ctrl = proto.ControlPacket.from_bytes(self.ctrl)
            if self.ack:
                ack = proto.ControlPacket(seq=ctrl.seq, type=proto.CTRL_ACK,
                                          flags=(proto.ACK_OK
                                                 if self.ack_flags is None
                                                 else self.ack_flags))
                conn.sendall(ack.to_bytes())
            for rec in self.records:
                conn.sendall(rec.to_bytes())
                time.sleep(0.01)
            if self.linger:
                time.sleep(self.linger)
        except OSError:
            pass
        finally:
            try:
                conn.close()
            except OSError:
                pass
            self.srv.close()


@pytest.fixture
def udp_sink():
    """A bound UDP socket so the sender never sees ICMP port-unreachable."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("127.0.0.1", 0))
    yield s.getsockname()[1]
    s.close()


def test_compare_counts_lsb_errors():
    a = np.array([[0, 10], [20, 30]], np.uint8)
    st = check_ref.compare(a, a)
    assert st["max_abs_lsb"] == 0
    assert st["mean_abs_lsb"] == 0.0
    assert st["psnr_db"] == float("inf")
    assert st["exact_fraction"] == 1.0

    b = a.copy()
    b[0, 1] = 13
    st = check_ref.compare(a, b)
    assert st["max_abs_lsb"] == 3
    assert st["mean_abs_lsb"] == pytest.approx(0.75)
    assert st["rmse_lsb"] == pytest.approx(1.5)
    assert st["exact_fraction"] == 0.75
    assert 20 < st["psnr_db"] < 50


def test_compare_rejects_shape_mismatch():
    with pytest.raises(ValueError):
        check_ref.compare(np.zeros((2, 2), np.uint8),
                          np.zeros((2, 3), np.uint8))


def test_control_carries_the_steered_angle_table():
    src = check_ref.build_source("chirp", 1)
    ctrl = check_ref.control(src, (112, 143, 320, 620))
    assert ctrl.n_pw == 1 and ctrl.theta_q21[0] == 0
    assert ctrl.gain_shift == 0 and ctrl.debug_x2 == 0
    assert ctrl.log_ref_peak == 0
    assert ctrl.roi_z0 == 320

    src3 = check_ref.RFSource(
        ds=src.ds, samples=np.repeat(src.samples, 3, axis=0),
        angles_deg=[-7.2, 0.0, 7.2], description="synthetic 3-angle")
    ctrl = check_ref.control(src3, (112, 143, 320, 620))
    assert ctrl.n_pw == 3
    assert ctrl.theta_q21[:3] == tuple(check_ref.deg_to_q21(a)
                                       for a in (-7.2, 0.0, 7.2))
    assert ctrl.theta_q21[3:] == (0, 0)


def test_control_sends_the_windows_for_the_stream_geometry():
    """The ROI packet moves the wall windows, not just the outer rectangle."""
    src = check_ref.build_source("chirp", 1)
    aligned = check_ref.control(src, (112, 143, 320, 620), align_t0=True)
    legacy = check_ref.control(src, (112, 143, 320, 620), align_t0=False)
    assert aligned.roi_z0 == 320 and aligned.roi_z1 == 620   # explicit ROI wins
    assert aligned.roi_ant0 == 135 and aligned.roi_post1 == 255
    assert legacy.roi_ant0 == 143 and legacy.roi_post1 == 235

def test_check_ref_align_t0_is_the_default():
    on = check_ref.parse_args(["--source", "carotid"])
    off = check_ref.parse_args(["--source", "carotid", "--no-align-t0"])
    assert on.align_t0 is True and off.align_t0 is False
    assert on.roi is None
    assert check_ref.ROI_DEFAULT == (120, 151, 135, 295)
    assert check_ref.ROI_LEGACY == (120, 151, 143, 280)


def test_capture_returns_a_fresh_frame(udp_sink):
    src = check_ref.build_source("chirp", 1)
    records = [_record(i) for i in range(1, 9)] + [_record(9, stale=True)]
    daemon = FakeDisplay(records)
    daemon.start()
    ctrl = check_ref.control(src, (112, 143, 320, 620))
    rec, seen, fps = check_ref.capture("127.0.0.1", daemon.port, ctrl, src,
                                       min_frames=3, timeout=5.0,
                                       expect_npw=1, rf_port=udp_sink)
    daemon.join(timeout=2)
    assert not rec.header.stale_rf
    assert rec.crc_ok
    assert seen >= 3
    assert fps > 0
    assert len(daemon.ctrl) == proto.CTRL_LEN
    got = proto.ControlPacket.from_bytes(daemon.ctrl)
    assert got.type == proto.CTRL_SET and got.n_pw == 1


def test_capture_refuses_a_stream_that_never_goes_fresh(udp_sink):
    src = check_ref.build_source("chirp", 1)
    daemon = FakeDisplay([_record(i, stale=True) for i in range(1, 5)],
                         linger=2.0)
    daemon.start()
    ctrl = check_ref.control(src, (112, 143, 320, 620))
    with pytest.raises(TimeoutError):
        check_ref.capture("127.0.0.1", daemon.port, ctrl, src,
                          min_frames=2, timeout=1.5, rf_port=udp_sink)
    daemon.join(timeout=2)


def test_gated_scoring_requires_live_peak_env():
    """No silent model-peak fallback when the daemon says the gate is on."""
    ok = proto.FrameHeader(
        peak_env=4096,
        flags=proto.FLAG_ARM_GATE | proto.FLAG_TELEMETRY_VALID)
    assert check_ref.telemetry_peak_error(ok) is None

    no_telem = proto.FrameHeader(
        peak_env=4096, flags=proto.FLAG_ARM_GATE)
    assert "TELEMETRY_VALID" in check_ref.telemetry_peak_error(no_telem)

    zero_peak = proto.FrameHeader(
        peak_env=0,
        flags=proto.FLAG_ARM_GATE | proto.FLAG_TELEMETRY_VALID)
    assert "peak_env = 0" in check_ref.telemetry_peak_error(zero_peak)

    # Ungated legacy streams keep the old behaviour: the model may derive
    # its own reference.
    legacy = proto.FrameHeader(peak_env=0, flags=0)
    assert check_ref.telemetry_peak_error(legacy) is None


def test_offline_scores_the_model_against_itself():
    """The real integer model, transposed to the wire layout, 0 LSB."""
    src = check_ref.build_source("chirp", 1)
    model, res = check_ref.model_display(src, 0)
    assert model.shape == (proto.HEIGHT, proto.WIDTH)
    assert model.dtype == np.uint8
    st = check_ref.compare(model, model)
    assert st["max_abs_lsb"] == 0
    # The chirp is a static 0 degree frame: the model must produce an image,
    # not a constant. This is the "did the transpose multiply by zero" guard.
    assert model.std() > 1.0
    assert res.display.shape == (proto.WIDTH, proto.HEIGHT)


def test_offline_cli_runs(capsys):
    rc = check_ref.main(["--offline", "--source", "chirp", "--n-pw", "1"])
    out = capsys.readouterr().out
    assert rc == 0
    assert "model vs itself" in out


def test_compare_rejects_a_vacuous_all_zero_pair():
    """Two constant images match in every LSB statistic without proving anything."""
    zeros = np.zeros((8, 8), np.uint8)
    with pytest.raises(ValueError, match="vacuous"):
        check_ref.compare(zeros, zeros)
    with pytest.raises(ValueError, match="vacuous"):
        check_ref.compare(np.full((8, 8), 7, np.uint8), zeros)
