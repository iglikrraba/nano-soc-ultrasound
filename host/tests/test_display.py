"""Wire-codec tests for host/display.py.

The layouts here are the ones `sw/include/us_display_proto.h` static-asserts
(96 / 80 / 32 bytes). A field added on one side without the other fails these
tests before it reaches a board.
"""

from __future__ import annotations

import struct

import pytest

from host import display as d


def _record(seq: int = 7, **kw) -> d.FrameRecord:
    pix = bytes((i * 7 + seq) & 0xFF for i in range(d.PIX_BYTES))
    hdr = d.FrameHeader(frame_seq=seq, payload_crc32=d.crc32_ieee(pix), **kw)
    return d.FrameRecord(hdr, pix)


# --------------------------------------------------------------- layout
def test_struct_sizes_match_the_firmware_asserts():
    assert d.FRAME_STRUCT.size == 96
    assert d.CTRL_STRUCT.size == 80
    assert d.CHUNK_STRUCT.size == 32
    assert d.RECORD_BYTES == 196704
    assert d.UDP_CHUNKS == 137


def test_frame_header_round_trip():
    h = d.FrameHeader(
        frame_seq=3359, angle_mask=0b101, n_pw=3, log_mode=1, tracker_flags=3,
        peak_env=24654, drops=0, lumen_diameter_q6=400, ant_depth_q6=695,
        post_depth_q6=1095, wall_vel_q6=-25, lumen_vel_q6=50,
        jitter_us_last=7, jitter_us_mean=5, jitter_us_max=11,
        frames_missed=2, quality_q8=200, payload_crc32=0xDEADBEEF,
        telemetry_frame_seq=3358, scan_us=47000,
        flags=d.FLAG_TELEMETRY_VALID, reserved0=0,
    )
    raw = h.to_bytes()
    assert raw[0:4] == b"USDP"
    assert d.FrameHeader.from_bytes(raw) == h


def test_control_round_trip_and_offsets():
    c = d.ControlPacket(seq=9, n_pw=5, gain_shift=3, roi_z0=320,
                        roi_z1=620, theta_q21=(1000, -1000, 2000, 0, 0))
    raw = c.to_bytes()
    assert len(raw) == 80
    assert raw[0:4] == b"USCP"
    # theta_q21 starts at byte 48 in the C struct.
    assert struct.unpack(">i", raw[48:52])[0] == 1000
    back = d.ControlPacket.from_bytes(raw)
    assert back.seq == 9 and back.n_pw == 5 and back.roi_z0 == 320
    assert back.theta_q21 == (1000, -1000, 2000, 0, 0)
    assert back.ack_ok is False          # SET carries no ACK bits
    assert back.acks() == "0x0000"


def test_ack_flags_decode():
    c = d.ControlPacket(type=d.CTRL_ACK, flags=d.ACK_OK)
    assert c.ack_ok and c.acks() == "OK"
    c = d.ControlPacket(type=d.CTRL_ACK, flags=d.ACK_BAD_FIELD)
    assert not c.ack_ok
    assert "BAD_FIELD" in c.acks()


# --------------------------------------------------------------- records
def test_record_reader_partial_and_crc():
    rec = _record(11)
    raw = rec.to_bytes()
    rd = d.RecordReader()

    # Feed in awkward chunks: 3 bytes (splits the magic), 93 (splits the
    # header), then the rest.
    out = []
    out += list(rd.feed(raw[:3]))
    out += list(rd.feed(raw[3:96]))
    out += list(rd.feed(raw[96:]))
    assert len(out) == 1
    assert out[0].header.frame_seq == 11
    assert out[0].crc_ok
    assert rd.bad_crc == 0


def test_record_reader_counts_bad_crc_instead_of_dropping():
    rec = _record(12)
    payload = bytearray(rec.pixels)
    payload[0] ^= 0xFF
    raw = rec.header.to_bytes() + bytes(payload)
    rd = d.RecordReader()
    out = list(rd.feed(raw))
    assert len(out) == 1 and not out[0].crc_ok
    assert rd.bad_crc == 1


def test_record_reader_resyncs_after_garbage():
    rec = _record(13)
    rd = d.RecordReader()
    out = list(rd.feed(b"\x00\x11\x22" * 100 + rec.to_bytes()))
    assert len(out) == 1
    assert out[0].header.frame_seq == 13
    assert rd.resyncs >= 1


def test_record_reader_rejects_impossible_header():
    bad = bytearray(_record(14).to_bytes())
    bad[6:8] = struct.pack(">H", 0xFFFF)     # hdr_len
    rd = d.RecordReader()
    out = list(rd.feed(bytes(bad)))
    assert rd.bad_headers >= 1
    # A resync may find the magic inside the (now misaligned) payload; the
    # header check cannot accept it as a valid 96/256/768 record, and any
    # accidental record that does pass fails its CRC.
    assert all(not rec.crc_ok for rec in out)


def test_image_shape_and_orientation():
    rec = _record(3)
    img = rec.image()
    assert img.shape == (768, 256)
    # z-major: pixel (x=2, z=5) is payload[5*256 + 2].
    assert img[5, 2] == rec.pixels[5 * 256 + 2]


# --------------------------------------------------------------- decode
def test_metrics_and_flags():
    h = _record(1, n_pw=3, log_mode=1, tracker_flags=d.TRACK_ANT_FOUND,
                lumen_diameter_q6=400, ant_depth_q6=695, wall_vel_q6=-64,
                peak_env=12345, flags=d.FLAG_TELEMETRY_VALID).header
    assert h.lumen_diameter_mm == 6.25
    assert h.ant_depth_mm == pytest.approx(695 / 64)
    assert h.wall_velocity_mm_s == -1.0
    assert h.scale_db_per_lsb == 0.47
    assert h.telemetry_valid
    assert not h.stale_rf
    assert not h.has_walls        # only ANT_FOUND
    assert h.telemetry_frame_seq == 0
    s = h.summary()
    assert s["n_pw"] == 3 and s["peak_env"] == 12345


def test_stale_rf_flag():
    h = d.FrameHeader(flags=d.FLAG_TELEMETRY_VALID | d.FLAG_STALE_RF)
    assert h.stale_rf and h.telemetry_valid


# --------------------------------------------------------------- UDP chunks
def _chunks(rec: d.FrameRecord, frame_seq: int | None = None):
    raw = rec.to_bytes()
    seq = rec.header.frame_seq if frame_seq is None else frame_seq
    out = []
    for i in range(d.UDP_CHUNKS):
        off = i * d.UDP_DATA_MAX
        body = raw[off:off + d.UDP_DATA_MAX]
        last = i == d.UDP_CHUNKS - 1
        hdr = d.CHUNK_STRUCT.pack(
            d.CHUNK_MAGIC, d.CHUNK_VERSION, d.CHUNK_FLAG_LAST if last else 0,
            seq, d.RECORD_BYTES, off, i, d.UDP_CHUNKS,
            d.CHUNK_LEN + len(body), d.CHUNK_LEN, 0)
        out.append(hdr + body)
    return out


def test_chunk_reassembly_in_order():
    rec = _record(21)
    asm = d.ChunkAssembler()
    done = None
    for dg in _chunks(rec):
        done = asm.feed(dg) or done
    assert done is not None
    assert done.header.frame_seq == 21
    assert done.crc_ok
    assert asm.completed == 1 and asm.bad == 0


def test_chunk_reassembly_out_of_order():
    rec = _record(22)
    asm = d.ChunkAssembler()
    done = None
    for dg in reversed(_chunks(rec)):
        done = asm.feed(dg) or done
    assert done is not None and done.crc_ok


def test_chunk_rejects_wrong_count_and_magic():
    rec = _record(23)
    asm = d.ChunkAssembler()
    dgs = _chunks(rec)
    dgs[0] = b"XXXX" + dgs[0][4:]
    assert asm.feed(dgs[0]) is None and asm.bad == 1

    hdr = bytearray(dgs[1])
    hdr[16:18] = struct.pack(">H", 3)         # chunk_count
    assert asm.feed(bytes(hdr)) is None and asm.bad == 2
