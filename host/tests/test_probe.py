"""Probe-emulator tests: wire format, pacing, reassembly, loopback parity.

The wire format is a contract between this emulator and the HPS receiver, so the
header tests are exact (offsets, little-endian, 32 B, 1,472 B payload). The
reassembly tests are coverage-based on purpose: a lost datagram must be *reported*
with its byte range, not silently zero-filled or trusted to a sequence number.

The loopback test is the end-to-end claim: a quantised 5-angle PICMUS frame goes
through 127.0.0.1, comes back bit-identical, and beams to the same image as the
in-memory array.
"""

from __future__ import annotations

import math
import socket
import struct
import sys
import threading
import time
from pathlib import Path

import numpy as np
import pytest

from host import probe
from host import ref_fixed as fx
from host import ref_fp64 as fp
from host.dataset import open_zea

PICMUS_PATH = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")
needs_picmus = pytest.mark.skipif(
    not PICMUS_PATH.exists(), reason="PICMUS rf file not present (see host/README.md)")

N_AX = 1792                       # fabric slice of the carotid/PICMUS record
N_EL = 128
ANGLE_BYTES = N_AX * N_EL * 2     # 458,752 B, the number in the datapath doc
DATAGRAMS_PER_ANGLE = 312         # ceil(458,752 / 1,472)


def synthetic_angle(seed: int = 20261118, n_ax: int = N_AX, n_el: int = N_EL) -> np.ndarray:
    """Sample-major int16 RF with the full code range."""
    return np.random.default_rng(seed).integers(
        -32768, 32768, (n_ax, n_el), dtype=np.int16)


def header(**kw) -> probe.PacketHeader:
    base = dict(frame_id=0, angle_index=0, n_angles=1, byte_offset=0,
                payload_bytes=1472, n_el=N_EL, n_ax=N_AX,
                cos_q21=1 << 21, sin_q21=0)
    base.update(kw)
    return probe.PacketHeader(**base)


def picmus_angles(ds) -> dict[str, list[int]]:
    """The stored angles nearest 0, ±8 and ±16 degrees, as the parity tests use."""
    def near(deg: float) -> int:
        return int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))
    return {
        "1": [near(0.0)],
        "3": [near(-8.0), near(0.0), near(8.0)],
        "5": [near(-16.0), near(-8.0), near(0.0), near(8.0), near(16.0)],
    }


# ------------------------------------------------------------------ wire format
def test_header_is_32_bytes_and_little_endian() -> None:
    h = header(frame_id=0x01020304, angle_index=2, n_angles=5)
    raw = h.pack()
    assert len(raw) == probe.HEADER_BYTES == 32
    assert raw[0:2] == b"PR"                       # 0x5250, little-endian
    assert raw[2] == probe.VERSION and raw[3] == 32
    assert raw[4:8] == b"\x04\x03\x02\x01"         # frame_id, little-endian
    assert struct.unpack_from("<H", raw, 12)[0] == 1472
    assert struct.unpack_from("<H", raw, 14)[0] == N_EL
    assert struct.unpack_from("<H", raw, 16)[0] == N_AX
    assert struct.unpack_from("<H", raw, 18)[0] == 128          # slab_rows
    assert raw[20] == 2 and raw[21] == 5                       # angle, N_pw
    assert struct.unpack_from("<i", raw, 24)[0] == 1 << 21     # cos Q2.21
    assert struct.unpack_from("<i", raw, 28)[0] == 0           # sin Q2.21


@pytest.mark.parametrize("h", [
    header(),
    header(frame_id=0xFFFFFFFF, angle_index=254, n_angles=255, byte_offset=0,
           payload_bytes=1, n_el=0xFFFF, n_ax=1, slab_rows=0xFFFF,
           cos_q21=-(1 << 21), sin_q21=1 << 21, flags=probe.FLAG_LAST),
    header(byte_offset=310 * 1472, payload_bytes=960, flags=probe.FLAG_LAST),
    header(n_ax=1, n_el=1, byte_offset=0, payload_bytes=2),
])
def test_header_roundtrips_through_a_datagram(h: probe.PacketHeader) -> None:
    assert probe.PacketHeader.unpack_header(h.pack()) == h
    dg = probe.datagram(h, bytes(h.payload_bytes))
    assert len(dg) == probe.HEADER_BYTES + h.payload_bytes
    assert probe.PacketHeader.unpack(dg) == h


def test_row_and_slab_offsets_are_derived_from_the_byte_offset() -> None:
    # 1,472 B is 5.75 rows, so a chunk starts mid-row: the derived fields must say so.
    h = header(byte_offset=1472, payload_bytes=960)
    assert h.row_bytes == 256 and h.total_bytes == ANGLE_BYTES
    assert (h.sample_offset, h.byte_in_row, h.n_samples) == (5, 192, 5)
    assert h.slab_index == 0
    # A full-MTU chunk from a row boundary spans 6 rows (5.75 rounded up).
    assert header(byte_offset=0).n_samples == 6
    # Slab boundaries: row 127 is in slab 0, row 128 opens slab 1.
    assert header(byte_offset=127 * 256, payload_bytes=256).slab_index == 0
    assert header(byte_offset=128 * 256, payload_bytes=256).slab_index == 1


def test_q21_coefficients_match_the_fabric_csr_programming() -> None:
    for deg in np.linspace(-16.0, 16.0, 75):
        theta = math.radians(float(deg))
        assert probe.angle_coeffs_q21(theta) == fx._angle_q21(theta)
    # A 24-bit coefficient, not Q1.15: 1 LSB is 4.8e-7 rad, not 3e-5.
    assert probe.angle_coeffs_q21(math.radians(16.0))[1] == int(
        round(math.sin(math.radians(16.0)) * (1 << 21)))


def test_unpack_rejects_malformed_datagrams() -> None:
    h = header()
    dg = probe.datagram(h, bytes(h.payload_bytes))

    def patched(offset: int, fmt: str, value) -> bytes:
        b = bytearray(dg)
        struct.pack_into(fmt, b, offset, value)
        return bytes(b)

    with pytest.raises(probe.PacketError, match="magic"):
        probe.PacketHeader.unpack(patched(0, "<H", 0x1234))
    with pytest.raises(probe.PacketError, match="version"):
        probe.PacketHeader.unpack(patched(2, "<B", 2))
    with pytest.raises(probe.PacketError, match="hdr_bytes"):
        probe.PacketHeader.unpack(patched(3, "<B", 40))
    with pytest.raises(probe.PacketError, match="reserved"):
        probe.PacketHeader.unpack(patched(23, "<B", 1))
    with pytest.raises(probe.PacketError, match="declares"):
        probe.PacketHeader.unpack(dg[:-1])
    with pytest.raises(probe.PacketError, match="declares"):
        probe.PacketHeader.unpack(dg + b"\x00")
    with pytest.raises(probe.PacketError, match="header needs"):
        probe.PacketHeader.unpack(dg[:16])
    with pytest.raises(probe.PacketError, match="payload is"):
        probe.datagram(h, bytes(h.payload_bytes - 1))


@pytest.mark.parametrize("kw, match", [
    (dict(payload_bytes=1473), "payload_bytes"),
    (dict(payload_bytes=0), "payload_bytes"),
    (dict(n_angles=0), "n_angles"),
    (dict(angle_index=5, n_angles=5), "angle_index"),
    (dict(n_el=0), "n_el"),
    (dict(n_ax=0), "n_ax"),
    (dict(slab_rows=0), "slab_rows"),
    (dict(byte_offset=ANGLE_BYTES), "runs past"),
    (dict(cos_q21=(1 << 21) + 1), "Q2.21"),
    (dict(sin_q21=(1 << 21) + 1), "Q2.21"),
])
def test_header_rejects_out_of_contract_fields(kw: dict, match: str) -> None:
    with pytest.raises(probe.PacketError, match=match):
        header(**kw)


# -------------------------------------------------------------------- chunking
def test_one_angle_is_312_contiguous_datagrams() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_id=3, angle_index=2, n_angles=5,
                                  theta=math.radians(-8.0))
    assert len(dgrams) == DATAGRAMS_PER_ANGLE == 312
    heads = [probe.PacketHeader.unpack(d) for d in dgrams]
    assert [h.byte_offset for h in heads] == list(range(0, ANGLE_BYTES, 1472))
    assert heads[0].payload_bytes == 1472 and heads[-1].payload_bytes == 960
    assert heads[-1].is_last and not any(h.is_last for h in heads[:-1])
    assert all((h.frame_id, h.angle_index, h.n_angles) == (3, 2, 5) for h in heads)
    assert all(h.total_bytes == ANGLE_BYTES and h.slab_rows == 128 for h in heads)
    assert [h.slab_index for h in heads] == [o // (128 * 256) for o in
                                             range(0, ANGLE_BYTES, 1472)]
    # The payload is the raw sample-major bytes, in order, with nothing added.
    raw = b"".join(d[probe.HEADER_BYTES:] for d in dgrams)
    assert raw == a.tobytes()
    assert struct.unpack_from("<h", raw, 0)[0] == int(a[0, 0])
    assert struct.unpack_from("<h", raw, 2)[0] == int(a[0, 1])
    # Q2.21 round-trips to the steering angle.
    assert heads[0].theta == pytest.approx(math.radians(-8.0), abs=1e-6)
    assert (heads[0].cos_q21, heads[0].sin_q21) == fx._angle_q21(math.radians(-8.0))


def test_chunking_rejects_wrong_dtype_or_shape() -> None:
    a = synthetic_angle()
    with pytest.raises(TypeError, match="int16"):
        probe.make_datagrams(a.astype(np.float32), frame_id=0, angle_index=0,
                             n_angles=1, theta=0.0)
    with pytest.raises(ValueError, match=r"\(n_ax, n_el\)"):
        probe.make_datagrams(a[:, :, None], frame_id=0, angle_index=0,
                             n_angles=1, theta=0.0)
    with pytest.raises(ValueError, match="max_payload"):
        probe.make_datagrams(a, frame_id=0, angle_index=0, n_angles=1,
                             theta=0.0, max_payload=probe.MAX_PAYLOAD_BYTES + 1)
    with pytest.raises(ValueError, match="empty angle"):
        probe.make_datagrams(np.zeros((0, 4), np.int16), frame_id=0,
                             angle_index=0, n_angles=1, theta=0.0)


def _assemble(dgrams: list[bytes]) -> probe.ReceivedAngle:
    asm = probe.AngleAssembler()
    for d in dgrams:
        asm.add(probe.PacketHeader.unpack(d), d[probe.HEADER_BYTES:])
    return asm.result()


def test_datagrams_reassemble_out_of_order() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_id=9, angle_index=1, n_angles=3,
                                  theta=0.1)
    got = _assemble(list(reversed(dgrams)))
    assert got.complete and not got.missing
    assert got.out_of_order == len(dgrams) - 1       # only the first is "in order"
    assert got.datagrams == len(dgrams) and got.duplicates == 0
    assert np.array_equal(got.samples, a)
    assert got.theta == pytest.approx(0.1, abs=1e-6)


def test_a_missing_datagram_is_reported_as_a_byte_gap() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_id=9, angle_index=1, n_angles=5,
                                  theta=0.0)
    del dgrams[100]
    got = _assemble(dgrams)
    assert not got.complete
    assert got.missing == [(100 * 1472, 1472)]
    assert got.bytes_missing == 1472
    with pytest.raises(probe.IncompleteTransfer, match="1472 B missing"):
        got.require_complete()
    # The gap is the only difference: every other byte is still there.
    assert np.array_equal(got.samples[:100 * 1472 // 256], a[:100 * 1472 // 256])


def test_a_missing_final_datagram_is_caught_by_coverage_not_by_the_last_flag() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_id=9, angle_index=1, n_angles=5,
                                  theta=0.0)
    del dgrams[-1]
    got = _assemble(dgrams)
    assert got.missing == [(311 * 1472, 960)]
    with pytest.raises(probe.IncompleteTransfer):
        got.require_complete()


def test_duplicate_datagrams_are_counted_and_harmless() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_id=2, angle_index=0, n_angles=1,
                                  theta=0.0)
    dgrams.insert(50, dgrams[49])
    got = _assemble(dgrams)
    assert got.complete and np.array_equal(got.samples, a)
    assert got.duplicates == 1 and got.out_of_order == 0


def test_assembler_rejects_datagrams_from_two_angles() -> None:
    a = synthetic_angle(n_ax=4, n_el=8)
    one = probe.PacketHeader.unpack(probe.make_datagrams(
        a, frame_id=0, angle_index=0, n_angles=2, theta=0.0)[0])
    two = probe.PacketHeader.unpack(probe.make_datagrams(
        a, frame_id=0, angle_index=1, n_angles=2, theta=0.1)[0])
    asm = probe.AngleAssembler()
    asm.add(one, bytes(one.payload_bytes))
    with pytest.raises(probe.PacketError, match="angle_index"):
        asm.add(two, bytes(two.payload_bytes))


# ----------------------------------------------------------------------- pacing
def test_mode_frame_rates_are_derived_from_the_angle_slot() -> None:
    assert probe.n_pw_fps(1) == pytest.approx(63.6, abs=0.05)
    assert probe.n_pw_fps(3) == pytest.approx(21.2, abs=0.05)
    assert probe.n_pw_fps(5) == pytest.approx(12.7, abs=0.05)
    with pytest.raises(ValueError, match="N_pw"):
        probe.n_pw_fps(2)
    assert probe.FramePacer(5).frame_period_ns == 5 * probe.ANGLE_PERIOD_NS
    assert probe.FramePacer(5).fps == pytest.approx(12.7, abs=0.05)


def test_pacer_slots_are_absolute_so_a_late_slot_does_not_shift_the_stream() -> None:
    period = 50_000_000                    # 50 ms slots keep the test load-insensitive
    p = probe.FramePacer(1, angle_period_ns=period)
    p.wait_slot(0)
    time.sleep(3.5 * period / 1e9)         # overrun slot 3 by half a period
    late = p.wait_slot(3)
    assert 0.3 * period < late < 0.95 * period, late
    # Slot 4 is still due at 4 periods, so the pacer waits the remainder and is
    # on time again: lateness must not accumulate.
    t_before = time.perf_counter_ns()
    late4 = p.wait_slot(4)
    waited = time.perf_counter_ns() - t_before
    assert late4 < 0.2 * period, late4
    assert waited == pytest.approx(0.5 * period, abs=0.35 * period)


def test_pacer_streams_two_scaled_five_angle_frames() -> None:
    period = 200_000                       # 5 kHz slots -> 1,000 FPS, no real wait
    p = probe.FramePacer(5, angle_period_ns=period)
    assert p.fps == pytest.approx(1000.0)
    t0 = time.perf_counter_ns()
    lates = [p.wait_angle(f, a) for f in range(2) for a in range(5)]
    elapsed = time.perf_counter_ns() - t0
    assert p.stats.slots == 10 and p.stats.frames == 0
    assert p.stats.overruns == 0
    assert max(lates) < period, lates
    # Ten slots at 200 us: the last deadline is at 1.8 ms after the pacer's own
    # origin, which is set slightly after this test's t0.
    assert elapsed >= 9 * period - 1_000_000, elapsed
    assert elapsed < 9 * period + 50_000_000
    with pytest.raises(ValueError, match="behind"):
        p.wait_slot(0)


def test_pacer_rejects_an_unsupported_mode() -> None:
    with pytest.raises(ValueError, match="N_pw"):
        probe.FramePacer(4)
    with pytest.raises(ValueError, match="spin_ns"):
        probe.FramePacer(5, spin_ns=probe.ANGLE_PERIOD_NS)


# --------------------------------------------------------------------- loopback
def _loopback_frame(samples, angles, *, frame_id: int = 1, pacer=None,
                    timeout: float = 15.0, burst: int = 8,
                    burst_gap_s: float = 1e-3) -> tuple[probe.ReceivedFrame, int]:
    """Send one frame to a fresh 127.0.0.1 receiver; return (frame, bytes sent).

    ``burst``/``burst_gap_s`` throttle the sender: the Python receiver costs
    ~70 µs per datagram (a syscall plus parse), so it cannot absorb 458 KB inside
    a 15.73 ms angle slot the way the HPS ``recvmmsg()`` path will. The wire
    format, the reassembly and the pacer are all still exercised.
    """
    rx = probe.ProbeReceiver()
    box: dict[str, object] = {}
    ready = threading.Event()

    def run() -> None:
        ready.set()
        try:
            box["frame"] = rx.recv_frame(frame_id=frame_id, timeout=timeout)
        except BaseException as exc:  # noqa: BLE001 - reported in the test thread
            box["error"] = exc

    worker = threading.Thread(target=run, daemon=True)
    old = sys.getswitchinterval()
    sys.setswitchinterval(1e-4)     # let the receiver drain while the sender runs
    try:
        worker.start()
        ready.wait(1.0)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as tx:
            tx.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 8 << 20)
            sent = probe.send_frame(tx, rx.address, samples, frame_id=frame_id,
                                    angles=angles, pacer=pacer, burst=burst,
                                    burst_gap_s=burst_gap_s)
        worker.join(timeout + 2.0)
        assert not worker.is_alive(), "receiver thread did not finish"
    finally:
        sys.setswitchinterval(old)
        rx.close()
    if "error" in box:
        raise box["error"]  # type: ignore[misc]
    assert "frame" in box, "receiver timed out"
    return box["frame"], sent  # type: ignore[return-value]


def test_loopback_single_angle_is_bit_identical() -> None:
    a = synthetic_angle(seed=5)
    got, sent = _loopback_frame(a[None, ...], np.array([0.25]))
    got.require_complete()
    assert got.frame_id == 1 and got.n_angles == 1
    assert np.array_equal(got.samples[0], a)
    assert got.datagrams == DATAGRAMS_PER_ANGLE
    assert sent == ANGLE_BYTES + DATAGRAMS_PER_ANGLE * probe.HEADER_BYTES


def test_loopback_paced_three_angle_frame_is_bit_identical() -> None:
    """Pacer + sender + receiver end to end, at the real 15.73 ms slot.

    One datagram per angle (40 rows x 8 channels), so the Python receiver cannot
    be the bottleneck and the slot cadence itself is what is measured.
    """
    rng = np.random.default_rng(8)
    frame = rng.integers(-32768, 32768, (3, 40, 8), dtype=np.int16)
    angles = np.radians([-8.0, 0.0, 8.0])
    pacer = probe.FramePacer(3)
    t0 = time.perf_counter()
    got, sent = _loopback_frame(frame, angles, frame_id=11, pacer=pacer,
                                burst=None, burst_gap_s=0.0)
    elapsed = time.perf_counter() - t0
    got.require_complete()
    assert got.datagrams == 3
    assert sent == 3 * (probe.HEADER_BYTES + 40 * 8 * 2)
    assert np.array_equal(got.samples, frame)
    assert pacer.stats.frames == 1 and pacer.stats.slots == 3
    assert pacer.stats.overruns == 0
    # Slot 0 is immediate, slot 2 is two real 15.73 ms periods later.
    assert elapsed >= 0.9 * 2 * probe.ANGLE_PERIOD_NS / 1e9
    assert elapsed < 2 * probe.ANGLE_PERIOD_NS / 1e9 + 5.0


def test_loopback_reports_a_dropped_datagram() -> None:
    a = synthetic_angle(seed=6, n_ax=200, n_el=8)     # 3 datagrams, fits the socket
    dgrams = probe.make_datagrams(a, frame_id=4, angle_index=0, n_angles=1,
                                  theta=0.0)
    assert len(dgrams) == 3
    del dgrams[1]
    rx = probe.ProbeReceiver()
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as tx:
            for d in dgrams:
                tx.sendto(d, rx.address)
        got = rx.recv_angle(frame_id=4, timeout=0.5)
    finally:
        rx.close()
    assert not got.complete
    assert got.missing == [(1472, 1472)]
    with pytest.raises(probe.IncompleteTransfer):
        got.require_complete()


@needs_picmus
def test_loopback_five_angle_frame_matches_ref_fixed(tmp_path) -> None:
    """A quantised 5-angle PICMUS frame: bit-identical on the wire, same image.

    The record is sliced to the fabric's 1,792 samples first, so the datagram count
    is the one the architecture doc budgets: 312 per angle, 1,560 per frame.
    """
    ds = open_zea(PICMUS_PATH)
    sets = picmus_angles(ds)
    ds5 = ds.select_angles(sets["5"]).slice_samples(N_AX)
    rf = fx.quantize_rf_int16(ds5.samples)
    assert rf.shape == (5, N_AX, N_EL) and rf.dtype == np.int16

    old = sys.getswitchinterval()
    sys.setswitchinterval(1e-4)     # let the receiver thread drain while we send
    try:
        # No pacer: the Python receiver needs ~22 ms of CPU per angle, so a real
        # 15.73 ms slot would drop datagrams. The wire format, the datagram count
        # and the bit-exact reassembly are what this test is for; the slot cadence
        # is measured separately in ``test_loopback_paced_three_angle_frame...``.
        t0 = time.perf_counter()
        got, sent = _loopback_frame(rf, ds5.angles, frame_id=42)
        elapsed = time.perf_counter() - t0
    finally:
        sys.setswitchinterval(old)

    got.require_complete()
    assert got.frame_id == 42 and got.n_angles == 5
    assert got.datagrams == 5 * DATAGRAMS_PER_ANGLE
    assert sent == 5 * ANGLE_BYTES + 5 * DATAGRAMS_PER_ANGLE * probe.HEADER_BYTES
    assert np.array_equal(got.samples, rf), "reassembled frame is not bit-identical"
    assert np.allclose(got.angles, ds5.angles, atol=1e-6)
    assert got.duplicates == 0
    assert elapsed < 5.0

    # And the image is the same, not merely a same-shaped array.
    grid = fp.Grid.from_roi(-19.05, 19.05, 32, 5.0, 35.0, 768)
    cfg = fx.FixedConfig()
    geo = fx.prepare_geometry(ds5, grid, cfg)
    from dataclasses import replace
    ds_back = replace(ds5, samples=got.samples)
    a = fx.beamform_fixed(ds5, grid, angles=range(5), cfg=cfg, geometry=geo)
    b = fx.beamform_fixed(ds_back, grid, angles=range(5), cfg=cfg, geometry=geo)
    assert np.array_equal(a.i_q4, b.i_q4)
    assert np.array_equal(a.display, b.display)
    assert a.ring.worst_span == b.ring.worst_span <= 510
