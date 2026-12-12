# SPDX-License-Identifier: GPL-2.0-only
"""Host-side codec for the `us_daemon` display protocol.

Everything here mirrors ``sw/include/us_display_proto.h``; that header is the
contract and this module is the only place on the host that knows the byte
layout. The structs are packed and travel in **network byte order**, the pixel
payload is ``uint8[256][768]``, z-major (``pixel(x, z) == payload[z*256 + x]``),
and Q10.6 metrics are signed 1/64 mm (or mm/s).

Two transports share the record format:

* TCP :7000 - a record is written verbatim, so a reader is a byte stream that
  resynchronises on ``USDP``.
* UDP - the record is cut into 32-byte ``USDU`` chunk headers plus 1,440 bytes,
  137 datagrams, reassembled by ``byte_offset``.

The reader thread in ``host/view.py`` never accumulates frames: it keeps one
latest record behind a lock, so a slow GUI cannot back-pressure the daemon.
"""

from __future__ import annotations

import dataclasses
import socket
import struct
import zlib
from collections.abc import Iterator

# --------------------------------------------------------------------------- #
# Wire constants (us_display_proto.h)
# --------------------------------------------------------------------------- #
FRAME_MAGIC = 0x55534450  # 'USDP'
FRAME_VERSION = 1
WIDTH = 256
HEIGHT = 768
PIX_BYTES = WIDTH * HEIGHT
HDR_LEN = 96
RECORD_BYTES = HDR_LEN + PIX_BYTES

CTRL_MAGIC = 0x55534350  # 'USCP'
CTRL_VERSION = 1
CTRL_LEN = 80
CTRL_SET = 1
CTRL_ACK = 2

CHUNK_MAGIC = 0x55534455  # 'USDU'
CHUNK_VERSION = 1
CHUNK_LEN = 32
UDP_PAYLOAD_MAX = 1472
UDP_DATA_MAX = UDP_PAYLOAD_MAX - CHUNK_LEN
UDP_CHUNKS = (RECORD_BYTES + UDP_DATA_MAX - 1) // UDP_DATA_MAX
CHUNK_FLAG_LAST = 1 << 0

# Tracker flags (low 8 bits are on the wire).
TRACK_ANT_FOUND = 1 << 0
TRACK_POST_FOUND = 1 << 1
TRACK_LOW_CONTRAST = 1 << 2
TRACK_ROI_INVALID = 1 << 3
TRACK_HOLDOVER = 1 << 4
TRACK_MOTION_VALID = 1 << 5
TRACK_SCAN_LATE = 1 << 6
TRACK_DUPLICATE = 1 << 7

# Frame status flags (daemon-derived).
FLAG_TELEMETRY_VALID = 1 << 0
FLAG_DEBUG_X2 = 1 << 1
FLAG_FRAME_INCOMPLETE = 1 << 2
FLAG_TRACKER_LOST = 1 << 3
FLAG_STALE_RF = 1 << 4
FLAG_ARM_GATE = 1 << 5   # ADR-0004: a stalled sender exports nothing

# Control ACK flags.
ACK_OK = 1 << 0
ACK_BAD_FIELD = 1 << 1
ACK_NO_SHARED = 1 << 2
ACK_ROI_INVALID = 1 << 3
ACK_STALE = 1 << 4
ACK_ARM_GATE = 1 << 5

N_PW_MODES = (1, 3, 5)
ANGLES_MAX = 5
Q6 = 1.0 / 64.0

# --------------------------------------------------------------------------- #
# Struct formats. Built from the field list and checked against the header's
# own static asserts, so a layout change on either side fails loudly.
# --------------------------------------------------------------------------- #
_KIND = {"u8": "B", "u16": "H", "u32": "I", "i32": "i"}


def _make(fields):
    fmt = ">" + "".join(_KIND[k] for _, k in fields)
    return struct.Struct(fmt), tuple(name for name, _ in fields)


# Field order is the C struct's, field by field, so the two cannot drift
# silently: the size assert below is the same 96/80/32 the firmware asserts.
_FRAME_SPEC = [
    ("magic", "u32"), ("version", "u16"), ("hdr_len", "u16"),
    ("frame_seq", "u32"), ("width", "u16"), ("height", "u16"),
    ("angle_mask", "u32"),
    ("n_pw", "u8"), ("log_mode", "u8"), ("debug_x2", "u8"),
    ("tracker_flags", "u8"),
    ("peak_env", "u32"), ("drops", "u32"),
    ("lumen_diameter_q6", "i32"), ("ant_depth_q6", "i32"),
    ("post_depth_q6", "i32"), ("wall_vel_q6", "i32"),
    ("lumen_vel_q6", "i32"),
    ("jitter_us_last", "u32"), ("jitter_us_mean", "u32"),
    ("jitter_us_max", "u32"), ("frames_missed", "u32"),
    ("quality_q8", "u32"), ("payload_bytes", "u32"),
    ("payload_crc32", "u32"), ("telemetry_frame_seq", "u32"),
    ("scan_us", "u32"), ("flags", "u32"), ("reserved0", "u32"),
]
FRAME_STRUCT, _FRAME_FIELDS = _make(_FRAME_SPEC)
assert FRAME_STRUCT.size == HDR_LEN, FRAME_STRUCT.size

_CTRL_HEAD = [
    ("magic", "u32"), ("version", "u16"), ("type", "u16"),
    ("len", "u16"), ("flags", "u16"), ("log_ref_peak", "u32"),
    ("seq", "u16"),
    ("n_pw", "u8"), ("gain_shift", "u8"), ("debug_x2", "u8"),
    ("roi_xstep", "u8"), ("roi_smooth", "u8"), ("reserved0", "u8"),
    ("roi_x0", "u16"), ("roi_x1", "u16"), ("roi_z0", "u16"),
    ("roi_z1", "u16"), ("roi_ant0", "u16"), ("roi_ant1", "u16"),
    ("roi_post0", "u16"), ("roi_post1", "u16"), ("roi_min_span", "u16"),
    ("roi_max_span", "u16"), ("roi_min_contrast_q8", "u16"),
    ("reserved1", "u16"),
]
_CTRL_SPEC = (_CTRL_HEAD + [("theta_q21", "i32")] * ANGLES_MAX
              + [("reserved2", "u32")] * 3)
CTRL_STRUCT, _CTRL_FIELDS = _make(_CTRL_SPEC)
assert CTRL_STRUCT.size == CTRL_LEN, CTRL_STRUCT.size

# Tracker ROI profiles measured on the real carotid acquisition. The wall
# windows are here, not only the outer rectangle: a control SET that moved the
# box but left the windows behind would lock on the wrong peak. The outer
# rectangle comes from the caller's --roi. Kept in step with
# `wall_tracker_carotid_defaults()`.
CAROTID_ROI_ALIGNED = dict(
    roi_ant0=135, roi_ant1=178,        # 10.3 .. 11.9 mm
    roi_post0=195, roi_post1=255,      # 12.6 .. 15.0 mm
    roi_min_span=40, roi_max_span=160,
    roi_min_contrast_q8=320,
)
CAROTID_ROI_LEGACY = dict(
    roi_ant0=143, roi_ant1=165,        # pre-align-t0 geometry
    roi_post0=190, roi_post1=235,
    roi_min_span=40, roi_max_span=137,
    roi_min_contrast_q8=320,
)


def windows_for(align_t0: bool = True) -> dict:
    """The tracker wall windows that match the streamed RF geometry.

    ``--align-t0`` (default since 2026-11-26) moves the posterior wall from
    ~13.9 to ~14.4 mm, so the aligned windows differ from the legacy ones.
    The outer ROI rectangle is not part of this set; the caller owns it.
    """
    return dict(CAROTID_ROI_ALIGNED if align_t0 else CAROTID_ROI_LEGACY)


_CHUNK_SPEC = [
    ("magic", "u32"), ("version", "u16"), ("flags", "u16"),
    ("frame_seq", "u32"), ("record_bytes", "u32"), ("byte_offset", "u32"),
    ("chunk_index", "u16"), ("chunk_count", "u16"),
    ("chunk_bytes", "u16"), ("hdr_len", "u16"), ("reserved", "u32"),
]
CHUNK_STRUCT, CHUNK_FIELDS = _make(_CHUNK_SPEC)
assert CHUNK_STRUCT.size == CHUNK_LEN, CHUNK_STRUCT.size


def crc32_ieee(data: bytes | bytearray | memoryview) -> int:
    """IEEE 802.3 CRC-32, the same one the daemon puts in payload_crc32."""
    return zlib.crc32(data) & 0xFFFFFFFF


@dataclasses.dataclass
class FrameHeader:
    """One 96-byte display record header, already byte-swapped."""

    magic: int = FRAME_MAGIC
    version: int = FRAME_VERSION
    hdr_len: int = HDR_LEN
    frame_seq: int = 0
    width: int = WIDTH
    height: int = HEIGHT
    angle_mask: int = 0
    n_pw: int = 1
    log_mode: int = 0
    debug_x2: int = 0
    tracker_flags: int = 0
    peak_env: int = 0
    drops: int = 0
    lumen_diameter_q6: int = 0
    ant_depth_q6: int = 0
    post_depth_q6: int = 0
    wall_vel_q6: int = 0
    lumen_vel_q6: int = 0
    jitter_us_last: int = 0
    jitter_us_mean: int = 0
    jitter_us_max: int = 0
    frames_missed: int = 0
    quality_q8: int = 0
    payload_bytes: int = PIX_BYTES
    payload_crc32: int = 0
    telemetry_frame_seq: int = 0
    scan_us: int = 0
    flags: int = 0
    reserved0: int = 0

    # -- codec -------------------------------------------------------------
    @classmethod
    def from_bytes(cls, buf: bytes | bytearray | memoryview) -> "FrameHeader":
        if len(buf) != HDR_LEN:
            raise ValueError(f"frame header must be {HDR_LEN} bytes, got {len(buf)}")
        return cls(*FRAME_STRUCT.unpack(bytes(buf)))

    def to_bytes(self) -> bytes:
        return FRAME_STRUCT.pack(*(getattr(self, f) for f in _FRAME_FIELDS))

    # -- validation --------------------------------------------------------
    def valid(self) -> bool:
        return (
            self.magic == FRAME_MAGIC
            and self.version == FRAME_VERSION
            and self.hdr_len == HDR_LEN
            and self.width == WIDTH
            and self.height == HEIGHT
            and self.payload_bytes == PIX_BYTES
        )

    def payload_ok(self, payload: bytes | bytearray | memoryview) -> bool:
        return len(payload) == PIX_BYTES and crc32_ieee(payload) == self.payload_crc32

    # -- decoded values ----------------------------------------------------
    @property
    def lumen_diameter_mm(self) -> float:
        return self.lumen_diameter_q6 * Q6

    @property
    def ant_depth_mm(self) -> float:
        return self.ant_depth_q6 * Q6

    @property
    def post_depth_mm(self) -> float:
        return self.post_depth_q6 * Q6

    @property
    def wall_velocity_mm_s(self) -> float:
        return self.wall_vel_q6 * Q6

    @property
    def lumen_velocity_mm_s(self) -> float:
        return self.lumen_vel_q6 * Q6

    @property
    def scale_db_per_lsb(self) -> float:
        return 0.235 if self.log_mode == 0 else 0.47

    @property
    def telemetry_valid(self) -> bool:
        return bool(self.flags & FLAG_TELEMETRY_VALID)

    @property
    def stale_rf(self) -> bool:
        return bool(self.flags & FLAG_STALE_RF)

    @property
    def arm_gate(self) -> bool:
        """ADR-0004: this frame ran only after a completed RF frame."""
        return bool(self.flags & FLAG_ARM_GATE)

    @property
    def tracker_lost(self) -> bool:
        return bool(self.flags & FLAG_TRACKER_LOST)

    @property
    def has_walls(self) -> bool:
        need = TRACK_ANT_FOUND | TRACK_POST_FOUND
        return (self.tracker_flags & need) == need

    def summary(self) -> dict:
        """Flat dict for a HUD, a log line or a test."""
        return {
            "frame_seq": self.frame_seq,
            "n_pw": self.n_pw,
            "angle_mask": self.angle_mask,
            "peak_env": self.peak_env,
            "scan_us": self.scan_us,
            "drops": self.drops,
            "frames_missed": self.frames_missed,
            "tracker_flags": self.tracker_flags,
            "lumen_mm": self.lumen_diameter_mm,
            "ant_mm": self.ant_depth_mm,
            "post_mm": self.post_depth_mm,
            "wall_vel_mm_s": self.wall_velocity_mm_s,
            "telemetry_valid": self.telemetry_valid,
            "stale_rf": self.stale_rf,
        }


@dataclasses.dataclass
class ControlPacket:
    """One 80-byte `us_disp_ctrl`, the SET that a viewer sends to the daemon."""

    magic: int = CTRL_MAGIC
    version: int = CTRL_VERSION
    type: int = CTRL_SET
    len: int = CTRL_LEN
    flags: int = 0
    log_ref_peak: int = 0
    seq: int = 0
    n_pw: int = 1
    gain_shift: int = 0
    debug_x2: int = 0
    roi_xstep: int = 2
    roi_smooth: int = 7
    reserved0: int = 0
    # Must match wall_tracker_carotid_defaults() (sw/core1/wall_tracker.c):
    # the carotid strip measured on the real, t0-aligned acquisition,
    # 10.3..16.5 mm. display.windows_for(False) carries the legacy set.
    roi_x0: int = 120
    roi_x1: int = 151
    roi_z0: int = 135
    roi_z1: int = 295
    roi_ant0: int = 135
    roi_ant1: int = 178
    roi_post0: int = 195
    roi_post1: int = 255
    roi_min_span: int = 40
    roi_max_span: int = 160
    roi_min_contrast_q8: int = 320
    reserved1: int = 0
    theta_q21: tuple = (0, 0, 0, 0, 0)
    reserved2: tuple = (0, 0, 0)

    def __post_init__(self) -> None:
        if len(self.theta_q21) != ANGLES_MAX:
            raise ValueError(f"theta_q21 must have {ANGLES_MAX} entries")
        if len(self.reserved2) != 3:
            raise ValueError("reserved2 must have 3 entries")

    def to_bytes(self) -> bytes:
        return CTRL_STRUCT.pack(
            self.magic, self.version, self.type, self.len, self.flags,
            self.log_ref_peak, self.seq, self.n_pw, self.gain_shift,
            self.debug_x2, self.roi_xstep, self.roi_smooth, self.reserved0,
            self.roi_x0, self.roi_x1, self.roi_z0, self.roi_z1,
            self.roi_ant0, self.roi_ant1, self.roi_post0, self.roi_post1,
            self.roi_min_span, self.roi_max_span, self.roi_min_contrast_q8,
            self.reserved1, *self.theta_q21, *self.reserved2,
        )

    @classmethod
    def from_bytes(cls, buf: bytes | bytearray | memoryview) -> "ControlPacket":
        if len(buf) != CTRL_LEN:
            raise ValueError(f"control packet must be {CTRL_LEN} bytes, got {len(buf)}")
        vals = CTRL_STRUCT.unpack(bytes(buf))
        head, thetas, res2 = vals[:25], vals[25:30], vals[30:33]
        return cls(*head, theta_q21=tuple(thetas), reserved2=tuple(res2))

    @property
    def ack_ok(self) -> bool:
        return bool(self.flags & ACK_OK) and not (self.flags & ACK_BAD_FIELD)

    @property
    def arm_gate(self) -> bool:
        """ADR-0004 gate active for this daemon connection."""
        return bool(self.flags & ACK_ARM_GATE)

    def acks(self) -> str:
        names = [
            (ACK_OK, "OK"), (ACK_BAD_FIELD, "BAD_FIELD"),
            (ACK_NO_SHARED, "NO_SHARED"), (ACK_ROI_INVALID, "ROI_INVALID"),
            (ACK_STALE, "STALE"), (ACK_ARM_GATE, "ARM_GATE"),
        ]
        hit = [n for bit, n in names if self.flags & bit]
        return "|".join(hit) if hit else f"0x{self.flags:04x}"


@dataclasses.dataclass
class FrameRecord:
    header: FrameHeader
    pixels: bytes

    def __post_init__(self) -> None:
        if len(self.pixels) != PIX_BYTES:
            raise ValueError(f"payload must be {PIX_BYTES} bytes, got {len(self.pixels)}")

    @property
    def crc_ok(self) -> bool:
        return self.header.payload_ok(self.pixels)

    def to_bytes(self) -> bytes:
        return self.header.to_bytes() + self.pixels

    def image(self):
        """``(768, 256)`` uint8 array, row = depth, column = lateral."""
        import numpy as np

        return np.frombuffer(self.pixels, dtype=np.uint8).reshape(HEIGHT, WIDTH)


class RecordReader:
    """Turn a TCP byte stream into records, resynchronising on ``USDP``.

    ``feed()`` accepts arbitrary chunking and returns every complete record it
    could assemble. A record whose header is valid but whose CRC does not match
    is still returned (with ``crc_ok == False``) so the caller can count it
    instead of silently dropping a frame.
    """

    def __init__(self) -> None:
        self._buf = bytearray()
        self.resyncs = 0
        self.bad_headers = 0
        self.bad_crc = 0
        # CTRL_ACKs share the TCP stream with frame records (the daemon sends
        # them under the same write lock, so they never split a record). They
        # are parsed here instead of being counted as a resync.
        self.acks: list[ControlPacket] = []

    def feed(self, data: bytes | bytearray | memoryview) -> Iterator[FrameRecord]:
        self._buf.extend(data)
        magic = FRAME_MAGIC.to_bytes(4, "big")
        ctrl_magic = CTRL_MAGIC.to_bytes(4, "big")

        while True:
            # An ACK at a record boundary is a complete control packet, not a
            # corrupt frame. A partial ACK stays buffered until its tail
            # arrives (never interleaved with a frame by the writer).
            if self._buf[:4] == ctrl_magic:
                if len(self._buf) < CTRL_LEN:
                    return
                try:
                    self.acks.append(
                        ControlPacket.from_bytes(self._buf[:CTRL_LEN]))
                except ValueError:
                    self.bad_headers += 1
                del self._buf[:CTRL_LEN]
                continue
            if len(self._buf) < HDR_LEN:
                return
            if self._buf[:4] != magic:
                # Resynchronise: keep everything after the next magic.
                idx = self._buf.find(magic, 1)
                self.resyncs += 1
                if idx < 0:
                    # Keep the last 3 bytes: a magic can straddle a recv().
                    del self._buf[:-3]
                    return
                del self._buf[:idx]
                continue

            hdr = FrameHeader.from_bytes(self._buf[:HDR_LEN])
            if not hdr.valid():
                self.bad_headers += 1
                # A valid-magic header that fails validation is not a record
                # boundary we can trust; skip this magic and scan again.
                idx = self._buf.find(magic, 1)
                if idx < 0:
                    del self._buf[:-3]
                    return
                del self._buf[:idx]
                continue

            if len(self._buf) < RECORD_BYTES:
                return
            raw = self._buf[:RECORD_BYTES]
            del self._buf[:RECORD_BYTES]

            rec = FrameRecord(hdr, bytes(raw[HDR_LEN:]))
            if not rec.crc_ok:
                self.bad_crc += 1
            yield rec


class TcpDisplay:
    """Blocking TCP display client: read records, send control packets."""

    def __init__(self, host: str = "192.168.10.2", port: int = 7000,
                 timeout: float = 5.0) -> None:
        self._sock = socket.create_connection((host, port), timeout=timeout)
        self._sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        # One 196,800-byte record is larger than the default 208 KiB receive
        # buffer, so a parser that pauses for a millisecond closes the TCP
        # window and throttles the daemon. Ask for 4 MiB; the kernel caps it
        # at net.core.rmem_max (see host/README.md).
        try:
            self._sock.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4 << 20)
        except OSError:
            pass
        self.reader = RecordReader()

    @property
    def socket(self) -> socket.socket:
        return self._sock

    def recv(self, size: int = 1 << 20) -> bytes:
        return self._sock.recv(size)

    def records(self, size: int = 1 << 20) -> Iterator[FrameRecord]:
        data = self.recv(size)
        if not data:
            raise ConnectionError("display stream closed")
        yield from self.reader.feed(data)

    def send_control(self, ctrl: ControlPacket) -> None:
        self._sock.sendall(ctrl.to_bytes())

    def read_control(self, size: int = CTRL_LEN) -> ControlPacket:
        buf = b""
        while len(buf) < size:
            part = self._sock.recv(size - len(buf))
            if not part:
                raise ConnectionError("display stream closed")
            buf += part
        return ControlPacket.from_bytes(buf)

    def close(self) -> None:
        self._sock.close()


class ChunkAssembler:
    """Reassemble one UDP-chunked record (``USDU`` datagrams).

    Offset-based, so a datagram may carry part of the 96-byte header. Only one
    record is tracked at a time: the daemon sends one frame's chunks back to
    back, and a viewer that needs more history can keep completed records.
    """

    def __init__(self) -> None:
        self._buf: bytearray | None = None
        self._frame_seq = 0
        self._have = set()
        self.completed = 0
        self.bad = 0

    def feed(self, datagram: bytes | bytearray | memoryview) -> FrameRecord | None:
        dg = bytes(datagram)
        if len(dg) < CHUNK_LEN:
            self.bad += 1
            return None
        magic, version, flags, frame_seq, record_bytes, off, \
            idx, count, chunk_bytes, hdr_len, _res = CHUNK_STRUCT.unpack(
                dg[:CHUNK_LEN])
        if (magic != CHUNK_MAGIC or version != CHUNK_VERSION
                or hdr_len != CHUNK_LEN or count != UDP_CHUNKS
                or record_bytes != RECORD_BYTES or idx >= count
                or chunk_bytes != len(dg)):
            self.bad += 1
            return None

        if self._buf is None or frame_seq != self._frame_seq:
            self._buf = bytearray(RECORD_BYTES)
            self._frame_seq = frame_seq
            self._have = set()

        body = dg[CHUNK_LEN:]
        end = off + len(body)
        if end > RECORD_BYTES:
            self.bad += 1
            return None
        assert self._buf is not None
        self._buf[off:end] = body
        self._have.add(idx)

        if len(self._have) == count:
            self.completed += 1
            hdr = FrameHeader.from_bytes(self._buf[:HDR_LEN])
            rec = FrameRecord(hdr, bytes(self._buf[HDR_LEN:]))
            self._buf = None
            self._have = set()
            return rec
        return None
