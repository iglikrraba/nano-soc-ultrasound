"""Offline contract tests for ``host/rf_send.c``.

The C sender exists so the arm-gate sign-off measures the fabric at N_pw 3/5,
not CPython.  That only works if the bytes are the *documented* wire format, so
these tests compile the real binary and compare it against ``host/probe.py`` —
the Python mirror of ``us::RfPktHdr`` — rather than re-implementing the layout.

No board and no dataset: ``--synthetic`` generates a deterministic int16 ramp
that both sides compute the same way, and the UDP test uses a bound loopback
socket so there is no port race.
"""

from __future__ import annotations

import shutil
import socket
import struct
import subprocess
from pathlib import Path

import numpy as np
import pytest

from host import probe

REPO = Path(__file__).resolve().parents[2]
SOURCE = REPO / "host" / "rf_send.c"

SYNTH_MUL = 7
SYNTH_ADD = 13


def _cc() -> str:
    cc = shutil.which("cc") or shutil.which("gcc")
    if cc is None:
        pytest.skip("no C compiler on PATH")
    return cc


@pytest.fixture(scope="module")
def binary(tmp_path_factory) -> Path:
    out = tmp_path_factory.mktemp("rf_send") / "rf_send"
    subprocess.run(
        [_cc(), "-O2", "-Wall", "-Wextra", "-Werror", "-std=c11",
         "-o", str(out), str(SOURCE)],
        check=True,
    )
    return out


def _synthetic(n_pw: int, n_ax: int, n_el: int) -> np.ndarray:
    """The C pattern, as little-endian int16, flattened."""
    n = n_pw * n_ax * n_el
    raw = ((np.arange(n, dtype=np.uint64) * SYNTH_MUL + SYNTH_ADD) & 0xFFFF)
    return raw.astype(np.uint16).view(np.int16)


def _parse_dump(path: Path) -> list[bytes]:
    data = path.read_bytes()
    out: list[bytes] = []
    off = 0
    while off < len(data):
        (n,) = struct.unpack_from(">I", data, off)
        off += 4
        assert 0 < n <= 1472, f"bad record length {n}"
        out.append(data[off:off + n])
        off += n
    assert off == len(data), "trailing bytes in the dump"
    return out


def _run(binary: Path, *args: str) -> subprocess.CompletedProcess:
    return subprocess.run([str(binary), *args], capture_output=True, text=True)


def test_synthetic_five_angle_dump_matches_the_wire_format(binary, tmp_path) -> None:
    n_ax, n_el, n_pw = 1792, 128, 5
    dump = tmp_path / "frame.bin"
    res = _run(binary, "--synthetic", "--npw", str(n_pw),
               "--nax", str(n_ax), "--nel", str(n_el),
               "--repeat", "1", "--seq0", "41", "--dump", str(dump))
    assert res.returncode == 0, res.stderr

    datagrams = _parse_dump(dump)
    per_angle = probe.packets_per_angle(n_ax, n_el)
    assert per_angle == 319
    assert len(datagrams) == n_pw * per_angle == 1595

    src = _synthetic(n_pw, n_ax, n_el)
    samples_per_angle = n_ax * n_el
    angle_payload = [bytearray() for _ in range(n_pw)]

    for i, dg in enumerate(datagrams):
        hdr = probe.RfPktHdr.unpack(dg)          # validates all invariants
        a, k = divmod(i, per_angle)
        assert hdr.frame_seq == 41
        assert hdr.n_pw == n_pw
        assert hdr.n_ax == n_ax and hdr.n_el == n_el
        assert hdr.angle == a
        assert hdr.pkt_index == k
        assert hdr.pkt_count == per_angle
        assert hdr.byte_offset == k * 1440
        want_len = min(1440, 458_752 - hdr.byte_offset)
        assert hdr.payload_len == want_len
        # LAST_PKT on the final datagram of every angle; FRAME_END on every
        # datagram of the final angle (the flag means "last angle").
        assert bool(hdr.flags & probe.FLAG_LAST_PKT) == (k == per_angle - 1)
        assert bool(hdr.flags & probe.FLAG_FRAME_END) == (a == n_pw - 1)
        angle_payload[a] += dg[32:]

    for a in range(n_pw):
        want = src[a * samples_per_angle:(a + 1) * samples_per_angle].tobytes()
        assert bytes(angle_payload[a]) == want, f"angle {a} payload differs"


def test_file_mode_reads_little_endian_samples(binary, tmp_path) -> None:
    n_ax, n_el, n_pw = 16, 8, 1
    samples = (np.arange(n_ax * n_el, dtype=np.int16) - 64).reshape(n_pw, n_ax, n_el)
    raw = tmp_path / "samples.int16"
    raw.write_bytes(samples.astype("<i2").tobytes())

    dump = tmp_path / "frame.bin"
    res = _run(binary, "--file", str(raw), "--npw", str(n_pw),
               "--nax", str(n_ax), "--nel", str(n_el),
               "--repeat", "1", "--seq0", "0", "--dump", str(dump))
    assert res.returncode == 0, res.stderr

    datagrams = _parse_dump(dump)
    assert len(datagrams) == probe.packets_per_angle(n_ax, n_el) == 1
    hdr = probe.RfPktHdr.unpack(datagrams[0])
    assert hdr.payload_len == n_ax * n_el * 2
    assert datagrams[0][32:] == samples.astype("<i2").tobytes()


def test_wrong_file_size_is_rejected(binary, tmp_path) -> None:
    raw = tmp_path / "short.int16"
    raw.write_bytes(b"\0\0" * 5)
    res = _run(binary, "--file", str(raw), "--npw", "1", "--nax", "16",
               "--nel", "8", "--dump", str(tmp_path / "x.bin"))
    assert res.returncode == 2
    assert "expected exactly" in res.stderr


@pytest.mark.parametrize("args", [
    ("--synthetic", "--npw", "2"),
    ("--synthetic", "--npw", "5", "--nax", "0"),
    ("--npw", "1"),
])
def test_bad_arguments_are_usage_errors(binary, args) -> None:
    res = _run(binary, *args)
    assert res.returncode == 2
    assert res.stderr


def test_sigterm_completes_the_frame_in_flight(binary) -> None:
    """A stop request must not truncate a frame.

    The fabric needs every angle of a frame it has armed. ``rf_send`` used to
    honour ``SIGTERM`` inside the per-angle loop, so the sign-off's measuring
    window ended with a partially fed frame: the fabric stayed busy on that
    bank and the next stream's ARM named the same bank, which the driver
    refuses as TORN (ADR-0004 §4) and the daemon dies. The Python
    ``check_ref.RfSender`` has always been frame-atomic; the C sender used by
    the sign-off must be too.
    """
    n_pw, n_ax, n_el = 3, 8, 4
    angle_us = 40_000                       # 40 ms/angle: a frame spans 120 ms
    frames: dict[int, set[int]] = {}
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as rx:
        rx.bind(("127.0.0.1", 0))
        rx.settimeout(5.0)
        port = rx.getsockname()[1]
        proc = subprocess.Popen(
            [str(binary), "--synthetic", "--npw", str(n_pw),
             "--nax", str(n_ax), "--nel", str(n_el),
             "--host", "127.0.0.1", "--port", str(port),
             "--repeat", "0", "--seq0", "1", "--quiet"],
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
        try:
            # Wait for angle 0 of a frame, then stop mid-frame.
            while True:
                dg, _ = rx.recvfrom(2048)
                hdr = probe.RfPktHdr.unpack(dg)
                frames.setdefault(hdr.frame_seq, set()).add(hdr.angle)
                if hdr.angle == 0:
                    proc.send_signal(subprocess.signal.SIGTERM)
                    started = hdr.frame_seq
                    break
            # Drain what the sender still sends before it exits.
            while proc.poll() is None:
                try:
                    dg, _ = rx.recvfrom(2048)
                except socket.timeout:
                    break
                hdr = probe.RfPktHdr.unpack(dg)
                frames.setdefault(hdr.frame_seq, set()).add(hdr.angle)
            assert proc.wait(timeout=5.0) == 0, proc.stderr.read()
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=5.0)

    missing = sorted(frames[started] ^ set(range(n_pw)))
    assert not missing, (
        f"frame {started} stopped mid-frame: missing angles {missing}; a "
        f"truncated frame leaves the fabric busy and the next stream is "
        f"refused as TORN")


def test_sends_real_datagrams_over_udp(binary) -> None:
    n_ax, n_el = 16, 8
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as rx:
        rx.bind(("127.0.0.1", 0))
        rx.settimeout(5.0)
        port = rx.getsockname()[1]
        res = _run(binary, "--synthetic", "--npw", "1",
                   "--nax", str(n_ax), "--nel", str(n_el),
                   "--host", "127.0.0.1", "--port", str(port),
                   "--repeat", "1", "--seq0", "7", "--quiet")
        assert res.returncode == 0, res.stderr
        dg, _ = rx.recvfrom(2048)

    hdr = probe.RfPktHdr.unpack(dg)
    assert hdr.frame_seq == 7
    assert hdr.angle == 0 and hdr.n_pw == 1
    assert hdr.payload_len == n_ax * n_el * 2
    assert hdr.flags == probe.FLAG_FRAME_END | probe.FLAG_LAST_PKT
