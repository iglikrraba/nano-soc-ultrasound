"""Replay-tool tests: angle selection, chirp synthesis, pacing and control."""

from __future__ import annotations

import socket
import threading

import numpy as np
import pytest

from host import display as proto
from host import probe, replay


def test_select_angles_ignores_focused_transmits():
    # 4 focused transmits at 0 deg, then the plane-wave block.
    polar = np.zeros(8, dtype=np.float64)
    polar[4:] = np.radians([0.0, 1.8, -1.8, 3.6])
    focus = np.zeros(8, dtype=np.float64)
    focus[:4] = 0.02                     # focused transmits
    plane = np.abs(focus) < 1e-9         # the mask CarotidCycle builds
    idx = replay.select_angles(polar, 1, plane)
    assert idx == [4]                    # the plane-wave 0, not index 0
    idx = replay.select_angles(polar, 3, plane)
    # Targets -8/0/+8: the nearest available are -1.8, 0 and +3.6.
    assert idx == [6, 4, 7]


def test_select_angles_respects_the_steering_limit():
    polar = np.radians([0.0, 10.0, 25.0])
    ok = replay.select_angles(polar, 1)
    assert ok == [0]
    # A single target 25 deg out is still selected (nearest), but a target set
    # that needs three distinct in-limit angles raises.
    with pytest.raises(ValueError):
        replay.select_angles(np.radians([25.0, 26.0, 27.0]), 3)


def test_chirp_shape_and_dtype():
    rf = replay.chirp_frame()
    assert rf.shape == (1, probe.N_AX, probe.N_EL)
    assert rf.dtype == np.int16
    assert np.abs(rf).max() > 1000


def test_carotid_cycle_reads_the_right_angles():
    path = replay.find_carotid()
    cyc = replay.CarotidCycle(path, n_pw=3, cycle=1)
    assert cyc.frames.shape == (1, 3, probe.N_AX, probe.N_EL)
    assert len(cyc.angles_deg) == 3
    assert cyc.angles_deg[0] < 0 < cyc.angles_deg[-1]
    # Cycling wraps without re-reading the file.
    assert np.array_equal(cyc.frame(0), cyc.frame(3))


def test_carotid_t0_alignment_is_the_default():
    """Each angle is re-referenced to the fabric's delay model by default.

    The record is leading-edge referenced, so ``t0_delays`` carry a per-angle
    constant (-0.64 us at 0 deg, -3.18 us at 16.2 deg). Compounding five angles
    without removing it shifts each angle in depth by up to 2.5 mm; the live
    measurement is in docs/BENCH_LOG.md. ``align_t0=False`` must still be
    byte-identical to the old data path, which is what ``--no-align-t0``
    exposes.
    """
    path = replay.find_carotid()
    aligned = replay.CarotidCycle(path, 5, 1)
    assert aligned.align_t0 is True
    shifts = aligned.shift_samples
    assert len(shifts) == 5
    # Target order is -16.2, -7.2, 0, +7.2, +16.2 degrees.
    assert shifts[2] < 0 < shifts[0]
    assert abs(shifts[0]) > abs(shifts[1]) > 0
    assert shifts[0] == pytest.approx(88, abs=2)
    assert shifts[4] == pytest.approx(88, abs=2)
    assert shifts[1] == pytest.approx(shifts[3], abs=2)

    plain = replay.CarotidCycle(path, 5, 1, align_t0=False)
    assert plain.shift_samples == [0, 0, 0, 0, 0]

    # The aligned frame is a pure reslice of the plain frame, per angle.
    for j, n in enumerate(shifts):
        if n >= 0:
            assert np.array_equal(aligned.frames[0, j, :probe.N_AX - n],
                                  plain.frames[0, j, n:])
        else:
            assert np.array_equal(aligned.frames[0, j, -n:],
                                  plain.frames[0, j, :probe.N_AX + n])
            assert not aligned.frames[0, j, :-n].any()   # zero pad at the front


def test_align_t0_cli_default_and_opt_out():
    on = replay.parse_args(["--source", "carotid"])
    assert on.align_t0 is True
    off = replay.parse_args(["--source", "carotid", "--no-align-t0"])
    assert off.align_t0 is False


def test_build_source_carries_the_alignment():
    from host import check_ref

    plain = check_ref.build_source("carotid", 3, align_t0=False)
    aligned = check_ref.build_source("carotid", 3)
    assert "t0-aligned" in aligned.description
    assert "t0-aligned" not in plain.description
    assert not np.array_equal(plain.samples, aligned.samples)
    assert aligned.samples.shape == plain.samples.shape


def test_carotid_cycle_dataset_matches_the_streamed_samples():
    path = replay.find_carotid()
    cyc = replay.CarotidCycle(path, 3, 2)
    ds = cyc.dataset(1)
    assert ds.samples.shape == (3, probe.N_AX, probe.N_EL)
    assert np.array_equal(ds.samples, cyc.frame(1))
    assert not np.any(ds.t0_delays) and not np.any(ds.initial_times)
    assert ds.fs == pytest.approx(cyc.fs) and ds.n_el == probe.N_EL


def test_stream_source_paces_and_numbers_frames():
    rx = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    rx.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4 << 20)
    rx.bind(("127.0.0.1", 0))
    rx.settimeout(2.0)
    host, port = rx.getsockname()
    pkt_count = probe.packets_per_angle(probe.N_AX, probe.N_EL)

    rf = np.zeros((1, probe.N_AX, probe.N_EL), dtype=np.int16)
    st = replay.stream_source(rf, 1, host, port, seq0=5, frames_out=1,
                              loop=False, angle_ms=1.0, report_every=0)
    assert st["frames"] == 1
    assert pkt_count == 319

    try:
        hdrs = []
        for _ in range(3):
            dg, _addr = rx.recvfrom(2048)
            hdrs.append(probe.RfPktHdr.unpack_header(dg))
        assert hdrs[0].frame_seq == 5 and hdrs[0].angle == 0
        assert [h.pkt_index for h in hdrs] == [0, 1, 2]
        assert hdrs[0].pkt_count == pkt_count

        # Drain whatever the kernel kept, then a second burst must start at its
        # own seq0: the pacer rebases so seq 6 does not wait 6 frame periods.
        rx.setblocking(False)
        while True:
            try:
                rx.recvfrom(2048)
            except BlockingIOError:
                break
        rx.setblocking(True)

        replay.stream_source(rf, 1, host, port, seq0=6, frames_out=1,
                             loop=False, angle_ms=1.0, report_every=0)
        dg, _addr = rx.recvfrom(2048)
        assert probe.RfPktHdr.unpack_header(dg).frame_seq == 6
    finally:
        rx.close()


class _AckServer(threading.Thread):
    def __init__(self, flags):
        super().__init__(daemon=True)
        self.flags = flags
        self.srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.srv.bind(("127.0.0.1", 0))
        self.srv.listen(1)
        self.port = self.srv.getsockname()[1]
        self.ctrl = None

    def run(self):
        conn, _ = self.srv.accept()
        try:
            buf = b""
            while len(buf) < proto.CTRL_LEN:
                part = conn.recv(proto.CTRL_LEN - len(buf))
                if not part:
                    return
                buf += part
            self.ctrl = proto.ControlPacket.from_bytes(buf)
            ack = proto.ControlPacket(type=proto.CTRL_ACK, seq=self.ctrl.seq,
                                      n_pw=self.ctrl.n_pw, flags=self.flags)
            conn.sendall(ack.to_bytes())
        finally:
            conn.close()
            self.srv.close()

    def join_or_fail(self):
        self.join(timeout=2.0)


def test_send_control_ok_and_rejected():
    srv = _AckServer(proto.ACK_OK)
    srv.start()
    ack = replay.send_control("127.0.0.1", srv.port, n_pw=3,
                             angles_deg=[-7.2, 0.0, 7.2], gain_shift=4,
                             roi=(112, 143, 320, 620))
    srv.join_or_fail()
    assert ack.ack_ok
    assert srv.ctrl is not None
    assert srv.ctrl.n_pw == 3 and srv.ctrl.gain_shift == 4
    assert srv.ctrl.roi_z0 == 320
    # Q2.21: 7.2 deg = 0.12566 rad -> 263535 LSB.
    assert srv.ctrl.theta_q21[2] == pytest.approx(round(np.radians(7.2) * (1 << 21)))

    srv = _AckServer(proto.ACK_BAD_FIELD)
    srv.start()
    with pytest.raises(RuntimeError):
        replay.send_control("127.0.0.1", srv.port, n_pw=1, angles_deg=[0.0],
                            gain_shift=0, roi=(112, 143, 320, 620))
    srv.join_or_fail()
