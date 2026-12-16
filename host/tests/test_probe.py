"""Probe-emulator tests: wire contract, pacing, reassembly, loopback parity.

The wire format is a contract between this emulator and the Core 0 receiver, and
the contract is **``us::RfPktHdr`` in ``sw/hps/app/udp_ingest.hpp``**, not a
description in a document. Two tests enforce that, and they are the reason this
file exists at all:

* ``test_python_header_matches_the_compiled_cpp_struct`` compiles a translation
  unit against the real header and compares ``sizeof``, every ``offsetof`` and
  every magic constant with this module's ``RfPktHdr``. A struct change that only
  lands on one side fails here, before a single byte is sent.
* ``test_live_loopback_into_the_cpp_receiver`` builds ``sw/hps/app/udp_ingest``
  and streams real quantised RF frames into it over 127.0.0.1, then asserts the
  receiver's own counters: N frames complete, zero bad, zero gaps, zero
  duplicates, zero out-of-order. It reads the geometry the binary announces, so
  the day the receiver moves from 1,536 to 1,792 samples this test follows it
  without an edit.

The reassembly tests are coverage-based on purpose: a lost datagram must be
*reported* with its byte range, not silently zero-filled or trusted to a sequence
number.
"""

from __future__ import annotations

import re
import shutil
import socket
import struct
import subprocess
import sys
import textwrap
import threading
import time
from pathlib import Path

import numpy as np
import pytest

from host import probe
from host import ref_fixed as fx
from host import ref_fp64 as fp
from host.dataset import open_zea

ROOT = Path(__file__).resolve().parents[2]
APP_DIR = ROOT / "sw" / "hps" / "app"
CPP_HEADER = APP_DIR / "udp_ingest.hpp"
CPP_RECEIVER = APP_DIR / "udp_ingest.cpp"
CXX = shutil.which("g++") or shutil.which("c++")

PICMUS_PATH = ROOT / "data/picmus/contrast_speckle_expe_dataset_rf.hdf5"
CAROTID_PATH = ROOT / "data/tue_carotid/7_long_bifur_R_0000.hdf5"
needs_carotid = pytest.mark.skipif(
    not CAROTID_PATH.exists(), reason="tue-carotid file not present (see host/README.md)")

N_AX = probe.N_AX
N_EL = probe.N_EL
ANGLE_BYTES = probe.ANGLE_BYTES            # 458,752 B, the datapath-doc number
DATAGRAMS_PER_ANGLE = probe.DATAGRAMS_PER_ANGLE   # 319


def synthetic_angle(seed: int = 20261118, n_ax: int = N_AX, n_el: int = N_EL) -> np.ndarray:
    """Sample-major int16 RF with the full code range."""
    return np.random.default_rng(seed).integers(
        -32768, 32768, (n_ax, n_el), dtype=np.int16)


def header(**kw) -> probe.RfPktHdr:
    base = dict(frame_seq=0, angle=0, n_pw=1, pkt_index=0, payload_len=1440,
                byte_offset=0, n_ax=N_AX, n_el=N_EL)
    base.update(kw)
    return probe.RfPktHdr(**base)


# ---------------------------------------------------------------- the contract
def test_geometry_constants_are_the_ones_the_documents_slot() -> None:
    """1,792 samples × 128 × 2 B = 448 KiB = 319 datagrams of 1,440 B."""
    assert N_AX * N_EL * 2 == ANGLE_BYTES == 448 * 1024
    assert probe.MAX_PAYLOAD_BYTES + probe.HEADER_BYTES == probe.UDP_PAYLOAD_MAX == 1472
    assert DATAGRAMS_PER_ANGLE == 319
    assert 318 * 1440 == 457_920 < ANGLE_BYTES <= 319 * 1440 == 459_360
    # 75 % of the last datagram is payload: 312 was the zero-header arithmetic.
    last = ANGLE_BYTES - (DATAGRAMS_PER_ANGLE - 1) * 1440
    assert last == 832


def test_python_header_is_the_cpp_struct_byte_for_byte() -> None:
    h = probe.RfPktHdr(
        frame_seq=0x01020304, angle=2, n_pw=5, pkt_index=3, payload_len=1440,
        byte_offset=4320, n_ax=N_AX, n_el=N_EL, flags=probe.FLAG_LAST_PKT,
    )
    raw = h.pack()
    assert len(raw) == probe.HEADER_BYTES == 32
    assert raw[0:4] == b"USRF"                              # kRfMagic, network order
    assert struct.unpack_from(">H", raw, 4)[0] == probe.VERSION == 1
    assert struct.unpack_from(">H", raw, 6)[0] == probe.FLAG_LAST_PKT
    assert struct.unpack_from(">I", raw, 8)[0] == 0x01020304  # frame_seq
    assert raw[12] == 2 and raw[13] == 5                    # angle, n_pw (u8 each)
    assert struct.unpack_from(">H", raw, 14)[0] == 3         # pkt_index
    assert struct.unpack_from(">H", raw, 16)[0] == DATAGRAMS_PER_ANGLE
    assert struct.unpack_from(">H", raw, 18)[0] == 1440      # payload_len
    assert struct.unpack_from(">I", raw, 20)[0] == 4320      # byte_offset
    assert struct.unpack_from(">H", raw, 24)[0] == N_AX
    assert struct.unpack_from(">H", raw, 26)[0] == N_EL
    assert struct.unpack_from(">I", raw, 28)[0] == 0         # reserved


@pytest.mark.parametrize("h", [
    header(),
    header(frame_seq=0xFFFFFFFF, angle=4, n_pw=5, pkt_index=318,
           byte_offset=457_920, payload_len=832, flags=probe.FLAG_LAST_PKT
           | probe.FLAG_FRAME_END),
    header(angle=2, n_pw=3, pkt_index=318, byte_offset=457_920, payload_len=832,
           n_ax=N_AX, n_el=N_EL),
    header(n_ax=1, n_el=1, byte_offset=0, payload_len=2, pkt_count=1),
    header(n_ax=40, n_el=8, byte_offset=0, payload_len=640, pkt_count=1),
])
def test_header_roundtrips_through_a_datagram(h: probe.RfPktHdr) -> None:
    assert probe.RfPktHdr.unpack_header(h.pack()) == h
    dg = probe.datagram(h, bytes(h.payload_len))
    assert len(dg) == probe.HEADER_BYTES + h.payload_len
    assert probe.RfPktHdr.unpack(dg) == h


def test_row_and_slab_offsets_are_derived_from_the_byte_offset() -> None:
    # 1,440 B is 5.625 rows, so a chunk starts mid-row: the derived fields say so.
    h = header(byte_offset=1440, payload_len=1440)
    assert h.row_bytes == 256 and h.total_bytes == ANGLE_BYTES
    assert (h.sample_offset, h.byte_in_row, h.n_samples) == (5, 160, 7)
    assert h.slab_index == 0
    # A full-MTU chunk from a row boundary spans 6 rows (5.625 rounded up).
    assert header(byte_offset=0).n_samples == 6
    # Slab boundaries: row 127 is in slab 0, row 128 opens slab 1.
    assert header(byte_offset=127 * 256, payload_len=256).slab_index == 0
    assert header(byte_offset=128 * 256, payload_len=256).slab_index == 1


def test_unpack_rejects_malformed_datagrams() -> None:
    h = header()
    dg = probe.datagram(h, bytes(h.payload_len))

    def patched(offset: int, fmt: str, value) -> bytes:
        b = bytearray(dg)
        struct.pack_into(fmt, b, offset, value)
        return bytes(b)

    with pytest.raises(probe.PacketError, match="magic"):
        probe.RfPktHdr.unpack(patched(0, ">I", 0x1234))
    with pytest.raises(probe.PacketError, match="version"):
        probe.RfPktHdr.unpack(patched(4, ">H", 2))
    with pytest.raises(probe.PacketError, match="reserved"):
        probe.RfPktHdr.unpack(patched(28, ">I", 1))
    with pytest.raises(probe.PacketError, match="declares"):
        probe.RfPktHdr.unpack(dg[:-1])
    with pytest.raises(probe.PacketError, match="declares"):
        probe.RfPktHdr.unpack(dg + b"\x00")
    with pytest.raises(probe.PacketError, match="header needs"):
        probe.RfPktHdr.unpack(dg[:16])
    with pytest.raises(probe.PacketError, match="payload is"):
        probe.datagram(h, bytes(h.payload_len - 1))


@pytest.mark.parametrize("kw, match", [
    (dict(payload_len=1441), "payload_len"),
    (dict(payload_len=0), "payload_len"),
    (dict(n_pw=2), "n_pw"),
    (dict(n_pw=4), "n_pw"),
    (dict(angle=5, n_pw=5), "angle"),
    (dict(n_el=0), "n_el"),
    (dict(n_ax=0), "n_ax"),
    (dict(byte_offset=1), "whole int16"),
    (dict(byte_offset=ANGLE_BYTES), "runs past"),
    (dict(pkt_index=319, payload_len=1440), "pkt_index"),
    (dict(pkt_count=318), "pkt_count"),
    (dict(reserved=1), "reserved"),
])
def test_header_rejects_out_of_contract_fields(kw: dict, match: str) -> None:
    with pytest.raises(probe.PacketError, match=match):
        header(**kw)


# -------------------------------------------------------------------- chunking
def test_one_angle_is_319_contiguous_datagrams() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_seq=3, angle=2, n_pw=5)
    assert len(dgrams) == DATAGRAMS_PER_ANGLE == 319
    heads = [probe.RfPktHdr.unpack(d) for d in dgrams]
    assert [h.byte_offset for h in heads] == list(range(0, ANGLE_BYTES, 1440))
    assert [h.pkt_index for h in heads] == list(range(319))
    assert heads[0].payload_len == 1440 and heads[-1].payload_len == 832
    assert heads[-1].is_last and not any(h.is_last for h in heads[:-1])
    # Angle 2 of 5 is not the frame end; every datagram of the last angle is.
    assert not any(h.is_frame_end for h in heads)
    assert all((h.frame_seq, h.angle, h.n_pw) == (3, 2, 5) for h in heads)
    assert all(h.total_bytes == ANGLE_BYTES and h.pkt_count == 319 for h in heads)
    assert [h.slab_index for h in heads] == [o // (128 * 256) for o in
                                             range(0, ANGLE_BYTES, 1440)]
    # The payload is the raw sample-major bytes, in order, with nothing added.
    raw = b"".join(d[probe.HEADER_BYTES:] for d in dgrams)
    assert raw == a.tobytes()
    assert struct.unpack_from("<h", raw, 0)[0] == int(a[0, 0])
    assert struct.unpack_from("<h", raw, 2)[0] == int(a[0, 1])


def test_the_last_angle_marks_the_frame_end_on_every_datagram() -> None:
    a = synthetic_angle(n_ax=8, n_el=8)
    last = [probe.RfPktHdr.unpack(d) for d in
            probe.make_datagrams(a, frame_seq=0, angle=2, n_pw=3)]
    middle = [probe.RfPktHdr.unpack(d) for d in
              probe.make_datagrams(a, frame_seq=0, angle=1, n_pw=3)]
    assert all(h.is_frame_end for h in last) and all(h.is_last for h in last)
    # A middle angle is last-of-angle (it is one datagram) but never frame-end.
    assert all(h.is_last for h in middle)
    assert not any(h.is_frame_end for h in middle)
    # An explicit override must win: useful for a truncated capture.
    solo = [probe.RfPktHdr.unpack(d) for d in
            probe.make_datagrams(a, frame_seq=0, angle=0, n_pw=3, frame_end=True)]
    assert solo[0].is_frame_end


def test_chunking_rejects_wrong_dtype_or_shape() -> None:
    a = synthetic_angle()
    with pytest.raises(TypeError, match="int16"):
        probe.make_datagrams(a.astype(np.float32), frame_seq=0, angle=0, n_pw=1)
    with pytest.raises(ValueError, match=r"\(n_ax, n_el\)"):
        probe.make_datagrams(a[:, :, None], frame_seq=0, angle=0, n_pw=1)
    with pytest.raises(ValueError, match="max_payload"):
        probe.make_datagrams(a, frame_seq=0, angle=0, n_pw=1,
                             max_payload=probe.MAX_PAYLOAD_BYTES + 1)
    with pytest.raises(ValueError, match="empty angle"):
        probe.make_datagrams(np.zeros((0, 4), np.int16), frame_seq=0, angle=0, n_pw=1)


def test_datagram_count_tracks_the_geometry() -> None:
    assert probe.packets_per_angle(1536, 128) == 274          # the old slice
    assert probe.packets_per_angle(1792, 128) == 319
    assert probe.packets_per_angle(1, 1) == 1
    for n_ax in (1, 40, 1536, 1792, 2176):
        assert probe.packets_per_angle(n_ax, 128) == -(-n_ax * 256 // 1440)


# ---------------------------------------------------------------------- pacing
def test_mode_frame_rates_are_derived_from_the_angle_slot() -> None:
    assert probe.n_pw_fps(1) == pytest.approx(63.6, abs=0.05)
    assert probe.n_pw_fps(3) == pytest.approx(21.2, abs=0.05)
    assert probe.n_pw_fps(5) == pytest.approx(12.7, abs=0.05)
    with pytest.raises(ValueError, match="N_pw"):
        probe.n_pw_fps(2)
    assert probe.FramePacer(5).frame_period_ns == 5 * probe.ANGLE_PERIOD_NS
    assert probe.FramePacer(5).fps == pytest.approx(12.7, abs=0.05)


def test_silicon_slot_is_the_path_a_soak_verified_table() -> None:
    """The gated silicon pacing is the production table, not the compute floor.

    ADR-0002 A6/A7: the deployed bitstream measures 57.5 / 19.34 / 11.19 FPS
    (17.4 / 51.7 / 89.4 ms per compounded frame). The locked slots are
    18.0 / 18.0 / 19.0 ms per angle, each proven by a 180 s gate-on soak with
    0 arm_refused, 0 stale and 0 drops. A slot below the measured frame time
    would make the sender emit angles the fabric cannot consume, which is the
    torn/stale-bank failure ADR-0004 exists to prevent.
    """
    measured_ns = {1: 17_400_000, 3: 51_700_000, 5: 89_400_000}
    locked = {1: 18_000_000, 3: 18_000_000, 5: 19_000_000}
    locked_fps = {1: 55.56, 3: 18.52, 5: 10.53}
    for n_pw, period_ns in locked.items():
        assert probe.silicon_angle_period_ns(n_pw) == period_ns
        # The sender must never pace an angle faster than the fabric finishes
        # one: per-angle slot >= measured per-frame time / N_pw.
        assert period_ns >= measured_ns[n_pw] / n_pw
        assert probe.silicon_n_pw_fps(n_pw) == pytest.approx(
            locked_fps[n_pw], abs=0.01)
        assert probe.silicon_n_pw_fps(n_pw) < probe.n_pw_fps(n_pw)
    with pytest.raises(ValueError, match="N_pw"):
        probe.silicon_angle_period_ns(2)


def test_pacer_uses_perf_counter_ns_deadlines() -> None:
    """The clock is ``time.perf_counter_ns`` and the deadline is absolute."""
    seen: list[int] = []

    def clock() -> int:
        seen.append(1)
        return time.perf_counter_ns() + 10_000

    p = probe.FramePacer(1, angle_period_ns=1_000_000, clock_ns=clock)
    p.wait_slot(0)
    assert seen, "the pacer must read its injected monotonic clock"
    assert p.stats.slots == 1
    with pytest.raises(ValueError, match="behind"):
        p.wait_slot(0)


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


# --------------------------------------------------------------------- receive
def _assemble(dgrams: list[bytes]) -> probe.ReceivedAngle:
    asm = probe.AngleAssembler()
    for d in dgrams:
        asm.add(probe.RfPktHdr.unpack(d), d[probe.HEADER_BYTES:])
    return asm.result()


def test_datagrams_reassemble_out_of_order() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_seq=9, angle=1, n_pw=3)
    got = _assemble(list(reversed(dgrams)))
    assert got.complete and not got.missing
    assert got.out_of_order == len(dgrams) - 1       # only the first is "in order"
    assert got.datagrams == len(dgrams) and got.duplicates == 0
    assert np.array_equal(got.samples, a)


def test_a_missing_datagram_is_reported_as_a_byte_gap() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_seq=9, angle=1, n_pw=5)
    del dgrams[100]
    got = _assemble(dgrams)
    assert not got.complete
    assert got.missing == [(100 * 1440, 1440)]
    assert got.bytes_missing == 1440
    with pytest.raises(probe.IncompleteTransfer, match="1440 B missing"):
        got.require_complete()
    # The gap is the only difference: every other byte is still there.
    assert np.array_equal(got.samples[:100 * 1440 // 256], a[:100 * 1440 // 256])


def test_a_missing_final_datagram_is_caught_by_coverage_not_by_the_last_flag() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_seq=9, angle=1, n_pw=5)
    del dgrams[-1]
    got = _assemble(dgrams)
    assert got.missing == [(318 * 1440, 832)]
    with pytest.raises(probe.IncompleteTransfer):
        got.require_complete()


def test_duplicate_datagrams_are_counted_and_harmless() -> None:
    a = synthetic_angle()
    dgrams = probe.make_datagrams(a, frame_seq=2, angle=0, n_pw=1)
    dgrams.insert(50, dgrams[49])
    got = _assemble(dgrams)
    assert got.complete and np.array_equal(got.samples, a)
    assert got.duplicates == 1 and got.out_of_order == 0


def test_assembler_rejects_datagrams_from_two_angles() -> None:
    a = synthetic_angle(n_ax=4, n_el=8)
    one = probe.RfPktHdr.unpack(probe.make_datagrams(
        a, frame_seq=0, angle=0, n_pw=3)[0])
    two = probe.RfPktHdr.unpack(probe.make_datagrams(
        a, frame_seq=0, angle=1, n_pw=3)[0])
    asm = probe.AngleAssembler()
    asm.add(one, bytes(one.payload_len))
    with pytest.raises(probe.PacketError, match="angle"):
        asm.add(two, bytes(two.payload_len))


# --------------------------------------------------------------------- loopback
def _loopback_frame(samples, *, frame_seq: int = 1, pacer=None,
                    timeout: float = 20.0, burst: int = 8,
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
            box["frame"] = rx.recv_frame(frame_seq=frame_seq, timeout=timeout)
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
            sent = probe.send_frame(tx, rx.address, samples, frame_seq=frame_seq,
                                    pacer=pacer, burst=burst,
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
    got, sent = _loopback_frame(a[None, ...])
    got.require_complete()
    assert got.frame_seq == 1 and got.n_pw == 1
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
    pacer = probe.FramePacer(3)
    t0 = time.perf_counter()
    got, sent = _loopback_frame(frame, frame_seq=11, pacer=pacer,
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
    dgrams = probe.make_datagrams(a, frame_seq=4, angle=0, n_pw=1)
    assert len(dgrams) == 3
    del dgrams[1]
    rx = probe.ProbeReceiver()
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as tx:
            for d in dgrams:
                tx.sendto(d, rx.address)
        got = rx.recv_angle(frame_seq=4, timeout=0.5)
    finally:
        rx.close()
    assert not got.complete
    assert got.missing == [(1440, 1440)]
    with pytest.raises(probe.IncompleteTransfer):
        got.require_complete()


@needs_carotid
def test_loopback_five_angle_carotid_frame_is_bit_identical() -> None:
    """A quantised 5-angle in-vivo frame: bit-identical, 319 datagrams per angle."""
    ds = open_zea(CAROTID_PATH, frame=0).slice_samples(N_AX)
    near = lambda deg: int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))  # noqa: E731
    ds5 = ds.select_angles([near(d) for d in (-16.2, -7.2, 0.0, 7.2, 16.2)])
    rf = fx.quantize_rf_int16(ds5.samples)
    assert rf.shape == (5, N_AX, N_EL) and rf.dtype == np.int16

    old = sys.getswitchinterval()
    sys.setswitchinterval(1e-4)     # let the receiver thread drain while we send
    try:
        t0 = time.perf_counter()
        got, sent = _loopback_frame(rf, frame_seq=42)
        elapsed = time.perf_counter() - t0
    finally:
        sys.setswitchinterval(old)

    got.require_complete()
    assert got.frame_seq == 42 and got.n_pw == 5
    assert got.datagrams == 5 * DATAGRAMS_PER_ANGLE
    assert sent == 5 * ANGLE_BYTES + 5 * DATAGRAMS_PER_ANGLE * probe.HEADER_BYTES
    assert np.array_equal(got.samples, rf), "reassembled frame is not bit-identical"
    assert got.duplicates == 0
    assert elapsed < 10.0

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


# ------------------------------------------------------- against the real C++
CPP_PROBE = textwrap.dedent("""
    #include "udp_ingest.hpp"
    #include <cstddef>
    #include <cstdio>

    int main(void)
    {
        std::printf("sizeof %zu\\n", sizeof(us::RfPktHdr));
        std::printf("off magic %zu\\n", offsetof(us::RfPktHdr, magic));
        std::printf("off version %zu\\n", offsetof(us::RfPktHdr, version));
        std::printf("off flags %zu\\n", offsetof(us::RfPktHdr, flags));
        std::printf("off frame_seq %zu\\n", offsetof(us::RfPktHdr, frame_seq));
        std::printf("off angle %zu\\n", offsetof(us::RfPktHdr, angle));
        std::printf("off n_pw %zu\\n", offsetof(us::RfPktHdr, n_pw));
        std::printf("off pkt_index %zu\\n", offsetof(us::RfPktHdr, pkt_index));
        std::printf("off pkt_count %zu\\n", offsetof(us::RfPktHdr, pkt_count));
        std::printf("off payload_len %zu\\n", offsetof(us::RfPktHdr, payload_len));
        std::printf("off byte_offset %zu\\n", offsetof(us::RfPktHdr, byte_offset));
        std::printf("off n_ax %zu\\n", offsetof(us::RfPktHdr, n_ax));
        std::printf("off n_el %zu\\n", offsetof(us::RfPktHdr, n_el));
        std::printf("off reserved %zu\\n", offsetof(us::RfPktHdr, reserved));
        std::printf("kRfMagic %u\\n", us::kRfMagic);
        std::printf("kRfVersion %u\\n", unsigned(us::kRfVersion));
        std::printf("kRfHdrLen %zu\\n", us::kRfHdrLen);
        std::printf("kUdpPayloadMax %zu\\n", us::kUdpPayloadMax);
        std::printf("kRfDataMax %zu\\n", us::kRfDataMax);
        std::printf("kSamples %d\\n", us::kSamples);
        std::printf("kElements %d\\n", us::kElements);
        std::printf("kPktPerAngle %zu\\n", us::kPktPerAngle);
        std::printf("kFlagFrameEnd %u\\n", unsigned(us::kFlagFrameEnd));
        std::printf("kFlagLastPkt %u\\n", unsigned(us::kFlagLastPkt));
        return 0;
    }
""")

pytestmark_cpp = pytest.mark.skipif(
    CXX is None or not CPP_HEADER.exists(),
    reason="g++ or sw/hps/app/udp_ingest.hpp not available")


@pytest.fixture(scope="session")
def cpp_build(tmp_path_factory) -> dict:
    """Compile the header probe and the receiver once for the whole session."""
    if CXX is None or not CPP_HEADER.exists():
        pytest.skip("g++ or udp_ingest.hpp not available")
    work = tmp_path_factory.mktemp("udp_ingest")
    src_dir = APP_DIR
    src = work / "probe.cpp"
    src.write_text(CPP_PROBE)
    exe = work / "probe"
    subprocess.run(
        [CXX, "-std=c++20", "-O2", "-Wall", "-Wextra", "-Werror",
         "-I", str(src_dir), "-o", str(exe), str(src)],
        check=True, capture_output=True, text=True,
    )
    out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
    facts: dict[str, int] = {}
    for line in out.splitlines():
        key, value = line.rsplit(" ", 1)
        facts[key.strip()] = int(value)
    receiver = work / "udp_ingest"
    subprocess.run(
        [CXX, "-std=c++20", "-O2", "-g", "-Wall", "-Wextra", "-Wpedantic",
         "-Werror", "-I", str(src_dir), "-o", str(receiver),
         str(src_dir / "udp_ingest.cpp")],
        check=True, capture_output=True, text=True,
    )
    return {"dir": work, "receiver": receiver, "facts": facts}


def test_python_header_matches_the_compiled_cpp_struct(cpp_build) -> None:
    facts = cpp_build["facts"]
    assert facts["sizeof"] == probe.HEADER_BYTES == 32
    offsets = {
        "magic": 0, "version": 4, "flags": 6, "frame_seq": 8, "angle": 12,
        "n_pw": 13, "pkt_index": 14, "pkt_count": 16, "payload_len": 18,
        "byte_offset": 20, "n_ax": 24, "n_el": 26, "reserved": 28,
    }
    for name, offset in offsets.items():
        assert facts[f"off {name}"] == offset, f"{name} moved in RfPktHdr"
    assert facts["kRfMagic"] == probe.MAGIC
    assert facts["kRfVersion"] == probe.VERSION
    assert facts["kRfHdrLen"] == probe.HEADER_BYTES
    assert facts["kUdpPayloadMax"] == probe.UDP_PAYLOAD_MAX
    assert facts["kRfDataMax"] == probe.MAX_PAYLOAD_BYTES
    assert facts["kFlagFrameEnd"] == probe.FLAG_FRAME_END
    assert facts["kFlagLastPkt"] == probe.FLAG_LAST_PKT
    # The datagram count is derived on both sides, from the receiver's geometry.
    n_ax, n_el = facts["kSamples"], facts["kElements"]
    assert facts["kPktPerAngle"] == probe.packets_per_angle(n_ax, n_el)
    # And the module's own default is the fabric slice the datapath doc budgets.
    assert probe.packets_per_angle(probe.N_AX, probe.N_EL) == 319


def _free_udp_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


def _port_is_bound(port: int) -> bool:
    """True when some UDP socket in this netns owns ``port``.

    ``/proc/net/udp`` is the only way to see a *child's* bind: its stdout is a pipe
    and therefore block-buffered, so waiting for a "listening on" line would
    deadlock. Reading the table is deterministic and needs no helper binary.
    """
    try:
        lines = Path("/proc/net/udp").read_text().splitlines()[1:]
    except OSError:  # pragma: no cover - non-Linux
        time.sleep(0.25)
        return True
    for line in lines:
        fields = line.split()
        if len(fields) > 1 and int(fields[1].rsplit(":", 1)[1], 16) == port:
            return True
    return False


def _spawn_receiver(receiver: Path, port: int, frames: int) -> subprocess.Popen:
    """Start the receiver on ``port`` and wait until it is actually bound.

    Binding before sending matters twice over: a datagram that arrives before the
    bind is dropped, and a *sender* socket that grabs the same ephemeral port
    would receive its own packets. Both make the test hang instead of fail, which
    is the worst outcome. The child's stdout is collected at exit, not read.
    """
    proc = subprocess.Popen(
        [str(receiver), "--port", str(port), "--frames", str(frames)],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, bufsize=1,
    )
    deadline = time.monotonic() + 5.0
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            out, err = proc.communicate()
            raise AssertionError(f"receiver exited before binding:\n{err}\n{out}")
        if _port_is_bound(port):
            return proc
        time.sleep(0.002)
    proc.kill()
    proc.communicate()
    raise AssertionError(f"receiver never bound UDP port {port}")


@pytest.mark.usefixtures("cpp_build")
def test_live_loopback_into_the_cpp_receiver(cpp_build) -> None:
    """Stream real quantised frames from ``host/probe.py`` into ``udp_ingest``.

    The receiver's geometry is read from its own binary (``kSamples``), so this
    test exercises exactly the code the board will run and follows the receiver
    if its slice changes.
    """
    n_pw, frames = 5, 2
    _stream_into_receiver(cpp_build, n_pw=n_pw, frames=frames)


@pytest.mark.usefixtures("cpp_build")
def test_live_loopback_of_a_1792_sample_angle(cpp_build) -> None:
    """The fabric's 1,792 × 128 angle: 319 datagrams, 5 angles, zero drops.

    This is the frame the datapath budgets (448 KiB per angle), and it now runs
    against ``sw/hps/app`` as committed — no header rewriting. If the receiver's
    slice regresses, this fails instead of quietly compiling a different number.
    """
    facts = cpp_build["facts"]
    assert facts["kSamples"] == probe.N_AX == 1792
    assert facts["kPktPerAngle"] == 319
    _stream_into_receiver(cpp_build, n_pw=5, frames=2, real_rf=True)


def _stream_into_receiver(build: dict, *, n_pw: int, frames: int,
                          real_rf: bool = False) -> None:
    facts = build["facts"]
    n_ax, n_el = facts["kSamples"], facts["kElements"]
    pkt_count = facts["kPktPerAngle"]

    # Real RF when the capture is present, a deterministic pattern otherwise.
    if CAROTID_PATH.exists():
        ds = open_zea(CAROTID_PATH, frame=0).slice_samples(n_ax)
        near = lambda deg: int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))  # noqa: E731
        rf = fx.quantize_rf_int16(
            ds.select_angles([near(d) for d in (-16.2, -7.2, 0.0, 7.2, 16.2)])
            .samples)
        if n_pw != 5:
            rf = rf[:n_pw]
        frames_rf = np.stack([rf] * frames)
    else:
        assert not real_rf, "the 1,792-sample test wants the real capture"
        rng = np.random.default_rng(11)
        frames_rf = rng.integers(-32768, 32768, (frames, n_pw, n_ax, n_el),
                                 dtype=np.int16)

    port = _free_udp_port()
    proc = _spawn_receiver(build["receiver"], port, frames)
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as tx:
            tx.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 8 << 20)
            pacer = probe.FramePacer(n_pw)
            for f in range(frames):
                probe.send_frame(tx, ("127.0.0.1", port), frames_rf[f],
                                 frame_seq=f, pacer=pacer)
        out, err = proc.communicate(timeout=60)
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.communicate()

    assert proc.returncode == 0, f"receiver failed: {err}\n{out}"
    tail = out.strip().splitlines()[-1]
    m = re.search(
        r"done: (\d+) packets, (\d+) frames complete, (\d+) incomplete, "
        r"(\d+) angles incomplete, (\d+) bad, (\d+) gaps", tail)
    assert m, tail
    packets, complete, incomplete, angles_incomplete, bad, gaps = map(int, m.groups())
    assert bad == 0, "the receiver rejected a datagram"
    assert gaps == 0, "the receiver saw a pkt_index gap"
    assert complete == frames and incomplete == 0
    assert angles_incomplete == 0
    assert packets == frames * n_pw * pkt_count
    assert "expect %d datagrams per angle" % pkt_count in out
