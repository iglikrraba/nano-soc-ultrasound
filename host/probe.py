"""MTU-1500 UDP probe emulator and the reference receiver that proves it.

The real front end hands the HPS one RF angle at a time, sample-major, over plain
UDP on a 1,500-byte MTU. This module is the *other* end: it turns a
``(n_ax, n_el)`` int16 angle into datagrams, paces them against the 16-lane
compute rate, and reassembles them again so the wire format can be verified on
loopback before any hardware exists.

The wire format is **not defined here**: it is ``us::RfPktHdr`` in
``sw/hps/app/udp_ingest.hpp``, which is what the Core 0 receiver actually parses.
This module mirrors that struct byte for byte, network byte order, and
``host/tests/test_probe.py`` compiles a translation unit against the real header
to prove the two never drift apart.

Packet format (``RfPktHdr`` v1, 32 B, network byte order)
--------------------------------------------------------

======  ====  =============  ==================================================
offset  size  field          meaning
======  ====  =============  ==================================================
0       4     ``magic``      ``0x55535246`` → bytes ``55 53 52 46`` = ``"USRF"``
4       2     ``version``    1
6       2     ``flags``      bit 0 = last angle of the frame, bit 1 = last
                             datagram of this angle
8       4     ``frame_seq``  monotonic frame counter, wraps
12      1     ``angle``      0 … ``n_pw``-1
13      1     ``n_pw``       ``N_pw`` ∈ {1, 3, 5}
14      2     ``pkt_index``  0 … ``pkt_count``-1
16      2     ``pkt_count``  ceil(``n_ax``·``n_el``·2 / 1,440)
18      2     ``payload_len`` bytes that follow, ≤ 1,440
20      4     ``byte_offset`` offset of this payload in the angle buffer
24      2     ``n_ax``       depth rows in the whole angle (1,792 today)
26      2     ``n_el``       channels per depth row (row stride = 2·``n_el``)
28      4     ``reserved``   must be 0
======  ====  =============  ==================================================

The payload is a **byte range** of the angle's contiguous sample-major buffer, so
a datagram never needs to align to a row and the MTU is used exactly: the 32 B
header plus 1,440 B of data fill the 1,472 B UDP payload (1,500 − 20 IPv4 − 8
UDP). One 1,792-sample angle is 128 × 1,792 × 2 = 458,752 B → **319 datagrams**,
the last one 832 B. (Chunking to whole 256 B rows would be 5 rows = 1,280 B and
358 datagrams: 12 % more packets for no gain, because the receiver memcpy()s at a
byte offset anyway.)

What the header deliberately does **not** carry
------------------------------------------------
The Q2.21 ``cosθ``/``sinθ`` pair is *not* in the datagram. It is a per-angle CSR
write from the driver (``sw/hps/driver``) into the fabric's angle register, not
ingest metadata: a lost packet must not be able to lose a coefficient, and the
receiver has no use for one. ``sample_offset``, ``n_samples`` and
``slab_index`` are likewise derived from ``byte_offset`` rather than duplicated.

Pacing
------
The pacer schedules **angle slots**, not frames, because that is what the fabric
does: one angle takes 25.17 M sample-channels / 1.6 G/s = 15.73 ms, so a frame is
``N_pw`` slots and the frame rate is derived, never assumed — 63.6 / 21.2 / 12.7
FPS for ``N_pw`` = 1 / 3 / 5. Deadlines are absolute
(``t0 + slot * angle_period``) on ``time.perf_counter_ns()``, so one late send
does not shift every later one; the last 200 µs of each wait is a spin.

Command line (loopback self-test, ~0.1 s of pacing + a synthetic or real frame)::

    uv run python -m host.probe --self-test --angles 5
"""

from __future__ import annotations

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
    "UDP_PAYLOAD_MAX",
    "MAX_PAYLOAD_BYTES",
    "SAMPLE_BYTES",
    "N_AX",
    "N_EL",
    "ANGLE_BYTES",
    "DATAGRAMS_PER_ANGLE",
    "SLAB_ROWS",
    "PROBE_PORT",
    "FLAG_FRAME_END",
    "FLAG_LAST_PKT",
    "ANGLE_PERIOD_NS",
    "N_PW_MODES",
    "PacketError",
    "IncompleteTransfer",
    "RfPktHdr",
    "datagram",
    "make_datagrams",
    "n_pw_fps",
    "FramePacer",
    "PacerStats",
    "packets_per_angle",
    "send_frame",
    "ReceivedAngle",
    "ReceivedFrame",
    "AngleAssembler",
    "ProbeReceiver",
]

#: ``us::kRfMagic`` — 'USRF' in network byte order.
MAGIC = 0x55535246
#: ``us::kRfVersion``.
VERSION = 1
#: ``us::kRfHdrLen``.
HEADER_BYTES = 32
#: IPv4 + UDP on a 1,500 B MTU: 1,500 − 20 − 8.
UDP_PAYLOAD_MAX = 1472
#: ``us::kRfDataMax`` — 1,472 − 32. No jumbo frames.
MAX_PAYLOAD_BYTES = 1_440
SAMPLE_BYTES = 2
#: One angle at the fabric slice: ``n_ax`` = 1,792 of the 2,176-sample record.
N_AX = 1_792
N_EL = 128
ANGLE_BYTES = N_AX * N_EL * SAMPLE_BYTES                  # 458,752
#: Ring refill granularity per channel — derived, never on the wire.
SLAB_ROWS = 128
PROBE_PORT = 15000

#: ``us::kFlagFrameEnd`` / ``us::kFlagLastPkt``.
FLAG_FRAME_END = 1 << 0
FLAG_LAST_PKT = 1 << 1

#: 25.17 M sample-channels per angle / (16 lanes x 100 MHz) = 15.73 ms.
ANGLE_PERIOD_NS = 15_730_000
#: Frame rate derived from the angle slot, not assumed (ADR-0002 / datapath doc).
N_PW_MODES = (1, 3, 5)

_HEADER = struct.Struct(">IHHIBBHHHIHHI")

assert _HEADER.size == HEADER_BYTES, _HEADER.size


def packets_per_angle(n_ax: int, n_el: int,
                      max_payload: int = MAX_PAYLOAD_BYTES) -> int:
    """Datagram count for one angle: ``ceil(n_ax·n_el·2 / max_payload)``."""
    total = int(n_ax) * int(n_el) * SAMPLE_BYTES
    return -(-total // int(max_payload))


#: ``us::kPktPerAngle`` at the fabric geometry: ceil(458,752 / 1,440) = 319.
DATAGRAMS_PER_ANGLE = packets_per_angle(N_AX, N_EL)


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


# ---------------------------------------------------------------------- header
@dataclass(frozen=True, slots=True)
class RfPktHdr:
    """One datagram's 32-byte header, validated against ``us::RfPktHdr`` v1.

    Field names and widths are the C++ struct's, so a diff between this class and
    ``sw/hps/app/udp_ingest.hpp`` is readable without a translation table.
    """

    frame_seq: int
    angle: int
    n_pw: int
    pkt_index: int
    payload_len: int
    byte_offset: int
    n_ax: int
    n_el: int
    flags: int = 0
    pkt_count: int = 0        # 0 = derive from n_ax/n_el (encoding convenience)
    reserved: int = 0

    def __post_init__(self) -> None:
        if not 0 <= self.frame_seq <= 0xFFFFFFFF:
            raise PacketError(f"frame_seq {self.frame_seq} does not fit u32")
        if self.n_pw not in N_PW_MODES:
            raise PacketError(f"n_pw must be one of {N_PW_MODES}, got {self.n_pw}")
        if not 0 <= self.angle < self.n_pw:
            raise PacketError(f"angle {self.angle} outside 0..{self.n_pw - 1}")
        if not 1 <= self.n_ax <= 0xFFFF:
            raise PacketError(f"n_ax {self.n_ax} does not fit u16")
        if not 1 <= self.n_el <= 0xFFFF:
            raise PacketError(f"n_el {self.n_el} does not fit u16")
        if not self.byte_offset % SAMPLE_BYTES == 0:
            raise PacketError(
                f"byte_offset {self.byte_offset} is not a whole int16 sample")
        if not 0 <= self.byte_offset <= 0xFFFFFFFF:
            raise PacketError(f"byte_offset {self.byte_offset} does not fit u32")
        if not 0 < self.payload_len <= MAX_PAYLOAD_BYTES:
            raise PacketError(
                f"payload_len {self.payload_len} outside 1..{MAX_PAYLOAD_BYTES}")
        if self.byte_offset + self.payload_len > self.total_bytes:
            raise PacketError(
                f"chunk {self.byte_offset}+{self.payload_len} runs past the "
                f"{self.total_bytes}-byte angle buffer")
        want = self.total_packets
        if self.pkt_count:
            if self.pkt_count != want:
                raise PacketError(
                    f"pkt_count {self.pkt_count} disagrees with n_ax/n_el "
                    f"({want})")
        else:
            object.__setattr__(self, "pkt_count", want)   # frozen dataclass
        if not 0 <= self.pkt_index < self.pkt_count:
            raise PacketError(
                f"pkt_index {self.pkt_index} outside 0..{self.pkt_count - 1}")
        if not 0 <= self.flags <= 0xFFFF:
            raise PacketError(f"flags {self.flags} does not fit u16")
        if self.reserved != 0:
            raise PacketError(f"reserved word {self.reserved} must be zero")

    # -- wire -------------------------------------------------------------------
    def pack(self) -> bytes:
        return _HEADER.pack(
            MAGIC, VERSION, self.flags, self.frame_seq, self.angle, self.n_pw,
            self.pkt_index, self.pkt_count, self.payload_len, self.byte_offset,
            self.n_ax, self.n_el, self.reserved,
        )

    @classmethod
    def unpack_header(cls, buf: bytes | bytearray | memoryview) -> "RfPktHdr":
        """Parse a header without requiring the payload to be present."""
        if len(buf) < HEADER_BYTES:
            raise PacketError(f"datagram is {len(buf)} B, header needs {HEADER_BYTES}")
        (magic, version, flags, frame_seq, angle, n_pw, pkt_index, pkt_count,
         payload_len, byte_offset, n_ax, n_el, reserved) = _HEADER.unpack_from(buf, 0)
        if magic != MAGIC:
            raise PacketError(f"bad magic 0x{magic:08X}, expected 0x{MAGIC:08X}")
        if version != VERSION:
            raise PacketError(f"unsupported version {version}")
        return cls(
            frame_seq=frame_seq, angle=angle, n_pw=n_pw, pkt_index=pkt_index,
            pkt_count=pkt_count, payload_len=payload_len, byte_offset=byte_offset,
            n_ax=n_ax, n_el=n_el, flags=flags, reserved=reserved,
        )

    @classmethod
    def unpack(cls, buf: bytes | bytearray | memoryview) -> "RfPktHdr":
        """Parse a complete datagram and check its length against the header."""
        h = cls.unpack_header(buf)
        if len(buf) != HEADER_BYTES + h.payload_len:
            raise PacketError(
                f"datagram is {len(buf)} B, header declares "
                f"{HEADER_BYTES + h.payload_len} B")
        return h

    # -- derived ----------------------------------------------------------------
    @property
    def total_bytes(self) -> int:
        """Size of the whole angle buffer, all rows."""
        return self.n_ax * self.row_bytes

    @property
    def row_bytes(self) -> int:
        """Bytes in one sample-major depth row: ``n_el`` contiguous int16."""
        return SAMPLE_BYTES * self.n_el

    @property
    def total_packets(self) -> int:
        """``us::kPktPerAngle`` for this geometry."""
        return packets_per_angle(self.n_ax, self.n_el)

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
        span = self.byte_in_row + self.payload_len
        return -(-span // self.row_bytes)

    @property
    def slab_index(self) -> int:
        """128-row slab containing the first payload byte (ring refill granularity)."""
        return self.sample_offset // SLAB_ROWS

    @property
    def is_last(self) -> bool:
        """Last datagram of this angle (``kFlagLastPkt``)."""
        return bool(self.flags & FLAG_LAST_PKT)

    @property
    def is_frame_end(self) -> bool:
        """Last angle of the frame (``kFlagFrameEnd``)."""
        return bool(self.flags & FLAG_FRAME_END)


def datagram(header: RfPktHdr, payload: bytes | bytearray | memoryview) -> bytes:
    """Concatenate a header and its payload, checking the declared length."""
    if len(payload) != header.payload_len:
        raise PacketError(
            f"payload is {len(payload)} B, header declares {header.payload_len} B")
    return header.pack() + bytes(payload)


# -------------------------------------------------------------------- transmit
def make_datagrams(samples, *, frame_seq: int, angle: int, n_pw: int,
                   max_payload: int = MAX_PAYLOAD_BYTES,
                   frame_end: bool | None = None) -> list[bytes]:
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
    if frame_end is None:
        frame_end = angle == n_pw - 1
    raw = a.tobytes()
    count = packets_per_angle(n_ax, n_el, max_payload)

    out: list[bytes] = []
    off = 0
    index = 0
    while off < len(raw):
        n = min(max_payload, len(raw) - off)
        last = index == count - 1
        flags = 0
        if last:
            flags |= FLAG_LAST_PKT
        if frame_end:
            flags |= FLAG_FRAME_END
        h = RfPktHdr(
            frame_seq=frame_seq, angle=angle, n_pw=n_pw, pkt_index=index,
            pkt_count=count, payload_len=n, byte_offset=off, n_ax=n_ax,
            n_el=n_el, flags=flags,
        )
        out.append(h.pack() + raw[off:off + n])
        off += n
        index += 1
    return out


# ---------------------------------------------------------------------- pacing
def n_pw_fps(n_angles: int) -> float:
    """Compounded frame rate for a mode, derived from the angle slot."""
    if n_angles not in N_PW_MODES:
        raise ValueError(f"N_pw must be one of {N_PW_MODES}, got {n_angles}")
    return 1e9 / (n_angles * ANGLE_PERIOD_NS)


#: Per-angle pacing locked by the production gate-on soak (ADR-0002 A6/A7). The
#: 15.73 ms slot is the raw DAS compute floor; on the A4 the 768 KiB
#: accumulator does not fit in 337.5 KiB of M10K, so every angle pays an F2S
#: DDR3 round trip. The overlapped schedule runs that round trip with the DAS row, and the
#: deployed bitstream measures 57.5 / 19.34 / 11.19 FPS (17.4 / 51.7 /
#: 89.4 ms per compounded frame), i.e. 17.4 / 17.23 / 17.88 ms per angle.
#: These slots are integer millisecond floors 3-6 % above that, each verified
#: by a 180 s gate-on soak with 0 arm_refused, 0 stale and 0 drops, so the
#: sender is never the bottleneck.
SILICON_ANGLE_PERIOD_NS = {1: 18_000_000, 3: 18_000_000, 5: 19_000_000}


def silicon_angle_period_ns(n_angles: int) -> int:
    """Per-angle pacing at the measured A4 compounding ceiling."""
    try:
        return SILICON_ANGLE_PERIOD_NS[int(n_angles)]
    except KeyError:
        raise ValueError(
            f"N_pw must be one of {N_PW_MODES}, got {n_angles}") from None


def silicon_n_pw_fps(n_angles: int) -> float:
    """Compounded frame rate at the silicon per-angle slot, not the compute floor."""
    return 1e9 / (n_angles * silicon_angle_period_ns(n_angles))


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

    ``slot = frame_seq * n_pw + angle`` and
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

    def slot_of(self, frame_seq: int, angle: int = 0) -> int:
        if not 0 <= angle < self.n_angles:
            raise ValueError(f"angle {angle} outside 0..{self.n_angles - 1}")
        return frame_seq * self.n_angles + angle

    def wait_angle(self, frame_seq: int, angle: int) -> int:
        """Block until this angle's slot; return its lateness in ns."""
        return self.wait_slot(self.slot_of(frame_seq, angle))

    def wait_frame(self, frame_seq: int) -> int:
        """Block until the first slot of a frame; return its lateness in ns."""
        return self.wait_slot(self.slot_of(frame_seq, 0))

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


def send_frame(sock, address, samples, *, frame_seq: int = 0, pacer=None,
               max_payload: int = MAX_PAYLOAD_BYTES, burst: int | None = None,
               burst_gap_s: float = 0.0) -> int:
    """Stream a ``(n_pw, n_ax, n_el)`` int16 frame; return bytes sent.

    ``N_pw`` is the angle count, and the packet header carries it: the receiver
    checks it against ``us::kMaxAngles`` and its own frame slots. Pacing is per
    angle, before the angle's datagrams leave, so the receiver sees the same
    inter-angle spacing the fabric will. ``burst``/``burst_gap_s`` add a
    scheduling point every ``burst`` datagrams; the default of ``None`` sends at
    full line rate, which is what the HPS ``recvmmsg()`` path is sized for, while
    a userspace reference receiver needs the gap to avoid overrunning a socket
    buffer.
    """
    a = np.asarray(samples)
    if a.ndim != 3:
        raise ValueError(f"samples must be (n_pw, n_ax, n_el), got {a.shape}")
    n_pw = a.shape[0]
    if n_pw not in N_PW_MODES:
        raise ValueError(f"N_pw must be one of {N_PW_MODES}, got {n_pw}")
    if pacer is not None and pacer.n_angles != n_pw:
        raise ValueError(
            f"pacer schedules {pacer.n_angles} angles, frame has {n_pw}")
    if burst is not None and burst < 1:
        raise ValueError(f"burst must be a positive datagram count, got {burst}")
    sent = 0
    for i in range(n_pw):
        if pacer is not None:
            pacer.wait_angle(frame_seq, i)
        for k, dg in enumerate(make_datagrams(
                a[i], frame_seq=frame_seq, angle=i, n_pw=n_pw,
                max_payload=max_payload)):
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

    frame_seq: int
    angle: int
    n_pw: int
    n_el: int
    n_ax: int
    samples: np.ndarray                     # (n_ax, n_el) int16, sample-major
    datagrams: int = 0
    duplicates: int = 0
    out_of_order: int = 0
    missing: list[tuple[int, int]] = field(default_factory=list)

    @property
    def complete(self) -> bool:
        return not self.missing

    @property
    def bytes_missing(self) -> int:
        return sum(n for _, n in self.missing)

    def require_complete(self) -> "ReceivedAngle":
        if self.missing:
            raise IncompleteTransfer(
                f"frame {self.frame_seq} angle {self.angle}", self.missing)
        return self


@dataclass
class ReceivedFrame:
    """All angles of one frame, in angle order."""

    frame_seq: int
    n_pw: int
    samples: np.ndarray                     # (n_pw, n_ax, n_el) int16
    per_angle: list[ReceivedAngle]

    @property
    def complete(self) -> bool:
        return len(self.per_angle) == self.n_pw and all(
            a.complete for a in self.per_angle)

    @property
    def missing(self) -> dict[int, list[tuple[int, int]]]:
        return {a.angle: a.missing for a in self.per_angle if a.missing}

    @property
    def absent(self) -> list[int]:
        """Angle indices that never arrived at all."""
        seen = {a.angle for a in self.per_angle}
        return [i for i in range(self.n_pw) if i not in seen]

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
                f"frame {self.frame_seq}: angle(s) {self.absent} never arrived", [])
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
        self._header: RfPktHdr | None = None
        self._buf: bytearray | None = None
        self._spans: list[tuple[int, int]] = []
        self._covered = 0
        self._high_water = 0
        self.datagrams = 0
        self.duplicates = 0
        self.out_of_order = 0

    @property
    def header(self) -> RfPktHdr | None:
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

    def add(self, header: RfPktHdr,
            payload: bytes | bytearray | memoryview) -> RfPktHdr:
        if len(payload) != header.payload_len:
            raise PacketError(
                f"payload is {len(payload)} B, header declares "
                f"{header.payload_len} B")
        if self._header is None:
            self._header = header
            self._buf = bytearray(header.total_bytes)
        else:
            ref = self._header
            for name in ("frame_seq", "angle", "n_pw", "n_el", "n_ax"):
                if getattr(header, name) != getattr(ref, name):
                    raise PacketError(
                        f"{name} {getattr(header, name)} does not match "
                        f"{getattr(ref, name)} for this angle")
        assert self._buf is not None
        start = header.byte_offset
        end = start + header.payload_len
        self._buf[start:end] = payload
        if start >= self._high_water:
            # In-order and never seen: no overlap is possible, so the common path
            # is O(1). A gap is left in place; a later chunk fills and merges it.
            if self._spans and start == self._spans[-1][1]:
                self._spans[-1] = (self._spans[-1][0], end)
            else:
                self._spans.append((start, end))
            self._covered += header.payload_len
        else:
            overlap = sum(max(0, min(e, end) - max(s, start))
                          for s, e in self._spans)
            if overlap == header.payload_len:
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
            frame_seq=h.frame_seq, angle=h.angle, n_pw=h.n_pw,
            n_el=h.n_el, n_ax=h.n_ax,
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

    def recv_angle(self, *, frame_seq: int | None = None,
                   angle: int | None = None,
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
            h = RfPktHdr.unpack(dg)
            if frame_seq is not None and h.frame_seq != frame_seq:
                continue
            if angle is not None and h.angle != angle:
                continue
            asm.add(h, dg[HEADER_BYTES:])
        return asm.result()

    def recv_frame(self, *, frame_seq: int | None = None,
                   timeout: float | None = None) -> ReceivedFrame:
        """Collect every angle of one frame, keyed by (frame_seq, angle)."""
        deadline = time.monotonic() + (self.timeout if timeout is None else timeout)
        asm: dict[tuple[int, int], AngleAssembler] = {}
        want_frame = frame_seq
        n_pw = 0
        while True:
            if asm:
                complete = (
                    n_pw > 0
                    and all((want_frame, i) in asm and asm[(want_frame, i)].complete
                            for i in range(n_pw))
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
            h = RfPktHdr.unpack(dg)
            if want_frame is not None and h.frame_seq != want_frame:
                continue
            if want_frame is None:
                want_frame = h.frame_seq
            if n_pw == 0:
                n_pw = h.n_pw
            elif h.n_pw != n_pw and h.frame_seq == want_frame:
                raise PacketError(
                    f"frame {h.frame_seq}: n_pw changed {n_pw} -> {h.n_pw}")
            asm.setdefault((h.frame_seq, h.angle), AngleAssembler()).add(
                h, dg[HEADER_BYTES:])

        if want_frame is None or n_pw == 0:
            raise IncompleteTransfer(f"frame {frame_seq}: no datagrams arrived", [])
        parts: list[ReceivedAngle] = []
        for i in range(n_pw):
            a = asm.get((want_frame, i))
            if a is not None:
                parts.append(a.result())
        if not parts:
            raise IncompleteTransfer(f"frame {want_frame}: no datagrams arrived", [])
        n_el = parts[0].n_el
        n_ax = parts[0].n_ax
        samples = np.zeros((n_pw, n_ax, n_el), np.int16)
        for p in parts:
            if p.n_el != n_el or p.n_ax != n_ax:
                raise PacketError(
                    f"frame {want_frame} angle {p.angle} is "
                    f"({p.n_ax}, {p.n_el}), expected ({n_ax}, {n_el})")
            samples[p.angle] = p.samples
        return ReceivedFrame(frame_seq=want_frame, n_pw=n_pw, samples=samples,
                             per_angle=parts)


# ------------------------------------------------------------------ self-test
def _loopback_self_test(n_angles: int, frame: int = 0) -> int:
    """Stream one frame through 127.0.0.1 and report what came back."""
    from host import ref_fixed as fx
    from host.dataset import Dataset, open_zea

    carotid = Path("data/tue_carotid/7_long_bifur_R_0000.hdf5")
    picmus = Path("data/picmus/contrast_speckle_expe_dataset_rf.hdf5")
    mode_deg = {1: (0.0,), 3: (-3.6, 0.0, 3.6), 5: (-7.2, -3.6, 0.0, 3.6, 7.2)}
    want = mode_deg[n_angles]
    if carotid.exists():
        ds = open_zea(carotid, frame=frame).slice_samples(N_AX)
        near = lambda deg: int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))  # noqa: E731
        ds = ds.select_angles([near(d) for d in want])
        source = f"{carotid.name} frame {frame}"
    elif picmus.exists():
        ds = open_zea(picmus, frame=frame)
        near = lambda deg: int(np.argmin(np.abs(np.degrees(ds.angles) - deg)))  # noqa: E731
        ds = ds.select_angles([near(d) for d in want]).slice_samples(N_AX)
        source = picmus.name
    else:
        rng = np.random.default_rng(20261118)
        ds = Dataset(
            name="synthetic-probe", probe="synthetic", fs=31.25e6, fc=7.8125e6,
            c=1540.0,
            element_x=(np.arange(N_EL) - (N_EL - 1) / 2) * 0.3e-3,
            angles=np.radians(want),
            t0_delays=np.zeros((n_angles, N_EL)),
            initial_times=np.zeros(n_angles),
            samples=rng.integers(-20000, 20000, (n_angles, N_AX, N_EL), dtype=np.int16),
        )
        source = "synthetic"
    rf = fx.quantize_rf_int16(ds.samples)

    with ProbeReceiver() as rx:
        box: dict[str, ReceivedFrame] = {}

        def run() -> None:
            box["frame"] = rx.recv_frame(frame_seq=frame, timeout=10.0)

        worker = threading.Thread(target=run, daemon=True)
        worker.start()
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as tx:
            tx.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 8 << 20)
            pacer = FramePacer(n_angles)
            t0 = time.perf_counter()
            sent = send_frame(tx, rx.address, rf, frame_seq=frame, pacer=pacer,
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
    print(f"datagrams         {got.datagrams} ({got.datagrams // n_angles} per angle, "
          f"{DATAGRAMS_PER_ANGLE} expected), {sent} B on the wire")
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
    print(f"wire format       RfPktHdr v{VERSION}, {HEADER_BYTES} B header + "
          f"{MAX_PAYLOAD_BYTES} B payload = {UDP_PAYLOAD_MAX} B UDP")
    print(f"angle             {N_AX} x {N_EL} int16 = {ANGLE_BYTES} B -> "
          f"{DATAGRAMS_PER_ANGLE} datagrams")
    for mode in N_PW_MODES:
        print(f"N_pw={mode}: {n_pw_fps(mode):.2f} FPS, "
              f"{mode * ANGLE_PERIOD_NS / 1e6:.2f} ms per frame, "
              f"{mode * DATAGRAMS_PER_ANGLE} datagrams per frame")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
