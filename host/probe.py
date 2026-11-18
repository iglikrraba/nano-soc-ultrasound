"""MTU-1500 UDP probe emulator and the reference receiver that proves it.

The real front end will hand the HPS one RF angle at a time, sample-major, over
plain UDP on a 1,500-byte MTU. This module is the *other* end: it turns a
``(n_ax, n_el)`` int16 angle into datagrams, paces them against the 16-lane
compute rate, and reassembles them again so the wire format can be verified on
loopback before any hardware exists.

Packet format (v1, 32-byte header, little-endian)
------------------------------------------------

=====================  ====  ==================================================
offset  size  field      type  meaning
=====================  ====  ==================================================
0       2     magic      u16   ``0x5250`` -> bytes ``50 52`` = ``"PR"``
2       1     version    u8    1
3       1     hdr_bytes  u8    32 (fixed; a future version may grow it)
4       4     frame_id   u32   monotonic frame counter, wraps
8       4     byte_offset u32  byte offset of this payload in the angle buffer
12      2     payload_bytes u16  bytes of payload that follow, <= 1472
14      2     n_el       u16   channels per depth row (row stride = 2*n_el)
16      2     n_ax       u16   depth rows in the whole angle (<= 1,792 today)
18      2     slab_rows  u16   depth rows per ring refill, 128 (ADR-0002)
20      1     angle_index u8   0 .. n_angles-1
21      1     n_angles   u8    N_pw in {1, 3, 5}
22      1     flags      u8    bit 0 = last datagram of this angle
23      1     reserved   u8    must be 0
24      4     cos_q21    i32   cos(theta), Q2.21 (CSR-programmed coefficient)
28      4     sin_q21    i32   sin(theta), Q2.21
=====================  ====  ==================================================

The payload is a **byte range** of the angle's contiguous sample-major buffer,
so a datagram never needs to align to a row and the 1,472-byte MTU is used
exactly: 458,752 B / 1,472 = **312 datagrams** per 1,792-sample angle, the last
one 960 B. The receiver memcpy()s at ``byte_offset``; there is no per-packet
allocation and no header datagram to lose.

Why the payload is addressed in bytes, not rows
-----------------------------------------------
A depth row is 2·128 = 256 B, so 1,472 B is 5.75 rows. Chunking to whole rows
would drop to 5 rows (1,280 B) and cost 359 datagrams per angle — 15 % more
packets for no gain, because the HPS receiver lands the bytes in its ring
staging buffer at a byte offset anyway. ``sample_offset``, ``n_samples`` and
``slab_index`` are therefore *derived* properties of the header, not duplicate
fields that could disagree with ``byte_offset``.

Q2.21 is carried in every datagram, not in a separate control packet: a datagram
then arrives self-contained, and losing one never loses the angle coefficients.
Eight bytes of 1,480 is 0.5 % overhead.

Pacing
------
The pacer schedules **angle slots**, not frames, because that is what the fabric
does: one angle takes 25.17 M sample-channels / 1.6 G/s = 15.73 ms, so a frame is
``N_pw`` slots and the frame rate is derived, never assumed — 63.6 / 21.2 / 12.7
FPS for ``N_pw`` = 1 / 3 / 5. Deadlines are absolute
(``t0 + slot * angle_period``) on ``time.perf_counter_ns()``, so one late send
does not shift every later one; the last 200 µs of each wait is a spin.

Command line (loopback self-test, ~0.1 s of pacing + a synthetic or PICMUS frame)::

    uv run python -m host.probe --self-test --angles 5
"""

from __future__ import annotations

import math
import socket
import struct
import sys
import threading
import time
from dataclasses import dataclass, field
from pathlib import Path

import numpy as np

__all__ = [
    "MAGIC",
    "VERSION",
    "HEADER_BYTES",
    "MAX_PAYLOAD_BYTES",
    "PROBE_PORT",
    "FLAG_LAST",
    "ANGLE_PERIOD_NS",
    "N_PW_MODES",
    "PacketError",
    "IncompleteTransfer",
    "PacketHeader",
    "datagram",
    "make_datagrams",
    "angle_coeffs_q21",
    "n_pw_fps",
    "FramePacer",
    "PacerStats",
    "send_frame",
    "ReceivedAngle",
    "ReceivedFrame",
    "AngleAssembler",
    "ProbeReceiver",
]

MAGIC = 0x5250                     # little-endian bytes 0x50 0x52 = "PR"
VERSION = 1
HEADER_BYTES = 32
MAX_PAYLOAD_BYTES = 1472           # 1500 MTU - 20 IPv4 - 8 UDP; no jumbo frames
PROBE_PORT = 15000                 # default bind port; overridable everywhere
FLAG_LAST = 0x01                   # final datagram of this angle

#: 25.17 M sample-channels per angle / (16 lanes x 100 MHz) = 15.73 ms.
ANGLE_PERIOD_NS = 15_730_000
#: Frame rate derived from the angle slot, not assumed (ADR-0002 / datapath doc).
N_PW_MODES = (1, 3, 5)
#: The five stored angles the parity tests score, as the emulator's mode sets.
_MODE_ANGLES_DEG = {
    1: (0.0,),
    3: (-8.0, 0.0, 8.0),
    5: (-16.0, -8.0, 0.0, 8.0, 16.0),
}

_HEADER = struct.Struct("<HBBIIHHHHBBBBii")

assert _HEADER.size == HEADER_BYTES, _HEADER.size


class PacketError(ValueError):
    """A datagram, or a header field, violates the wire format."""


class IncompleteTransfer(RuntimeError):
    """An angle or frame was reassembled with gaps, or never arrived."""

    def __init__(self, what: str, missing: list[tuple[int, int]]) -> None:
        self.missing = missing
        if missing:
            gaps = f"{len(missing)} gap(s), {sum(n for _, n in missing)} B missing at "
            tail = f"{missing[:4]}{'…' if len(missing) > 4 else ''}"
            super().__init__(f"{what}: {gaps}{tail}")
        else:
            super().__init__(what)


def angle_coeffs_q21(theta: float) -> tuple[int, int]:
    """``cos``/``sin`` as Q2.21 integers — the CSR values the HPS programs.

    Q1.15 is not enough here: 1 LSB of a 15-bit cosine is 3·10⁻⁵, which at 1,000
    samples of delay is 0.03 samples, twice the 1/64-sample lattice, and it lands
    as a systematic range bias (``ref_fixed._angle_q21``).
    """
    q = 1 << 21
    return int(round(math.cos(theta) * q)), int(round(math.sin(theta) * q))


# ---------------------------------------------------------------------- header
@dataclass(frozen=True, slots=True)
class PacketHeader:
    """One datagram's 32-byte header, validated against the v1 contract."""

    frame_id: int
    angle_index: int
    n_angles: int
    byte_offset: int
    payload_bytes: int
    n_el: int
    n_ax: int
    cos_q21: int
    sin_q21: int
    slab_rows: int = 128
    flags: int = 0

    def __post_init__(self) -> None:
        if not 0 <= self.frame_id <= 0xFFFFFFFF:
            raise PacketError(f"frame_id {self.frame_id} does not fit u32")
        if not 1 <= self.n_angles <= 0xFF:
            raise PacketError(f"n_angles {self.n_angles} does not fit u8")
        if not 0 <= self.angle_index < self.n_angles:
            raise PacketError(
                f"angle_index {self.angle_index} outside 0..{self.n_angles - 1}")
        if not 0 < self.payload_bytes <= MAX_PAYLOAD_BYTES:
            raise PacketError(
                f"payload_bytes {self.payload_bytes} outside 1..{MAX_PAYLOAD_BYTES}")
        if not 0 < self.n_el <= 0xFFFF:
            raise PacketError(f"n_el {self.n_el} does not fit u16")
        if not 0 < self.n_ax <= 0xFFFF:
            raise PacketError(f"n_ax {self.n_ax} does not fit u16")
        if not 0 < self.slab_rows <= 0xFFFF:
            raise PacketError(f"slab_rows {self.slab_rows} does not fit u16")
        if not 0 <= self.flags <= 0xFF:
            raise PacketError(f"flags {self.flags} does not fit u8")
        if not 0 <= self.byte_offset <= 0xFFFFFFFF:
            raise PacketError(f"byte_offset {self.byte_offset} does not fit u32")
        if self.total_bytes > 0xFFFFFFFF:
            raise PacketError("angle buffer does not fit a u32 byte offset")
        if self.byte_offset + self.payload_bytes > self.total_bytes:
            raise PacketError(
                f"chunk {self.byte_offset}+{self.payload_bytes} runs past the "
                f"{self.total_bytes}-byte angle buffer")
        q = 1 << 21
        if not -q <= self.cos_q21 <= q or not -q <= self.sin_q21 <= q:
            raise PacketError(
                f"angle coefficient ({self.cos_q21}, {self.sin_q21}) outside Q2.21 ±1.0")

    # -- wire -------------------------------------------------------------------
    def pack(self) -> bytes:
        return _HEADER.pack(
            MAGIC, VERSION, HEADER_BYTES, self.frame_id, self.byte_offset,
            self.payload_bytes, self.n_el, self.n_ax, self.slab_rows,
            self.angle_index, self.n_angles, self.flags, 0,
            self.cos_q21, self.sin_q21,
        )

    @classmethod
    def unpack_header(cls, buf: bytes | bytearray | memoryview) -> "PacketHeader":
        """Parse a header without requiring the payload to be present."""
        if len(buf) < HEADER_BYTES:
            raise PacketError(f"datagram is {len(buf)} B, header needs {HEADER_BYTES}")
        (magic, version, hdr_bytes, frame_id, byte_offset, payload_bytes, n_el,
         n_ax, slab_rows, angle_index, n_angles, flags, reserved,
         cos_q21, sin_q21) = _HEADER.unpack_from(buf, 0)
        if magic != MAGIC:
            raise PacketError(f"bad magic 0x{magic:04X}, expected 0x{MAGIC:04X}")
        if version != VERSION:
            raise PacketError(f"unsupported version {version}")
        if hdr_bytes != HEADER_BYTES:
            raise PacketError(f"hdr_bytes {hdr_bytes}, expected {HEADER_BYTES}")
        if reserved != 0:
            raise PacketError(f"reserved byte {reserved} must be zero")
        return cls(
            frame_id=frame_id, angle_index=angle_index, n_angles=n_angles,
            byte_offset=byte_offset, payload_bytes=payload_bytes, n_el=n_el,
            n_ax=n_ax, cos_q21=cos_q21, sin_q21=sin_q21,
            slab_rows=slab_rows, flags=flags,
        )

    @classmethod
    def unpack(cls, buf: bytes | bytearray | memoryview) -> "PacketHeader":
        """Parse a complete datagram and check its length against the header."""
        h = cls.unpack_header(buf)
        if len(buf) != HEADER_BYTES + h.payload_bytes:
            raise PacketError(
                f"datagram is {len(buf)} B, header declares "
                f"{HEADER_BYTES + h.payload_bytes} B")
        return h

    # -- derived ----------------------------------------------------------------
    @property
    def row_bytes(self) -> int:
        """Bytes in one sample-major depth row: ``n_el`` contiguous int16."""
        return 2 * self.n_el

    @property
    def total_bytes(self) -> int:
        """Size of the whole angle buffer, all rows."""
        return self.n_ax * self.row_bytes

    @property
    def sample_offset(self) -> int:
        """Depth row containing the first payload byte."""
        return self.byte_offset // self.row_bytes

    @property
    def byte_in_row(self) -> int:
        """Offset of the first payload byte inside its depth row."""
        return self.byte_offset % self.row_bytes

    @property
    def n_samples(self) -> int:
        """Depth rows the payload touches (a partial row counts as one)."""
        span = self.byte_in_row + self.payload_bytes
        return -(-span // self.row_bytes)

    @property
    def slab_index(self) -> int:
        """128-row slab containing the first payload byte (ring refill granularity)."""
        return self.sample_offset // self.slab_rows

    @property
    def is_last(self) -> bool:
        return bool(self.flags & FLAG_LAST)

    @property
    def theta(self) -> float:
        """Steering angle in radians, recovered from the Q2.21 pair."""
        return math.atan2(self.sin_q21, self.cos_q21)

    @property
    def cos(self) -> float:
        return self.cos_q21 / float(1 << 21)

    @property
    def sin(self) -> float:
        return self.sin_q21 / float(1 << 21)


def datagram(header: PacketHeader, payload: bytes | bytearray | memoryview) -> bytes:
    """Concatenate a header and its payload, checking the declared length."""
    if len(payload) != header.payload_bytes:
        raise PacketError(
            f"payload is {len(payload)} B, header declares {header.payload_bytes} B")
    return header.pack() + bytes(payload)


# -------------------------------------------------------------------- transmit
def make_datagrams(samples, *, frame_id: int, angle_index: int, n_angles: int,
                   theta: float, slab_rows: int = 128,
                   max_payload: int = MAX_PAYLOAD_BYTES) -> list[bytes]:
    """Split one ``(n_ax, n_el)`` int16 angle into ready-to-send datagrams.

    The payload is the raw little-endian sample-major bytes, so reassembly is a
    byte-for-byte copy: no dtype, endianness or transpose step can go wrong.
    Every datagram except the last carries ``max_payload`` bytes.
    """
    if not 1 <= max_payload <= MAX_PAYLOAD_BYTES:
        raise ValueError(f"max_payload must be 1..{MAX_PAYLOAD_BYTES}")
    a = np.asarray(samples)
    if a.ndim != 2:
        raise ValueError(f"samples must be (n_ax, n_el), got {a.shape}")
    if a.dtype != np.int16:
        raise TypeError(f"samples must be int16, got {a.dtype}")
    a = np.ascontiguousarray(a)
    n_ax, n_el = a.shape
    if n_ax < 1 or n_el < 1:
        raise ValueError(f"empty angle {a.shape}")
    if a.dtype.byteorder not in ("<", "|"):
        a = a.astype(a.dtype.newbyteorder("<"))
    raw = a.tobytes()
    cos_q21, sin_q21 = angle_coeffs_q21(theta)

    out: list[bytes] = []
    off = 0
    while off < len(raw):
        n = min(max_payload, len(raw) - off)
        last = off + n == len(raw)
        h = PacketHeader(
            frame_id=frame_id, angle_index=angle_index, n_angles=n_angles,
            byte_offset=off, payload_bytes=n, n_el=n_el, n_ax=n_ax,
            cos_q21=cos_q21, sin_q21=sin_q21, slab_rows=slab_rows,
            flags=FLAG_LAST if last else 0,
        )
        out.append(h.pack() + raw[off:off + n])
        off += n
    return out


# ---------------------------------------------------------------------- pacing
def n_pw_fps(n_angles: int) -> float:
    """Compounded frame rate for a mode, derived from the angle slot."""
    if n_angles not in N_PW_MODES:
        raise ValueError(f"N_pw must be one of {N_PW_MODES}, got {n_angles}")
    return 1e9 / (n_angles * ANGLE_PERIOD_NS)


@dataclass
class PacerStats:
    """Jitter record of one stream: absolute lateness of every slot."""

    slots: int = 0
    frames: int = 0
    max_late_ns: int = 0
    sum_late_ns: int = 0
    overruns: int = 0          # a slot that started after the next was due
    _late: list[int] = field(default_factory=list, repr=False)

    def add(self, late_ns: int, period_ns: int) -> None:
        self.slots += 1
        self.max_late_ns = max(self.max_late_ns, late_ns)
        self.sum_late_ns += late_ns
        if late_ns > period_ns:
            self.overruns += 1
        if len(self._late) < 4096:
            self._late.append(late_ns)

    @property
    def mean_late_ns(self) -> float:
        return self.sum_late_ns / self.slots if self.slots else 0.0

    @property
    def p99_late_ns(self) -> int:
        return int(np.percentile(self._late, 99)) if self._late else 0


class FramePacer:
    """Absolute-deadline scheduler for angle slots at the 16-lane compute rate.

    ``slot = frame_id * n_angles + angle_index`` and
    ``deadline = t0 + slot * angle_period_ns``. Because the deadline is computed
    from ``t0`` and never from "now + period", a late send costs one slot of
    jitter instead of shifting the whole stream. The last ``spin_ns`` of each
    wait is a busy spin; the rest is ``time.sleep``.
    """

    def __init__(self, n_angles: int, *, angle_period_ns: int = ANGLE_PERIOD_NS,
                 spin_ns: int | None = None,
                 clock_ns=time.perf_counter_ns) -> None:
        if n_angles not in N_PW_MODES:
            raise ValueError(f"N_pw must be one of {N_PW_MODES}, got {n_angles}")
        if angle_period_ns <= 0:
            raise ValueError("angle_period_ns must be positive")
        if spin_ns is None:
            spin_ns = min(200_000, angle_period_ns // 4)
        if not 0 <= spin_ns < angle_period_ns:
            raise ValueError("spin_ns must be in [0, angle_period_ns)")
        self.n_angles = n_angles
        self.angle_period_ns = angle_period_ns
        self.spin_ns = spin_ns
        self.stats = PacerStats()
        self._clock_ns = clock_ns
        self._t0 = clock_ns()
        self._next_slot = 0

    @property
    def frame_period_ns(self) -> int:
        return self.n_angles * self.angle_period_ns

    @property
    def fps(self) -> float:
        return 1e9 / self.frame_period_ns

    def slot_of(self, frame_id: int, angle_index: int = 0) -> int:
        if not 0 <= angle_index < self.n_angles:
            raise ValueError(f"angle_index {angle_index} outside 0..{self.n_angles - 1}")
        return frame_id * self.n_angles + angle_index

    def wait_angle(self, frame_id: int, angle_index: int) -> int:
        """Block until this angle's slot; return its lateness in ns."""
        return self.wait_slot(self.slot_of(frame_id, angle_index))

    def wait_frame(self, frame_id: int) -> int:
        """Block until the first slot of a frame; return its lateness in ns."""
        return self.wait_slot(self.slot_of(frame_id, 0))

    def wait_slot(self, slot: int) -> int:
        if slot < self._next_slot:
            raise ValueError(
                f"slot {slot} is behind slot {self._next_slot}; the pacer only moves "
                f"forward")
        deadline = self._t0 + slot * self.angle_period_ns
        while True:
            remaining = deadline - self._clock_ns()
            if remaining <= 0:
                break
            if remaining > self.spin_ns:
                time.sleep((remaining - self.spin_ns) / 1e9)
            # else: spin the last microseconds rather than oversleep
        late = self._clock_ns() - deadline
        self._next_slot = slot + 1
        self.stats.add(late, self.angle_period_ns)
        return late


def send_frame(sock, address, samples, *, frame_id: int = 0, angles=None,
               pacer: FramePacer | None = None, slab_rows: int = 128,
               max_payload: int = MAX_PAYLOAD_BYTES,
               burst: int | None = None, burst_gap_s: float = 0.0) -> int:
    """Stream a ``(n_angles, n_ax, n_el)`` int16 frame; return bytes sent.

    Pacing is per angle, before the angle's datagrams leave, so the receiver sees
    the same inter-angle spacing the fabric will. ``burst``/``burst_gap_s`` add a
    scheduling point every ``burst`` datagrams; the default of ``None`` sends at
    full line rate, which is what the HPS ``recvmmsg()`` path is sized for, while
    a userspace reference receiver needs the gap to avoid overrunning a
    212 KB socket buffer.
    """
    a = np.asarray(samples)
    if a.ndim != 3:
        raise ValueError(f"samples must be (n_angles, n_ax, n_el), got {a.shape}")
    n_angles = a.shape[0]
    if angles is None:
        angles = np.zeros(n_angles, np.float64)
    ang = np.asarray(angles, np.float64)
    if ang.shape != (n_angles,):
        raise ValueError(f"angles must be ({n_angles},), got {ang.shape}")
    if pacer is not None and pacer.n_angles != n_angles:
        raise ValueError(
            f"pacer schedules {pacer.n_angles} angles, frame has {n_angles}")
    if burst is not None and burst < 1:
        raise ValueError(f"burst must be a positive datagram count, got {burst}")
    sent = 0
    for i in range(n_angles):
        if pacer is not None:
            pacer.wait_angle(frame_id, i)
        for k, dg in enumerate(make_datagrams(
                a[i], frame_id=frame_id, angle_index=i, n_angles=n_angles,
                theta=float(ang[i]), slab_rows=slab_rows, max_payload=max_payload)):
            sock.sendto(dg, address)
            sent += len(dg)
            if burst is not None and burst_gap_s > 0.0 and (k + 1) % burst == 0:
                time.sleep(burst_gap_s)
    if pacer is not None:
        pacer.stats.frames += 1
    return sent


# -------------------------------------------------------------------- receive
@dataclass
class ReceivedAngle:
    """One reassembled angle, plus the evidence of how it arrived."""

    frame_id: int
    angle_index: int
    n_angles: int
    n_el: int
    n_ax: int
    cos_q21: int
    sin_q21: int
    samples: np.ndarray                     # (n_ax, n_el) int16, sample-major
    datagrams: int = 0
    duplicates: int = 0
    out_of_order: int = 0
    missing: list[tuple[int, int]] = field(default_factory=list)

    @property
    def complete(self) -> bool:
        return not self.missing

    @property
    def theta(self) -> float:
        return math.atan2(self.sin_q21, self.cos_q21)

    @property
    def bytes_missing(self) -> int:
        return sum(n for _, n in self.missing)

    def require_complete(self) -> "ReceivedAngle":
        if self.missing:
            raise IncompleteTransfer(
                f"frame {self.frame_id} angle {self.angle_index}", self.missing)
        return self


@dataclass
class ReceivedFrame:
    """All angles of one frame, in angle order."""

    frame_id: int
    n_angles: int
    angles: np.ndarray                      # (n_angles,) rad, from Q2.21
    samples: np.ndarray                     # (n_angles, n_ax, n_el) int16
    per_angle: list[ReceivedAngle]

    @property
    def complete(self) -> bool:
        return len(self.per_angle) == self.n_angles and all(
            a.complete for a in self.per_angle)

    @property
    def missing(self) -> dict[int, list[tuple[int, int]]]:
        return {a.angle_index: a.missing for a in self.per_angle if a.missing}

    @property
    def absent(self) -> list[int]:
        """Angle indices that never arrived at all."""
        seen = {a.angle_index for a in self.per_angle}
        return [i for i in range(self.n_angles) if i not in seen]

    @property
    def datagrams(self) -> int:
        return sum(a.datagrams for a in self.per_angle)

    @property
    def duplicates(self) -> int:
        return sum(a.duplicates for a in self.per_angle)

    @property
    def out_of_order(self) -> int:
        return sum(a.out_of_order for a in self.per_angle)

    def require_complete(self) -> "ReceivedFrame":
        if self.absent:
            raise IncompleteTransfer(
                f"frame {self.frame_id}: angle(s) {self.absent} never arrived", [])
        for a in self.per_angle:
            a.require_complete()
        return self


class AngleAssembler:
    """Coverage-based reassembly of one angle's byte buffer.

    Completeness is *coverage*, not a sequence counter: the merged byte spans of
    everything received must reach ``n_ax * n_el * 2``. That detects a lost
    datagram, a duplicated one, and a reordered one, and it cannot be fooled by a
    sequence number that wrapped or reset.
    """

    def __init__(self) -> None:
        self._header: PacketHeader | None = None
        self._buf: bytearray | None = None
        self._spans: list[tuple[int, int]] = []
        self._covered = 0
        self._high_water = 0
        self.datagrams = 0
        self.duplicates = 0
        self.out_of_order = 0

    @property
    def header(self) -> PacketHeader | None:
        return self._header

    @property
    def total_bytes(self) -> int:
        return self._header.total_bytes if self._header else 0

    @property
    def covered_bytes(self) -> int:
        return self._covered

    @property
    def complete(self) -> bool:
        return self._header is not None and self.covered_bytes == self.total_bytes

    @property
    def missing(self) -> list[tuple[int, int]]:
        """``(byte_offset, length)`` gaps in the received coverage."""
        if self._header is None:
            return []
        gaps: list[tuple[int, int]] = []
        pos = 0
        for s, e in self._spans:
            if s > pos:
                gaps.append((pos, s - pos))
            pos = max(pos, e)
        if pos < self.total_bytes:
            gaps.append((pos, self.total_bytes - pos))
        return gaps

    def add(self, header: PacketHeader,
            payload: bytes | bytearray | memoryview) -> PacketHeader:
        if len(payload) != header.payload_bytes:
            raise PacketError(
                f"payload is {len(payload)} B, header declares "
                f"{header.payload_bytes} B")
        if self._header is None:
            self._header = header
            self._buf = bytearray(header.total_bytes)
        else:
            ref = self._header
            for name in ("frame_id", "angle_index", "n_angles", "n_el", "n_ax",
                         "cos_q21", "sin_q21", "slab_rows"):
                if getattr(header, name) != getattr(ref, name):
                    raise PacketError(
                        f"{name} {getattr(header, name)} does not match "
                        f"{getattr(ref, name)} for this angle")
        assert self._buf is not None
        start = header.byte_offset
        end = start + header.payload_bytes
        self._buf[start:end] = payload
        if start >= self._high_water:
            # In-order and never seen: no overlap is possible, so the common path
            # is O(1). A gap is left in place; a later chunk fills and merges it.
            if self._spans and start == self._spans[-1][1]:
                self._spans[-1] = (self._spans[-1][0], end)
            else:
                self._spans.append((start, end))
            self._covered += header.payload_bytes
        else:
            overlap = sum(max(0, min(e, end) - max(s, start))
                          for s, e in self._spans)
            if overlap == header.payload_bytes:
                self.duplicates += 1
            else:
                self.out_of_order += 1
            self._spans.append((start, end))
            self._spans = _merge_spans(self._spans)
            self._covered = sum(e - s for s, e in self._spans)
        self._high_water = max(self._high_water, end)
        self.datagrams += 1
        return header

    def result(self) -> ReceivedAngle:
        if self._header is None or self._buf is None:
            raise IncompleteTransfer("empty assembler", [])
        h = self._header
        samples = np.frombuffer(bytes(self._buf), dtype=np.dtype("<i2"))
        return ReceivedAngle(
            frame_id=h.frame_id, angle_index=h.angle_index, n_angles=h.n_angles,
            n_el=h.n_el, n_ax=h.n_ax, cos_q21=h.cos_q21, sin_q21=h.sin_q21,
            samples=samples.reshape(h.n_ax, h.n_el).astype(np.int16, copy=True),
            datagrams=self.datagrams, duplicates=self.duplicates,
            out_of_order=self.out_of_order, missing=self.missing,
        )


def _merge_spans(spans: list[tuple[int, int]]) -> list[tuple[int, int]]:
    merged: list[tuple[int, int]] = []
    for s, e in sorted(spans):
        if merged and s <= merged[-1][1]:
            merged[-1] = (merged[-1][0], max(merged[-1][1], e))
        else:
            merged.append((s, e))
    return merged


class ProbeReceiver:
    """Reference UDP receiver: ``recv`` into one staging buffer, reassemble by offset.

    The HPS version does the same thing in C with ``recvmmsg()`` over a
    preallocated ``mmsghdr`` batch; this one is a plain blocking loop because it
    exists to verify the format, not to hit 20k datagrams/s.
    """

    def __init__(self, host: str = "127.0.0.1", port: int = 0, *,
                 timeout: float = 2.0, rcvbuf: int = 8 << 20) -> None:
        self._sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._sock.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, rcvbuf)
        self._sock.bind((host, port))
        self._sock.settimeout(timeout)
        self.timeout = timeout

    @property
    def sock(self) -> socket.socket:
        return self._sock

    @property
    def address(self) -> tuple[str, int]:
        host, port = self._sock.getsockname()[:2]
        return str(host), int(port)

    @property
    def port(self) -> int:
        return self.address[1]

    def close(self) -> None:
        self._sock.close()

    def __enter__(self) -> "ProbeReceiver":
        return self

    def __exit__(self, *exc) -> None:
        self.close()

    def recv_datagram(self) -> bytes:
        data, _ = self._sock.recvfrom(65535)
        return data

    def recv_angle(self, *, frame_id: int | None = None,
                   angle_index: int | None = None,
                   timeout: float | None = None) -> ReceivedAngle:
        """Collect one angle's datagrams, ignoring other frames/angles.

        Returns what arrived when the deadline passes; call
        :meth:`ReceivedAngle.require_complete` to make a gap an error.
        """
        deadline = time.monotonic() + (self.timeout if timeout is None else timeout)
        asm = AngleAssembler()
        while not asm.complete:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                break
            self._sock.settimeout(min(self.timeout, remaining))
            try:
                dg = self.recv_datagram()
            except socket.timeout:
                continue
            h = PacketHeader.unpack(dg)
            if frame_id is not None and h.frame_id != frame_id:
                continue
            if angle_index is not None and h.angle_index != angle_index:
                continue
            asm.add(h, dg[HEADER_BYTES:])
        return asm.result()

    def recv_frame(self, *, frame_id: int | None = None,
                   timeout: float | None = None) -> ReceivedFrame:
        """Collect every angle of one frame, keyed by (frame_id, angle_index)."""
        deadline = time.monotonic() + (self.timeout if timeout is None else timeout)
        asm: dict[tuple[int, int], AngleAssembler] = {}
        want_frame = frame_id
        n_angles = 0
        while True:
            if asm:
                complete = (
                    n_angles > 0
                    and all((want_frame, i) in asm and asm[(want_frame, i)].complete
                            for i in range(n_angles))
                )
                if complete:
                    break
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                break
            self._sock.settimeout(min(self.timeout, remaining))
            try:
                dg = self.recv_datagram()
            except socket.timeout:
                continue
            h = PacketHeader.unpack(dg)
            if want_frame is not None and h.frame_id != want_frame:
                continue
            if want_frame is None:
                want_frame = h.frame_id
            if n_angles == 0:
                n_angles = h.n_angles
            elif h.n_angles != n_angles and h.frame_id == want_frame:
                raise PacketError(
                    f"frame {h.frame_id}: n_angles changed {n_angles} -> {h.n_angles}")
            asm.setdefault((h.frame_id, h.angle_index), AngleAssembler()).add(
                h, dg[HEADER_BYTES:])

        if want_frame is None or n_angles == 0:
            raise IncompleteTransfer(f"frame {frame_id}: no datagrams arrived", [])
        parts: list[ReceivedAngle] = []
        for i in range(n_angles):
            a = asm.get((want_frame, i))
            if a is not None:
                parts.append(a.result())
        if not parts:
            raise IncompleteTransfer(f"frame {want_frame}: no datagrams arrived", [])
        n_el = parts[0].n_el
        n_ax = parts[0].n_ax
        samples = np.zeros((n_angles, n_ax, n_el), np.int16)
        angles = np.zeros(n_angles, np.float64)
        for p in parts:
            if p.n_el != n_el or p.n_ax != n_ax:
                raise PacketError(
                    f"frame {want_frame} angle {p.angle_index} is "
                    f"({p.n_ax}, {p.n_el}), expected ({n_ax}, {n_el})")
            samples[p.angle_index] = p.samples
            angles[p.angle_index] = p.theta
        return ReceivedFrame(frame_id=want_frame, n_angles=n_angles, angles=angles,
                             samples=samples, per_angle=parts)


# ------------------------------------------------------------------ self-test
def _loopback_self_test(n_angles: int, frame: int = 0) -> int:
    """Stream one frame through 127.0.0.1 and report what came back."""
    from host import ref_fixed as fx
    from host.dataset import Dataset, open_zea

    picmus = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")
    want = _MODE_ANGLES_DEG[n_angles]
    if picmus.exists():
        ds = open_zea(picmus, frame=frame)
        near = lambda deg: int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))  # noqa: E731
        ds = ds.select_angles([near(d) for d in want]).slice_samples(1792)
        source = picmus.name
    else:
        rng = np.random.default_rng(20261118)
        n_el = 128
        ds = Dataset(
            name="synthetic-probe", probe="synthetic", fs=31.25e6, fc=7.8125e6,
            c=1540.0,
            element_x=(np.arange(n_el) - (n_el - 1) / 2) * 0.3e-3,
            angles=np.radians(want),
            t0_delays=np.zeros((n_angles, n_el)),
            initial_times=np.zeros(n_angles),
            samples=rng.integers(-20000, 20000, (n_angles, 1792, n_el), dtype=np.int16),
        )
        source = "synthetic"
    rf = fx.quantize_rf_int16(ds.samples)

    with ProbeReceiver() as rx:
        box: dict[str, ReceivedFrame] = {}

        def run() -> None:
            box["frame"] = rx.recv_frame(frame_id=frame, timeout=10.0)

        worker = threading.Thread(target=run, daemon=True)
        worker.start()
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as tx:
            tx.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 8 << 20)
            pacer = FramePacer(n_angles)
            t0 = time.perf_counter()
            sent = send_frame(tx, rx.address, rf, frame_id=frame,
                              angles=ds.angles, pacer=pacer,
                              burst=32, burst_gap_s=2e-4)
            elapsed = time.perf_counter() - t0
        worker.join(timeout=15.0)
        if worker.is_alive() or "frame" not in box:
            raise SystemExit("receiver did not finish; a datagram was lost")
        got = box["frame"]

    got.require_complete()
    identical = np.array_equal(got.samples, rf)
    st = pacer.stats
    print(f"source            {source}: {ds.n_ang} angles x {ds.n_ax} x {ds.n_el} int16")
    print(f"datagrams         {got.datagrams} ({got.datagrams // n_angles} per angle), "
          f"{sent} B on the wire")
    print(f"pacing            {pacer.fps:.2f} FPS target, {elapsed * 1e3:.1f} ms for "
          f"{st.slots} slots; lateness mean {st.mean_late_ns / 1e6:.2f} ms, "
          f"max {st.max_late_ns / 1e6:.2f} ms, overruns {st.overruns}")
    if st.overruns:
        print("note              receiver-limited: the Python reference receiver "
              "drains ~14k datagrams/s, so this run cannot hold a 15.73 ms slot. "
              "The HPS recvmmsg() path is; the pacer itself is measured in "
              "host/tests/test_probe.py.")
    print(f"bit-identical     {identical}")
    if not identical:
        raise SystemExit("reassembled frame differs from the transmitted frame")
    return 0


def main(argv: list[str]) -> int:
    import argparse

    ap = argparse.ArgumentParser(description="MTU-1500 UDP probe emulator")
    ap.add_argument("--self-test", action="store_true",
                    help="stream one frame through 127.0.0.1 and verify it")
    ap.add_argument("--angles", type=int, default=5, choices=N_PW_MODES,
                    help="N_pw mode to stream (default 5)")
    args = ap.parse_args(argv[1:])
    if args.self_test:
        return _loopback_self_test(args.angles)
    for mode in N_PW_MODES:
        print(f"N_pw={mode}: {n_pw_fps(mode):.2f} FPS, "
              f"{mode * ANGLE_PERIOD_NS / 1e6:.2f} ms per frame")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
