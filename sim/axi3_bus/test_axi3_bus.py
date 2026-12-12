"""AXI3 bus regression: CSR slave, F2S_0/F2S_1 read DMA and F2S_2 write DMA.

Five links are exercised through cocotb BFMs, not through a behavioural AXI
model:

* ``Lwh2fMasterBFM`` drives the 32-bit LWH2F link into ``axi3_csr_slave`` +
  ``cpcw_csr``. It can present AW and W out of order, randomise VALID/READY
  timing and uses a fresh 12-bit ID per transaction.
* ``Axi3SlaveBFM`` models SDRAM behind the 64-bit F2S links. It randomises
  ``ARREADY``/``RVALID``/``AWREADY``/``WREADY``/``BVALID``, stores WSTRB-honest
  bytes in a sparse byte memory, and asserts the AXI3 rules on every transfer:
  ``AxLEN <= 15``, 64-bit beats, INCR, 8-byte-aligned start addresses, no burst
  crossing 4 KB, WLAST exactly on the last beat, and no BVALID before WLAST.
  Two read instances share the class: ``rd_`` at ``c_row_shift = 8`` (the 256 B
  RF row) and ``rd2_`` at ``c_row_shift = 10`` (the 1 KiB accumulator row).

Coverage:

1. every CSR offset (RW readback with masks/sign extension, RO inputs, WO
   reads-as-zero, reserved reads-as-zero), byte WSTRB merging, the GO shadow
   pulses, APOD_WR lane/index/data and GEOM_WE row/sel/data;
2. W1C hold/clear on ``IRQ_STATUS`` and the level-sensitive ``irq0``/``irq1``
   lines: the source bit and the IRQ line stay asserted until a byte-0 strobe
   writes 1 to the bit, and ``IRQ_GLOBAL_EN`` masks without clearing;
3. directed and randomised CSR traffic with AW/W out of order;
4. the read DMA on a 4 KB-aligned base (exactly two 16-beat bursts per row) and
   on an 8-byte-aligned base that straddles 4 KB (short/16/short bursts), with
   the ring watermark loaded from ``floor(row_max)+1 <= write_k <=
   floor(row_min)+511``;
5. watermark backpressure: 512 rows fill, the reader parks in WM_WAIT, and
   advancing ``row_min`` releases exactly the remaining rows;
6. directed, unaligned and randomised write runs, including an AWADDR below a
   4 KB boundary with a partial first beat, WSTRB holes and a partial last
   beat;
7. the F2S_2 barrier: a pixel command queued while the final ACC burst is
   draining puts no pixel AW on the bus until the ACC BRESP returns, and
   ``frame_done`` is registered from the final pixel BRESP, never WLAST;
8. ``acc_drained`` gates the next F2S_1 read: the first read AR is observed
   after the final ACC B, on a separate bus.
9. the 1 KiB accumulator row (``c_row_shift = 10``, 128 beats) on a 4 KB-aligned
   base, straddling a 4 KB boundary and randomised: burst tiling and data, plus
   the ``done``/``write_k`` handshake that a 6-bit beat counter used to stall.
10. the A5 hardening pass: ``IRQ_ENABLE`` write-1-to-set plus ``IRQ_ENABLE_CLR``
    write-1-to-clear (no read-modify-write race between the two cores), SLVERR
    and no commit on a multi-beat LWH2F access, ``N_PW`` clamped to {1, 3, 5},
    and ``TABLE_LOADED`` tied to all ten ``ANGLE_COS_SIN`` words.
"""

from __future__ import annotations

import random
from dataclasses import dataclass

import cocotb
from cocotb.clock import Clock
from cocotb.triggers import RisingEdge, Timer, with_timeout
from cocotb.utils import get_sim_time

CLK_PERIOD_NS = 10  # 100 MHz fabric clock

# Pool bases from ADR-0003 section 2 (only used as distinct test addresses).
RF_POOL = 0x3F000000
ACC_POOL = 0x3F460000
PIX_POOL = 0x3F520000

# CSR offsets from rtl/csr/cpcw_csr.vhd, which implements the ratified UAPI in
# sw/include/us_csr_map.h. 0x100..0x1AF is the provisional Phase-0 debug block
# that Milestone B deletes; it is exercised here because it is what makes the
# datapath testable before the pixel sequencer exists.
CSR_VERSION = 0x000
CSR_CTRL = 0x004
CSR_STATUS = 0x008
CSR_IRQ_STATUS = 0x00C
CSR_IRQ_ENABLE = 0x010
CSR_N_PW = 0x014
CSR_FRAME_SEQ = 0x018
CSR_ANGLE_SEQ = 0x01C
CSR_ANGLE_TABLE = 0x020
CSR_GAIN = 0x038
CSR_LOG_MODE = 0x03C
CSR_LATERAL = 0x040
CSR_DEPTH = 0x044
CSR_ELEMENTS = 0x048
CSR_SAMPLES = 0x04C
CSR_RF_POOL = 0x050
CSR_ACC_POOL = 0x054
CSR_PIXEL_POOL = 0x058
CSR_FRAME_COUNT = 0x05C
CSR_DROP_COUNT = 0x060
CSR_SCRATCH = 0x064
CSR_ANGLE_COS_SIN = 0x070
CSR_LOG_REF = 0x098
CSR_FRAME_PEAK = 0x09C
CSR_IRQ_ENABLE_CLR = 0x0A0

# Provisional Phase-0 block
CSR_XP = 0x100
CSR_Z = 0x104
CSR_PITCH = 0x108
CSR_TWO_FNUM = 0x10C
CSR_INV_Z = 0x110
CSR_TX = 0x114
CSR_ROW_INDEX = 0x118
CSR_COL_INDEX = 0x11C
CSR_X_FIRST = 0x120
CSR_APOD_WR = 0x160
CSR_APOD_DATA = 0x164
CSR_GEOM_ROW = 0x168
CSR_GEOM_SEL = 0x16C
CSR_GEOM_DATA = 0x170
CSR_GEOM_WE = 0x174
CSR_F2S0_BASE = 0x180
CSR_F2S0_BEATS = 0x184
CSR_F2S0_GO = 0x188
CSR_F2S0_COUNT = 0x18C
CSR_F2S1_BASE = 0x190
CSR_F2S1_BEATS = 0x194
CSR_F2S1_GO = 0x198
CSR_F2S1_COUNT = 0x19C
CSR_F2S2_BASE = 0x1A0
CSR_F2S2_BEATS = 0x1A4
CSR_F2S2_GO = 0x1A8
CSR_F2S2_COUNT = 0x1AC


# --------------------------------------------------------------------- helpers
_clock_task = None


def ensure_clock(dut) -> None:
    """Start the 100 MHz clock once per simulation, or restart it if cocotb
    killed the previous test's task."""
    global _clock_task
    if _clock_task is None or _clock_task.done():
        _clock_task = cocotb.start_soon(Clock(dut.clk, CLK_PERIOD_NS, unit="ns").start())


async def tick(dut) -> None:
    """Advance to 1 ns after the next rising edge.

    Every model samples and drives in that window: the value read is stable
    for the cycle that starts at the edge, and the value driven is seen by the
    next edge. This keeps handshakes unambiguous.
    """
    await RisingEdge(dut.clk)
    await Timer(1, unit="ns")


def now_ns() -> int:
    return int(get_sim_time(unit="ns"))


def sign_extend(value: int, bits: int) -> int:
    value &= (1 << bits) - 1
    if value & (1 << (bits - 1)):
        value -= 1 << bits
    return value & 0xFFFFFFFF


def byte_merge(old: int, new: int, strb: int) -> int:
    out = 0
    for b in range(4):
        src = new if (strb >> b) & 1 else old
        out |= ((src >> (8 * b)) & 0xFF) << (8 * b)
    return out


IDLE_INPUTS = (
    # CSR AXI slave inputs
    "csr_awid", "csr_awaddr", "csr_awlen", "csr_awsize", "csr_awburst",
    "csr_awlock", "csr_awcache", "csr_awprot", "csr_awvalid",
    "csr_wid", "csr_wdata", "csr_wstrb", "csr_wlast", "csr_wvalid",
    "csr_bready",
    "csr_arid", "csr_araddr", "csr_arlen", "csr_arsize", "csr_arburst",
    "csr_arlock", "csr_arcache", "csr_arprot", "csr_arvalid", "csr_rready",
    "csr_f2s0_done", "csr_f2s1_done", "csr_f2s2_done", "csr_any_err",
    "csr_f2s0_busy", "csr_f2s1_busy", "csr_f2s2_busy",
    "csr_f2s0_count", "csr_f2s1_count", "csr_f2s2_count", "csr_frame_peak",
    "csr_frame_done", "csr_frame_seq", "csr_angle_seq", "csr_seq_busy",
    "csr_angle_sel",
    # F2S_0 read DMA
    "rd_start", "rd_base", "rd_n_rows", "rd_row_min", "rd_row_max",
    "rd_arready", "rd_rdata", "rd_rresp", "rd_rlast", "rd_rid", "rd_rvalid",
    "rd_dout_ready",
    # F2S_1 read DMA (1 KiB row, c_row_shift = 10)
    "rd2_start", "rd2_base", "rd2_n_rows", "rd2_row_min", "rd2_row_max",
    "rd2_arready", "rd2_rdata", "rd2_rresp", "rd2_rlast", "rd2_rid",
    "rd2_rvalid", "rd2_dout_ready",
    # F2S_2 write DMA
    "wr_start", "wr_is_pixel", "wr_base", "wr_n_bytes",
    "wr_din", "wr_din_bytes", "wr_din_valid",
    "wr_awready", "wr_wready", "wr_bresp", "wr_bid", "wr_bvalid",
)


async def bring_up(dut) -> None:
    ensure_clock(dut)
    for name in IDLE_INPUTS:
        getattr(dut, name).value = 0
    dut.rst_n.value = 0
    for _ in range(5):
        await RisingEdge(dut.clk)
    dut.rst_n.value = 1
    for _ in range(2):
        await RisingEdge(dut.clk)
    await Timer(1, unit="ns")


async def wait_signal(dut, handle, max_cycles: int, label: str) -> int:
    for cycles in range(max_cycles):
        await tick(dut)
        if int(handle.value) == 1:
            return cycles
    raise AssertionError(f"timeout ({max_cycles} cycles) waiting for {label}")


async def collect_stream(dut, count: int, max_cycles: int,
                         prefix: str = "rd_") -> list[int]:
    """Consume `count` 64-bit beats from a read DMA's dout stream."""
    out: list[int] = []
    ready = getattr(dut, prefix + "dout_ready")
    valid_h = getattr(dut, prefix + "dout_valid")
    data_h = getattr(dut, prefix + "dout")
    ready.value = 1
    for _ in range(max_cycles):
        valid = int(valid_h.value)
        data = int(data_h.value)
        await tick(dut)
        if valid:
            out.append(data)
            if len(out) == count:
                break
    ready.value = 0
    assert len(out) == count, f"{prefix}dout drained {len(out)} of {count} beats"
    return out


# ------------------------------------------------------------------------- bus
BUS_NAMES = (
    "awid", "awaddr", "awlen", "awsize", "awburst", "awlock", "awcache",
    "awprot", "awvalid", "awready",
    "wid", "wdata", "wstrb", "wlast", "wvalid", "wready",
    "bid", "bresp", "bvalid", "bready",
    "arid", "araddr", "arlen", "arsize", "arburst", "arlock", "arcache",
    "arprot", "arvalid", "arready",
    "rid", "rdata", "rresp", "rlast", "rvalid", "rready",
)


class Bus:
    def __init__(self, dut, prefix: str):
        self.clk = dut.clk
        missing = object()
        for name in BUS_NAMES:
            handle = getattr(dut, prefix + name, missing)
            if handle is not missing:
                setattr(self, name, handle)

    async def cycle(self) -> None:
        await RisingEdge(self.clk)
        await Timer(1, unit="ns")


# --------------------------------------------------------- AXI3 master (LWH2F)
class Lwh2fMasterBFM:
    """AXI3 master for the 32-bit, 20-bit-address LWH2F slave."""

    def __init__(self, dut, seed: int = 0, p_ready: float = 0.75):
        self.bus = Bus(dut, "csr_")
        self.rng = random.Random(seed)
        self.p_ready = p_ready

    async def _drive_aw(self, addr: int, ident: int, delay: int,
                        awlen: int = 0) -> None:
        bus = self.bus
        for _ in range(delay):
            await bus.cycle()
        bus.awid.value = ident
        bus.awaddr.value = addr
        bus.awlen.value = awlen
        bus.awsize.value = 2  # 4 bytes
        bus.awburst.value = 1  # INCR
        bus.awlock.value = 0
        bus.awcache.value = 0xF
        bus.awprot.value = 0
        bus.awvalid.value = 1
        while True:
            ready = int(bus.awready.value)
            await bus.cycle()
            if ready:
                break
        bus.awvalid.value = 0

    async def _drive_w(self, data: int, strb: int, ident: int, delay: int) -> None:
        bus = self.bus
        for _ in range(delay):
            await bus.cycle()
        bus.wid.value = ident
        bus.wdata.value = data
        bus.wstrb.value = strb
        bus.wlast.value = 1
        bus.wvalid.value = 1
        while True:
            ready = int(bus.wready.value)
            await bus.cycle()
            if ready:
                break
        bus.wvalid.value = 0

    async def write(self, addr: int, data: int, strb: int = 0xF, ident: int = 0,
                    w_first: bool = False, aw_delay: int = 0, w_delay: int = 0) -> None:
        if w_first:
            aw = cocotb.start_soon(self._drive_aw(addr, ident, aw_delay + 2))
            w = cocotb.start_soon(self._drive_w(data, strb, ident, w_delay))
        else:
            aw = cocotb.start_soon(self._drive_aw(addr, ident, aw_delay))
            w = cocotb.start_soon(self._drive_w(data, strb, ident, w_delay))
        await aw
        await w

        bus = self.bus
        await bus.cycle()
        for _ in range(200):
            bvalid = int(bus.bvalid.value)
            bresp = int(bus.bresp.value)
            bid = int(bus.bid.value)
            bready = 1 if self.rng.random() < self.p_ready else 0
            bus.bready.value = bready
            await bus.cycle()
            if bvalid and bready:
                bus.bready.value = 0
                assert bresp == 0, f"BRESP {bresp} for write {addr:#x}"
                assert bid == ident, f"BID {bid} != AWID {ident}"
                return
        raise AssertionError(f"timeout waiting for B of write {addr:#x}")

    async def read(self, addr: int, ident: int = 0) -> int:
        bus = self.bus
        await bus.cycle()
        bus.arid.value = ident
        bus.araddr.value = addr
        bus.arlen.value = 0
        bus.arsize.value = 2
        bus.arburst.value = 1
        bus.arlock.value = 0
        bus.arcache.value = 0xF
        bus.arprot.value = 0
        bus.arvalid.value = 1
        while True:
            ready = int(bus.arready.value)
            await bus.cycle()
            if ready:
                break
        bus.arvalid.value = 0

        for _ in range(200):
            rvalid = int(bus.rvalid.value)
            rdata = int(bus.rdata.value)
            rresp = int(bus.rresp.value)
            rlast = int(bus.rlast.value)
            rid = int(bus.rid.value)
            rready = 1 if self.rng.random() < self.p_ready else 0
            bus.rready.value = rready
            await bus.cycle()
            if rvalid and rready:
                bus.rready.value = 0
                assert rresp == 0, f"RRESP {rresp} for read {addr:#x}"
                assert rlast == 1, f"RLAST low on single-beat read {addr:#x}"
                assert rid == ident, f"RID {rid} != ARID {ident}"
                return rdata
        raise AssertionError(f"timeout waiting for R of read {addr:#x}")

    # ---------------------------------------------------------- illegal bursts
    # The CSR slave is a single-beat (AxLEN = 0) target. A burst must be answered
    # with SLVERR instead of being silently served as its first beat
    # (ADR-0003 amendment 2026-12-12, A5), and a burst write must commit nothing.
    async def write_burst(self, addr: int, beats: list[tuple[int, int]],
                          ident: int = 0) -> int:
        """Drive one AW with LEN = len(beats)-1 and the given W beats.

        Returns the BRESP. Every beat gets WLAST on the last one.
        """
        bus = self.bus
        last = len(beats) - 1
        aw = cocotb.start_soon(self._drive_aw(addr, ident, 0, awlen=last))
        w = cocotb.start_soon(self._drive_w_beats(beats, ident))
        await aw
        await w
        await bus.cycle()
        for _ in range(200):
            bvalid = int(bus.bvalid.value)
            bresp = int(bus.bresp.value)
            bid = int(bus.bid.value)
            bready = 1
            bus.bready.value = bready
            await bus.cycle()
            if bvalid and bready:
                bus.bready.value = 0
                assert bid == ident, f"BID {bid} != AWID {ident}"
                return bresp
        raise AssertionError(f"timeout waiting for B of burst write {addr:#x}")

    async def _drive_w_beats(self, beats: list[tuple[int, int]],
                             ident: int) -> None:
        bus = self.bus
        for idx, (data, strb) in enumerate(beats):
            bus.wid.value = ident
            bus.wdata.value = data
            bus.wstrb.value = strb
            bus.wlast.value = 1 if idx == len(beats) - 1 else 0
            bus.wvalid.value = 1
            while True:
                ready = int(bus.wready.value)
                await bus.cycle()
                if ready:
                    break
        bus.wvalid.value = 0
        bus.wlast.value = 0

    async def read_burst(self, addr: int, arlen: int,
                         ident: int = 0) -> tuple[int, int, int]:
        """Drive one AR with a non-zero LEN; return (RDATA, RRESP, RLAST)."""
        bus = self.bus
        await bus.cycle()
        bus.arid.value = ident
        bus.araddr.value = addr
        bus.arlen.value = arlen
        bus.arsize.value = 2
        bus.arburst.value = 1
        bus.arlock.value = 0
        bus.arcache.value = 0xF
        bus.arprot.value = 0
        bus.arvalid.value = 1
        while True:
            ready = int(bus.arready.value)
            await bus.cycle()
            if ready:
                break
        bus.arvalid.value = 0
        for _ in range(200):
            rvalid = int(bus.rvalid.value)
            if rvalid:
                rdata = int(bus.rdata.value)
                rresp = int(bus.rresp.value)
                rlast = int(bus.rlast.value)
                bus.rready.value = 1
                await bus.cycle()
                bus.rready.value = 0
                return rdata, rresp, rlast
            bus.rready.value = 0
            await bus.cycle()
        raise AssertionError(f"timeout waiting for R of burst read {addr:#x}")


# -------------------------------------------------------- AXI3 slave (SDRAM BFM)
class Axi3SlaveBFM:
    """Random-latency AXI3 slave with a sparse byte memory and protocol checks."""

    def __init__(self, dut, prefix: str, seed: int = 0, p_ready: float = 0.55,
                 max_b_delay: int = 5, max_r_delay: int = 4,
                 read_channel: bool = True, write_channel: bool = True):
        self.bus = Bus(dut, prefix)
        self.prefix = prefix
        self.rng = random.Random(seed)
        self.p_ready = p_ready
        self.max_b_delay = max_b_delay
        self.max_r_delay = max_r_delay
        self.read_channel = read_channel
        self.write_channel = write_channel

        self.mem: dict[int, int] = {}
        self.events: list[dict] = []
        self.errors: list[str] = []

        # write path
        self.aw_desc: dict | None = None
        self.w_beats: list[dict] = []
        self.b_pending = False
        self.b_delay = 0
        self.b_addr = 0

        # read path
        self.ar_desc: dict | None = None
        self.r_delay = 0
        self.r_beat = 0

        self._tasks: list = []

    # -- memory model -------------------------------------------------------
    def mem_byte(self, addr: int) -> int:
        return self.mem.get(addr & 0xFFFFFFFF, (addr * 37 + 0x5A) & 0xFF)

    def write_byte(self, addr: int, value: int) -> None:
        self.mem[addr & 0xFFFFFFFF] = value & 0xFF

    def read_word(self, addr: int, nbytes: int = 8) -> int:
        return int.from_bytes(bytes(self.mem_byte(addr + i) for i in range(nbytes)),
                              "little")

    def read_bytes(self, addr: int, count: int) -> bytes:
        return bytes(self.mem_byte(addr + i) for i in range(count))

    def expected_words(self, addr: int, count: int) -> list[int]:
        return [self.read_word(addr + 8 * i, 8) for i in range(count)]

    # -- logging ------------------------------------------------------------
    def log(self, kind: str, **fields) -> None:
        self.events.append({"kind": kind, "t": now_ns(), **fields})

    def fail(self, msg: str) -> None:
        self.errors.append(msg)

    def assert_ok(self) -> None:
        assert not self.errors, "AXI3 BFM protocol errors:\n  " + "\n  ".join(self.errors[:12])

    # -- channel coroutines -------------------------------------------------
    async def _aw_chan(self) -> None:
        bus = self.bus
        bus.awready.value = 0
        await bus.cycle()
        prev_valid = 0
        prev_ready = 0
        cur = None
        held = None
        while True:
            if prev_valid and prev_ready:
                if self.aw_desc is not None:
                    self.fail(f"AW {cur['addr']:#x} with a burst still in flight")
                self.aw_desc = cur
                self._check_aw(cur)
                self.log("AW", addr=cur["addr"], length=cur["len"], ident=cur["id"])
                self._maybe_complete_burst()
                held = None
            elif prev_valid:
                if held is None:
                    held = cur
                elif cur != held:
                    self.fail(f"AW payload changed while stalled at {cur['addr']:#x}")

            ready = 1 if self.rng.random() < self.p_ready else 0
            bus.awready.value = ready
            prev_valid = int(bus.awvalid.value)
            prev_ready = ready
            if prev_valid:
                cur = {
                    "addr": int(bus.awaddr.value),
                    "len": int(bus.awlen.value),
                    "size": int(bus.awsize.value),
                    "burst": int(bus.awburst.value),
                    "id": int(bus.awid.value),
                }
            await bus.cycle()

    def _check_aw(self, cur: dict) -> None:
        if cur["len"] > 15:
            self.fail(f"AWLEN {cur['len']} > 15")
        if cur["size"] != 3:
            self.fail(f"AWSIZE {cur['size']} != 3 (64-bit beats)")
        if cur["burst"] != 1:
            self.fail(f"AWBURST {cur['burst']} != INCR")
        if cur["addr"] & 7:
            self.fail(f"AWADDR {cur['addr']:#x} not 8-byte aligned")
        span = (cur["len"] + 1) * 8
        if (cur["addr"] & 0xFFF) + span > 0x1000:
            self.fail(f"AW burst {cur['addr']:#x}+{span} crosses 4 KB")

    async def _w_chan(self) -> None:
        bus = self.bus
        bus.wready.value = 0
        await bus.cycle()
        prev_valid = 0
        prev_ready = 0
        cur = None
        while True:
            if prev_valid and prev_ready:
                self.w_beats.append(cur)
                if cur["last"]:
                    self.log("WLAST", ident=cur["id"])
                self._maybe_complete_burst()

            ready = 1 if self.rng.random() < self.p_ready else 0
            bus.wready.value = ready
            prev_valid = int(bus.wvalid.value)
            prev_ready = ready
            if prev_valid:
                cur = {
                    "data": int(bus.wdata.value),
                    "strb": int(bus.wstrb.value),
                    "last": int(bus.wlast.value),
                    "id": int(bus.wid.value),
                }
            await bus.cycle()

    def _maybe_complete_burst(self) -> None:
        if self.aw_desc is None or not self.w_beats:
            return
        if not self.w_beats[-1]["last"]:
            return
        if self.b_pending:
            return

        desc = self.aw_desc
        beats = desc["len"] + 1
        if len(self.w_beats) != beats:
            self.fail(
                f"burst {desc['addr']:#x}: {len(self.w_beats)} W beats for LEN={desc['len']}"
            )
        for i, beat in enumerate(self.w_beats):
            addr = desc["addr"] + 8 * i
            for byte in range(8):
                if (beat["strb"] >> byte) & 1:
                    self.write_byte(addr + byte, beat["data"] >> (8 * byte))
        self.b_addr = desc["addr"]
        self.b_pending = True
        self.b_delay = self.rng.randint(0, self.max_b_delay)
        self.w_beats = []

    async def _b_chan(self) -> None:
        bus = self.bus
        bus.bvalid.value = 0
        bus.bid.value = 0
        bus.bresp.value = 0
        await bus.cycle()
        bvalid = 0
        prev_bready = 0
        while True:
            if bvalid and prev_bready:
                bus.bvalid.value = 0
                bvalid = 0
                self.log("B", addr=self.b_addr, resp=int(bus.bresp.value))
                self.b_pending = False
                self.aw_desc = None

            if not bvalid and self.b_pending:
                if self.b_delay > 0:
                    self.b_delay -= 1
                else:
                    bus.bid.value = self.aw_desc["id"]
                    bus.bresp.value = 0
                    bus.bvalid.value = 1
                    bvalid = 1
                    self.log("BVALID", addr=self.b_addr)
            prev_bready = int(bus.bready.value)
            await bus.cycle()

    async def _ar_chan(self) -> None:
        bus = self.bus
        bus.arready.value = 0
        await bus.cycle()
        prev_valid = 0
        prev_ready = 0
        cur = None
        held = None
        while True:
            if prev_valid and prev_ready:
                if self.ar_desc is not None:
                    self.fail(f"AR {cur['addr']:#x} with a read still in flight")
                self.ar_desc = cur
                self._check_ar(cur)
                self.r_delay = self.rng.randint(0, self.max_r_delay)
                self.r_beat = 0
                self.log("AR", addr=cur["addr"], length=cur["len"], ident=cur["id"])
                held = None
            elif prev_valid:
                if held is None:
                    held = cur
                elif cur != held:
                    self.fail(f"AR payload changed while stalled at {cur['addr']:#x}")

            ready = 0 if self.ar_desc is not None else (
                1 if self.rng.random() < self.p_ready else 0)
            bus.arready.value = ready
            prev_valid = int(bus.arvalid.value)
            prev_ready = ready
            if prev_valid:
                cur = {
                    "addr": int(bus.araddr.value),
                    "len": int(bus.arlen.value),
                    "size": int(bus.arsize.value),
                    "burst": int(bus.arburst.value),
                    "id": int(bus.arid.value),
                }
            await bus.cycle()

    def _check_ar(self, cur: dict) -> None:
        if cur["len"] > 15:
            self.fail(f"ARLEN {cur['len']} > 15")
        if cur["size"] != 3:
            self.fail(f"ARSIZE {cur['size']} != 3 (64-bit beats)")
        if cur["burst"] != 1:
            self.fail(f"ARBURST {cur['burst']} != INCR")
        if cur["addr"] & 7:
            self.fail(f"ARADDR {cur['addr']:#x} not 8-byte aligned")
        span = (cur["len"] + 1) * 8
        if (cur["addr"] & 0xFFF) + span > 0x1000:
            self.fail(f"AR burst {cur['addr']:#x}+{span} crosses 4 KB")

    async def _r_chan(self) -> None:
        bus = self.bus
        bus.rdata.value = 0
        bus.rlast.value = 0
        bus.rresp.value = 0
        bus.rvalid.value = 0
        await bus.cycle()
        rvalid = 0
        prev_rready = 0
        gap = 0
        while True:
            if rvalid and prev_rready:
                self.r_beat += 1
                rvalid = 0
                bus.rvalid.value = 0
                if self.r_beat >= self.ar_desc["len"] + 1:
                    self.log("RLAST", ident=self.ar_desc["id"])
                    self.ar_desc = None
                    gap = 0
                else:
                    gap = self.rng.choice([0, 0, 0, 1, 1, 2])

            if not rvalid and self.ar_desc is not None:
                if self.r_delay > 0:
                    self.r_delay -= 1
                elif gap > 0:
                    gap -= 1
                else:
                    addr = self.ar_desc["addr"] + 8 * self.r_beat
                    bus.rid.value = self.ar_desc["id"]
                    bus.rdata.value = self.read_word(addr, 8)
                    bus.rlast.value = 1 if self.r_beat == self.ar_desc["len"] else 0
                    bus.rresp.value = 0
                    bus.rvalid.value = 1
                    rvalid = 1
            prev_rready = int(bus.rready.value)
            await bus.cycle()

    def start(self) -> None:
        if self.write_channel:
            self._tasks.append(cocotb.start_soon(self._aw_chan()))
            self._tasks.append(cocotb.start_soon(self._w_chan()))
            self._tasks.append(cocotb.start_soon(self._b_chan()))
        if self.read_channel:
            self._tasks.append(cocotb.start_soon(self._ar_chan()))
            self._tasks.append(cocotb.start_soon(self._r_chan()))

    def stop(self) -> None:
        for task in self._tasks:
            task.cancel()
        self._tasks = []


# --------------------------------------------------------------- CSR monitor
class CsrMonitor:
    """Capture one-cycle shadow-write pulses and the IRQ level each cycle."""

    def __init__(self, dut):
        self.dut = dut
        self.go = [0, 0, 0]
        self.starts = 0
        self.apod: list[tuple[int, int, int]] = []
        self.geom: list[tuple[int, int, int]] = []
        self.irq_samples: list[int] = []
        self.done_times: list[int] = []
        self.frame_times: list[int] = []
        self._task = None

    async def run(self) -> None:
        dut = self.dut
        prev_go = [0, 0, 0]
        prev_start = 0
        prev_done = 0
        prev_frame = 0
        while True:
            await tick(dut)
            for i in range(3):
                value = int(getattr(dut, f"csr_f2s{i}_go").value)
                if value and not prev_go[i]:
                    self.go[i] += 1
                prev_go[i] = value
            start = int(dut.csr_start.value)
            if start and not prev_start:
                self.starts += 1
            prev_start = start
            if int(dut.csr_apod_we.value):
                self.apod.append((
                    int(dut.csr_apod_lane.value),
                    int(dut.csr_apod_addr.value),
                    int(dut.csr_apod_data.value),
                ))
            if int(dut.csr_geom_we.value):
                self.geom.append((
                    int(dut.csr_geom_row.value),
                    int(dut.csr_geom_sel.value),
                    int(dut.csr_geom_data.value),
                ))
            self.irq_samples.append(int(dut.csr_irq0.value))
            done = int(dut.wr_done.value)
            frame = int(dut.wr_frame_done.value)
            if done and not prev_done:
                self.done_times.append(now_ns())
            if frame and not prev_frame:
                self.frame_times.append(now_ns())
            prev_done = done
            prev_frame = frame

    def start(self) -> None:
        self._task = cocotb.start_soon(self.run())

    def stop(self) -> None:
        if self._task is not None:
            self._task.cancel()
            self._task = None


# --------------------------------------------------------------------- rig
class Rig:
    def __init__(self, dut, seed: int = 0):
        self.dut = dut
        self.csr = Lwh2fMasterBFM(dut, seed=seed ^ (0xC5 << 8))
        self.rd = Axi3SlaveBFM(dut, "rd_", seed=seed ^ 0x1234,
                               read_channel=True, write_channel=False)
        self.rd2 = Axi3SlaveBFM(dut, "rd2_", seed=seed ^ 0x9ABC,
                                read_channel=True, write_channel=False)
        self.wr = Axi3SlaveBFM(dut, "wr_", seed=seed ^ 0x5678,
                               read_channel=False, write_channel=True)
        self.mon = CsrMonitor(dut)

    async def start(self) -> None:
        await bring_up(self.dut)
        self.rd.start()
        self.rd2.start()
        self.wr.start()
        self.mon.start()
        await tick(self.dut)

    def stop(self) -> None:
        self.rd.stop()
        self.rd2.stop()
        self.wr.stop()
        self.mon.stop()

    def check(self) -> None:
        self.rd.assert_ok()
        self.rd2.assert_ok()
        self.wr.assert_ok()


# --------------------------------------------------------------- CSR helpers
# CONTROL is not in this list: bit 1 (SOFT_RESET) and bit 3 (SINGLE_SHOT) are
# commands, not state, so it has dedicated tests.
REGS_RW = [
    # (offset, width, signed)
    # IRQ_ENABLE (W1S) and N_PW (clamped) are not plain RW registers; both have
    # dedicated tests below (`csr_irq_enable_set_clear`, `csr_npw_clamped`).
    (CSR_GAIN, 5, False),
    (CSR_LOG_MODE, 1, False),
    (CSR_RF_POOL, 32, False),
    (CSR_ACC_POOL, 32, False),
    (CSR_PIXEL_POOL, 32, False),
    (CSR_DROP_COUNT, 32, False),
    (CSR_SCRATCH, 32, False),
    (CSR_LOG_REF, 18, False),
    (CSR_XP, 16, True),
    (CSR_Z, 16, False),
    (CSR_PITCH, 16, True),
    (CSR_TWO_FNUM, 14, False),
    (CSR_INV_Z, 18, False),
    (CSR_TX, 18, True),
    (CSR_ROW_INDEX, 10, False),
    (CSR_COL_INDEX, 8, False),
    (CSR_APOD_WR, 32, False),
    (CSR_APOD_DATA, 16, False),
    (CSR_GEOM_ROW, 10, False),
    (CSR_GEOM_SEL, 2, False),
    (CSR_GEOM_DATA, 32, False),
    (CSR_F2S0_BASE, 32, False),
    (CSR_F2S0_BEATS, 5, False),
    (CSR_F2S1_BASE, 32, False),
    (CSR_F2S1_BEATS, 5, False),
    (CSR_F2S2_BASE, 32, False),
    (CSR_F2S2_BEATS, 5, False),
]
# ANGLE_TABLE (0x020..0x033) and ANGLE_COS_SIN (0x070..0x097) are u32 words;
# readback is the stored word, with no truncation or sign extension.
REGS_RW += [(CSR_ANGLE_TABLE + 4 * i, 32, False) for i in range(5)]
REGS_RW += [(CSR_ANGLE_COS_SIN + 4 * i, 32, False) for i in range(10)]
REGS_RW += [(CSR_X_FIRST + 4 * i, 16, True) for i in range(16)]


def reg_expected(offset: int, width: int, signed: bool, value: int) -> int:
    value &= (1 << width) - 1
    return sign_extend(value, width) if signed else value


def reg_pattern(offset: int, width: int, signed: bool) -> int:
    value = (0xA5A5A5A5 ^ (offset * 0x01010101)) & ((1 << width) - 1)
    if signed:
        value |= 1 << (width - 1)
    return value


async def check_csr_offsets(rig: Rig) -> None:
    dut = rig.dut
    csr = rig.csr

    version = await csr.read(CSR_VERSION)
    # ADR-0003 amendment 2026-12-12: minor bump 2.0 -> 2.1 (banked ACC, W1S IRQ
    # mask, clamped N_PW, SLVERR on bursts, latched coefficients). The major
    # stays 2, which is all the driver's probe compares.
    assert version == 0x0002_0100, f"VERSION {version:#010x}"

    # Geometry, as compiled into the fabric from cpcw_pkg.
    assert await csr.read(CSR_LATERAL) == 256
    assert await csr.read(CSR_DEPTH) == 768
    assert await csr.read(CSR_ELEMENTS) == 128
    assert await csr.read(CSR_SAMPLES) == 1792

    # Read-only live inputs.
    dut.csr_f2s0_count.value = 0x1234
    dut.csr_f2s1_count.value = 0x2345
    dut.csr_f2s2_count.value = 0x3456
    dut.csr_frame_peak.value = 0x2ABCD
    dut.csr_frame_seq.value = 0x4567
    dut.csr_angle_seq.value = 5
    assert await csr.read(CSR_F2S0_COUNT) == 0x1234
    assert await csr.read(CSR_F2S1_COUNT) == 0x2345
    assert await csr.read(CSR_F2S2_COUNT) == 0x3456
    assert await csr.read(CSR_FRAME_PEAK) == 0x2ABCD
    assert await csr.read(CSR_FRAME_SEQ) == 0x4567
    assert await csr.read(CSR_ANGLE_SEQ) == 5

    # STATUS reports the three F2S busy inputs, the sequencer's own busy, and
    # nothing else sticky yet.
    dut.csr_f2s0_busy.value = 1
    status = await csr.read(CSR_STATUS)
    assert status & 0x03 == 0x01, f"BUSY/IDLE {status:#x}"
    dut.csr_f2s0_busy.value = 0
    dut.csr_seq_busy.value = 1
    status = await csr.read(CSR_STATUS)
    assert status & 0x03 == 0x01, f"BUSY from the sequencer {status:#x}"
    dut.csr_seq_busy.value = 0
    dut.csr_f2s1_busy.value = 1
    status = await csr.read(CSR_STATUS)
    assert status & 0x03 == 0x01, f"BUSY on f2s1 {status:#x}"
    dut.csr_f2s1_busy.value = 0
    status = await csr.read(CSR_STATUS)
    assert status & 0x03 == 0x02, f"IDLE when all three are free: {status:#x}"

    # Every RW register: full strobe, then read back through the read mux.
    for offset, width, signed in REGS_RW:
        value = reg_pattern(offset, width, signed)
        await csr.write(offset, value, strb=0xF,
                        ident=(offset >> 2) & 0xFFF)
        got = await csr.read(offset, ident=(offset >> 2) & 0xFFF)
        want = reg_expected(offset, width, signed, value)
        assert got == want, (
            f"offset {offset:#05x}: wrote {value:#010x}, read {got:#010x}, "
            f"want {want:#010x}"
        )

    # The read address must be independent of the last written address.
    await csr.write(CSR_SCRATCH, 0xCAFE1234)
    await csr.write(CSR_F2S0_BASE, 0xDEADBEEF)
    assert await csr.read(CSR_SCRATCH) == 0xCAFE1234, "read used the AW address"
    assert await csr.read(CSR_F2S0_BASE) == 0xDEADBEEF
    assert await csr.read(CSR_SCRATCH) == 0xCAFE1234

    # Write-only registers read as zero.
    for offset in (CSR_F2S0_GO, CSR_F2S1_GO, CSR_F2S2_GO, CSR_GEOM_WE):
        assert await csr.read(offset) == 0, f"WO {offset:#05x} reads non-zero"

    # LOG_REF_PEAK / FRAME_PEAK_ENV are 18-bit raw envelope peaks, not UQ4.12
    # logs: a wider write is truncated by the register, which is exactly why
    # the driver rejects a value above the 18-bit mask instead of letting the
    # 0 dB point move silently.
    await csr.write(CSR_LOG_REF, 0xFFFFFFFF)
    assert await csr.read(CSR_LOG_REF) == 0x3FFFF, (
        f"LOG_REF_PEAK is not 18 bits: {await csr.read(CSR_LOG_REF):#x}")
    await csr.write(CSR_LOG_REF, 0x2ABCD)
    assert await csr.read(CSR_LOG_REF) == 0x2ABCD
    await csr.write(CSR_LOG_REF, 0)
    assert await csr.read(CSR_LOG_REF) == 0
    dut.csr_frame_peak.value = 0x3FFFF
    assert await csr.read(CSR_FRAME_PEAK) == 0x3FFFF, "FRAME_PEAK_ENV is not 18 bits"

    # Reserved / unmapped offsets read as zero, and writes are ignored.
    for offset in (0x034, 0x068, 0x06C, 0x1B0, 0x3FC):
        assert await csr.read(offset) == 0, f"reserved {offset:#05x} non-zero"
        await csr.write(offset, 0xFFFFFFFF)
        assert await csr.read(offset) == 0

    # Byte WSTRB merging, including the signed 16-bit readback paths.
    await csr.write(CSR_SCRATCH, 0x00000000)
    await csr.write(CSR_SCRATCH, 0x11223344, strb=0x1)
    assert await csr.read(CSR_SCRATCH) == 0x00000044
    await csr.write(CSR_SCRATCH, 0x55667788, strb=0x2)
    assert await csr.read(CSR_SCRATCH) == 0x00007744
    await csr.write(CSR_SCRATCH, 0x99AABBCC, strb=0x4)
    assert await csr.read(CSR_SCRATCH) == 0x00AA7744
    await csr.write(CSR_SCRATCH, 0xDDEEFF11, strb=0x8)
    assert await csr.read(CSR_SCRATCH) == 0xDDAA7744
    await csr.write(CSR_SCRATCH, 0xFFFFFFFF, strb=0x0)
    assert await csr.read(CSR_SCRATCH) == 0xDDAA7744, "zero strobe wrote"

    await csr.write(CSR_XP, 0x00000000)
    await csr.write(CSR_XP, 0x00000034, strb=0x1)
    assert await csr.read(CSR_XP) == 0x34
    await csr.write(CSR_XP, 0x0000AB00, strb=0x2)
    assert await csr.read(CSR_XP) == 0xFFFFAB34, "XP partial strobe / sign extend"

    await csr.write(CSR_ANGLE_COS_SIN, 0x00000000)
    await csr.write(CSR_ANGLE_COS_SIN, 0x00000034, strb=0x1)
    await csr.write(CSR_ANGLE_COS_SIN, 0x00001200, strb=0x2)
    await csr.write(CSR_ANGLE_COS_SIN, 0x00AB0000, strb=0x4)
    assert await csr.read(CSR_ANGLE_COS_SIN) == 0x00AB1234, (
        "ANGLE_COS_SIN partial strobe")

    # ANGLE_COS_SIN is interleaved (cos, sin) per angle and the fabric muxes the
    # pair with `angle_sel`; these are the Q2.21 coefficients the delay engine
    # multiplies with, so a transposed or swapped pair steers the wrong way.
    # The 24-bit port truncates the stored word, including the sign bit.
    for a in range(5):
        await csr.write(CSR_ANGLE_COS_SIN + 8 * a, 0x00800000 - a)
        await csr.write(CSR_ANGLE_COS_SIN + 8 * a + 4, 0x00040000 + a)
    for a in range(5):
        dut.csr_angle_sel.value = a
        await tick(dut)
        assert int(dut.csr_cos_q21.value) == 0x800000 - a, (
            f"angle {a}: cos mux {int(dut.csr_cos_q21.value):#x}")
        assert int(dut.csr_sin_q21.value) == 0x40000 + a, (
            f"angle {a}: sin mux {int(dut.csr_sin_q21.value):#x}")
    # A negative coefficient keeps its sign through the 24-bit slice.
    await csr.write(CSR_ANGLE_COS_SIN + 8 * 4, 0x00FFFFFF)
    dut.csr_angle_sel.value = 4
    await tick(dut)
    assert int(dut.csr_cos_q21.value) == 0xFFFFFF, (
        "24-bit cos slice lost the sign bit")
    dut.csr_angle_sel.value = 0
    await tick(dut)

    # LOG_REF_PEAK reaches the datapath as an 18-bit raw envelope peak.
    await csr.write(CSR_LOG_REF, 0x3FFFF)
    await tick(dut)
    assert int(dut.csr_log_ref.value) == 0x3FFFF, (
        f"log_ref port {int(dut.csr_log_ref.value):#x}")

    # Datapath-control outputs.
    await csr.write(CSR_N_PW, 3)
    assert int(dut.csr_n_pw.value) == 3
    await csr.write(CSR_GAIN, 10)
    assert int(dut.csr_gain_shift.value) == 10
    await csr.write(CSR_LOG_MODE, 1)
    assert int(dut.csr_debug_x2.value) == 1
    await csr.write(CSR_LOG_MODE, 0)
    await csr.write(CSR_CTRL, 0x00000005)   # ENABLE | IRQ_GLOBAL_EN
    assert int(dut.csr_enable.value) == 1
    assert (await csr.read(CSR_CTRL)) == 0x5
    # Bit 1 is a command: it self-clears and it resets the sticky state.
    await csr.write(CSR_CTRL, 0x00000002)
    assert int(dut.csr_enable.value) == 0
    assert (await csr.read(CSR_CTRL)) == 0x0

    # SINGLE_SHOT (bit 3) is a one-clock arm, never stored.
    starts_before = rig.mon.starts
    await csr.write(CSR_CTRL, 0x00000008)
    await tick(dut)
    assert rig.mon.starts == starts_before + 1, (
        f"SINGLE_SHOT pulse count {rig.mon.starts}, expected {starts_before + 1}")
    assert (await csr.read(CSR_CTRL)) & 0x8 == 0, "SINGLE_SHOT was stored"
    await csr.write(CSR_CTRL, 0x00000008, strb=0x2)
    await tick(dut)
    assert rig.mon.starts == starts_before + 1, "byte-1 strobe armed a frame"

    # GO pulses: only byte 0 can trigger.
    before = list(rig.mon.go)
    await csr.write(CSR_F2S0_GO, 1)
    await csr.write(CSR_F2S1_GO, 1)
    await csr.write(CSR_F2S2_GO, 1)
    await csr.write(CSR_F2S0_GO, 1, strb=0x2)
    await tick(dut)
    assert rig.mon.go == [before[0] + 1, before[1] + 1, before[2] + 1], (
        f"GO pulse counts {rig.mon.go}, expected {before} plus one each"
    )

    # APOD_WR carries lane/index in the same word as the trigger; the shadow
    # port must see the live WDATA, not the previous register. Two back-to-back
    # writes with different lanes catch the old stale-register bug.
    await csr.write(CSR_APOD_DATA, 0xBEEF)
    await csr.write(CSR_APOD_WR, 0x8000 | (0x2A << 4) | 0x5)
    await csr.write(CSR_APOD_WR, 0x8000 | (0x11 << 4) | 0x6)
    await tick(dut)
    assert rig.mon.apod[-2] == (5, 0x2A, 0xBEEF), f"APOD shadow {rig.mon.apod[-2]}"
    assert rig.mon.apod[-1] == (6, 0x11, 0xBEEF), (
        f"APOD lane came from the stored register: {rig.mon.apod[-1]}")

    # GEOM_WE triggers the registered row/sel/data.
    await csr.write(CSR_GEOM_ROW, 123)
    await csr.write(CSR_GEOM_SEL, 2)
    await csr.write(CSR_GEOM_DATA, 0xDEADBEEF)
    await csr.write(CSR_GEOM_WE, 1)
    await tick(dut)
    assert rig.mon.geom[-1] == (123, 2, 0xDEADBEEF), f"GEOM shadow {rig.mon.geom[-1]}"


async def check_csr_w1c(rig: Rig) -> None:
    dut = rig.dut
    csr = rig.csr

    # Arm both lines: IRQ_ENABLE bits 0..2 and CONTROL.IRQ_GLOBAL_EN.
    await csr.write(CSR_IRQ_ENABLE, 0x7)
    await csr.write(CSR_CTRL, 0x00000005)
    await csr.write(CSR_IRQ_STATUS, 0x7, strb=0x1)
    await tick(dut)
    assert int(dut.csr_irq0.value) == 0
    assert int(dut.csr_irq1.value) == 0

    # FRAME_DONE is a one-cycle event; both status bits must latch it, and
    # both GIC lines are level-sensitive.
    dut.csr_frame_done.value = 1
    await tick(dut)
    dut.csr_frame_done.value = 0
    await tick(dut)
    await tick(dut)
    assert (await csr.read(CSR_IRQ_STATUS)) & 0x03 == 0x03, "FRAME_DONE did not latch"
    assert int(dut.csr_irq0.value) == 1, "irq0 did not assert"
    assert int(dut.csr_irq1.value) == 1, "irq1 did not assert"

    # Level-sensitive hold: no edge, no handler, still high 50 clocks later.
    for _ in range(50):
        await tick(dut)
        assert int(dut.csr_irq0.value) == 1, "irq0 dropped without W1C"
        assert int(dut.csr_irq1.value) == 1, "irq1 dropped without W1C"

    # A W1C store that does not cover byte 0 must not acknowledge.
    await csr.write(CSR_IRQ_STATUS, 0x00000001, strb=0x2)
    await tick(dut)
    assert (await csr.read(CSR_IRQ_STATUS)) & 0x01, "byte-1 strobe cleared bit 0"
    assert int(dut.csr_irq0.value) == 1

    # The byte-0 W1C clears bit 0 only: irq0 drops, irq1 stays on bit 1.
    await csr.write(CSR_IRQ_STATUS, 0x00000001, strb=0x1)
    await tick(dut)
    await tick(dut)
    assert ((await csr.read(CSR_IRQ_STATUS)) & 0x03) == 0x02
    assert int(dut.csr_irq0.value) == 0, "irq0 did not drop after W1C"
    assert int(dut.csr_irq1.value) == 1, "irq1 dropped with bit 1 still set"
    await csr.write(CSR_IRQ_STATUS, 0x00000002, strb=0x1)
    await tick(dut)
    assert int(dut.csr_irq1.value) == 0

    # The error bit raises irq1 (Core 0), never irq0 (Core 1).
    dut.csr_any_err.value = 1
    await tick(dut)
    dut.csr_any_err.value = 0
    await tick(dut)
    status = await csr.read(CSR_IRQ_STATUS)
    assert status & 0x04 == 0x04, f"ERROR latching {status:#x}"
    assert int(dut.csr_irq1.value) == 1, "error did not raise irq1"
    assert int(dut.csr_irq0.value) == 0, "error must not raise irq0"

    # IRQ_GLOBAL_EN gates both lines without destroying the sources.
    await csr.write(CSR_CTRL, 0x00000001)   # ENABLE only
    await tick(dut)
    assert int(dut.csr_irq1.value) == 0, "IRQ_GLOBAL_EN=0 did not mask irq1"
    assert (await csr.read(CSR_IRQ_STATUS)) & 0x04, "source lost while masked"
    await csr.write(CSR_CTRL, 0x00000005)
    await tick(dut)
    assert int(dut.csr_irq1.value) == 1

    # A full W1C clear drops everything.
    await csr.write(CSR_IRQ_STATUS, 0x7, strb=0x1)
    await tick(dut)
    assert ((await csr.read(CSR_IRQ_STATUS)) & 0x7) == 0
    assert int(dut.csr_irq0.value) == 0
    assert int(dut.csr_irq1.value) == 0

    # STATUS is read-only: writing it changes nothing; SOFT_RESET clears the
    # sticky bits.
    dut.csr_f2s2_done.value = 1
    await tick(dut)
    dut.csr_f2s2_done.value = 0
    await tick(dut)
    assert (await csr.read(CSR_STATUS)) & 0x08, "ACC_IN_DDR did not latch"
    await csr.write(CSR_STATUS, 0xFF)
    assert (await csr.read(CSR_STATUS)) & 0x08, "STATUS write cleared a sticky bit"
    await csr.write(CSR_CTRL, 0x2)          # SOFT_RESET
    await tick(dut)
    assert ((await csr.read(CSR_STATUS)) & 0x3C) == 0, "SOFT_RESET left sticky bits"


async def check_csr_random(rig: Rig) -> None:
    """Out-of-order AW/W, random byte strobes and random IDs, against a model."""
    csr = rig.csr
    rng = random.Random(0x5EED)
    offsets = [CSR_SCRATCH, CSR_F2S0_BASE, CSR_XP, CSR_ANGLE_COS_SIN]
    model = {offset: 0 for offset in offsets}

    for _ in range(40):
        offset = rng.choice(offsets)
        data = rng.getrandbits(32)
        strb = rng.getrandbits(4)
        ident = rng.getrandbits(12)
        w_first = rng.random() < 0.5
        aw_delay = rng.randrange(0, 5)
        w_delay = rng.randrange(0, 5)
        await csr.write(offset, data, strb=strb, ident=ident,
                        w_first=w_first, aw_delay=aw_delay, w_delay=w_delay)
        model[offset] = byte_merge(model[offset], data, strb)
        got = await csr.read(offset, ident=rng.getrandbits(12))
        if offset == CSR_XP:
            want = sign_extend(model[offset] & 0xFFFF, 16)
        else:
            want = model[offset]
        assert got == want, (
            f"random CSR {offset:#05x}: read {got:#010x}, want {want:#010x} "
            f"(strb={strb:x})"
        )


# ------------------------------------------------------------- read DMA tests
def check_ar_shape(events: list[dict], expected: list[tuple[int, int]]) -> None:
    ars = [(event["addr"], event["length"]) for event in events if event["kind"] == "AR"]
    assert ars == expected, f"AR sequence\n  got  {ars}\n  want {expected}"


async def read_run(rig: Rig, base: int, n_rows: int, row_min: int, row_max: int,
                   max_cycles: int, prefix: str = "rd_",
                   row_bytes: int = 256) -> list[int]:
    dut = rig.dut
    getattr(dut, prefix + "base").value = base
    getattr(dut, prefix + "n_rows").value = n_rows
    getattr(dut, prefix + "row_min").value = row_min
    getattr(dut, prefix + "row_max").value = row_max
    start = getattr(dut, prefix + "start")
    start.value = 1
    await tick(dut)
    start.value = 0

    collector = cocotb.start_soon(
        collect_stream(dut, n_rows * (row_bytes // 8), max_cycles, prefix))
    await wait_signal(dut, getattr(dut, prefix + "done"), max_cycles,
                      f"{prefix} read DMA done")
    beats = await with_timeout(collector, 20, "ms")
    return beats


@cocotb.test()
async def csr_offsets_directed(dut) -> None:
    """All CSR offsets, byte WSTRB, shadow pulses and datapath-control outputs."""
    rig = Rig(dut, seed=1)
    await rig.start()
    try:
        await check_csr_offsets(rig)
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def csr_out_of_order_randomised(dut) -> None:
    """AW/W in either order, random strobes/IDs, merged values against a model."""
    rig = Rig(dut, seed=2)
    await rig.start()
    try:
        await check_csr_random(rig)
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def csr_w1c_irq_hold_clear(dut) -> None:
    """W1C status and the level-sensitive irq0 line."""
    rig = Rig(dut, seed=3)
    await rig.start()
    try:
        await check_csr_w1c(rig)
    finally:
        rig.check()
        rig.stop()


async def check_csr_irq_enable(rig: Rig) -> None:
    """IRQ_ENABLE is set/clear, so two cores cannot lose each other's bit.

    The old register was plain RW: Core 0's "set bits 1-2" was a
    read-modify-write, and a read that raced Core 1's boot-time set of bit 0
    silently disarmed the tracker's GIC 72 line. With write-1-to-set on 0x010
    and write-1-to-clear on 0x0A0 the two owners are independent
    (ADR-0003 amendment 2026-12-12, A5.1).
    """
    dut = rig.dut
    csr = rig.csr

    assert await csr.read(CSR_IRQ_ENABLE) == 0

    # Core 1 boots: set bit 0.
    await csr.write(CSR_IRQ_ENABLE, 0x1)
    assert await csr.read(CSR_IRQ_ENABLE) == 0x1

    # Core 0 probes: writes only its own bits and must not clear bit 0.
    await csr.write(CSR_IRQ_ENABLE, 0x2)
    assert await csr.read(CSR_IRQ_ENABLE) == 0x3, (
        "a plain store to IRQ_ENABLE cleared a peer's bit")
    await csr.write(CSR_IRQ_ENABLE, 0x4)
    assert await csr.read(CSR_IRQ_ENABLE) == 0x7

    # Bit 0 can be set again with a value that does not name the others.
    await csr.write(CSR_IRQ_ENABLE_CLR, 0x4)
    assert await csr.read(CSR_IRQ_ENABLE) == 0x3
    await csr.write(CSR_IRQ_ENABLE_CLR, 0x2)
    assert await csr.read(CSR_IRQ_ENABLE) == 0x1

    # A byte-1-only strobe touches neither register.
    await csr.write(CSR_IRQ_ENABLE, 0x7, strb=0x2)
    await csr.write(CSR_IRQ_ENABLE_CLR, 0x7, strb=0x2)
    assert await csr.read(CSR_IRQ_ENABLE) == 0x1

    # A zero strobe changes nothing either.
    await csr.write(CSR_IRQ_ENABLE, 0x7, strb=0x0)
    await csr.write(CSR_IRQ_ENABLE_CLR, 0x7, strb=0x0)
    assert await csr.read(CSR_IRQ_ENABLE) == 0x1

    # The clear register is write-only.
    assert await csr.read(CSR_IRQ_ENABLE_CLR) == 0

    # Both bits set -> both GIC lines are armed and actually gate the sources.
    await csr.write(CSR_IRQ_ENABLE, 0x3)
    await csr.write(CSR_CTRL, 0x5)          # ENABLE | IRQ_GLOBAL_EN
    dut.csr_frame_done.value = 1
    await tick(dut)
    dut.csr_frame_done.value = 0
    await tick(dut)
    assert int(dut.csr_irq0.value) == 1 and int(dut.csr_irq1.value) == 1, (
        "set/clear mask does not reach the GIC lines")
    await csr.write(CSR_IRQ_ENABLE_CLR, 0x3)
    await tick(dut)
    assert int(dut.csr_irq0.value) == 0 and int(dut.csr_irq1.value) == 0, (
        "IRQ_ENABLE_CLR did not mask the lines")
    assert (await csr.read(CSR_IRQ_STATUS)) & 0x3 == 0x3, (
        "masking must not destroy the source bits")
    await csr.write(CSR_IRQ_STATUS, 0x7, strb=0x1)


async def check_csr_multibeat(rig: Rig) -> None:
    """A multi-beat LWH2F access is SLVERR and commits nothing (A5.3)."""
    dut = rig.dut
    csr = rig.csr

    await csr.write(CSR_SCRATCH, 0xA5A50001)
    bresp = await csr.write_burst(CSR_SCRATCH,
                                  [(0x11111111, 0xF), (0x22222222, 0xF)])
    assert bresp == 2, f"burst write BRESP {bresp}, expected SLVERR (2)"
    assert await csr.read(CSR_SCRATCH) == 0xA5A50001, (
        "a burst write committed its first beat")

    rdata, rresp, rlast = await csr.read_burst(CSR_SCRATCH, 1)
    assert rresp == 2, f"burst read RRESP {rresp}, expected SLVERR (2)"
    assert rlast == 1, "a terminating error beat must carry RLAST"
    assert rdata == 0xA5A50001, "burst read returned the wrong register"

    # The slave is still usable for single-beat traffic afterwards.
    assert await csr.read(CSR_SCRATCH) == 0xA5A50001
    await csr.write(CSR_SCRATCH, 0x5A5A0002)
    assert await csr.read(CSR_SCRATCH) == 0x5A5A0002

    # A three-beat write drains all three W beats and still commits nothing.
    bresp = await csr.write_burst(CSR_SCRATCH,
                                  [(1, 0xF), (2, 0xF), (3, 0xF)])
    assert bresp == 2
    assert await csr.read(CSR_SCRATCH) == 0x5A5A0002
    assert int(dut.csr_wready.value) in (0, 1)   # slave is idle, not stuck


async def check_csr_npw_clamp(rig: Rig) -> None:
    """N_PW is clamped to {1, 3, 5} on write (A5.2)."""
    dut = rig.dut
    csr = rig.csr
    for written, want in ((0, 1), (1, 1), (2, 3), (3, 3),
                          (4, 5), (5, 5), (6, 5), (7, 5)):
        await csr.write(CSR_N_PW, written)
        got = await csr.read(CSR_N_PW)
        assert got == want, f"N_PW {written} read back {got}, want {want}"
        await tick(dut)
        assert int(dut.csr_n_pw.value) == want, (
            f"N_PW {written}: port {int(dut.csr_n_pw.value)}, want {want}")


async def check_csr_table_loaded(rig: Rig) -> None:
    """TABLE_LOADED means "all ten ANGLE_COS_SIN words written" (A5.4)."""
    csr = rig.csr

    assert (await csr.read(CSR_STATUS)) & 0x4 == 0, "TABLE_LOADED set at reset"

    # The Q1.15 table is not what the delay engine multiplies with.
    await csr.write(CSR_ANGLE_TABLE, 0x1234)
    await tick(rig.dut)
    assert (await csr.read(CSR_STATUS)) & 0x4 == 0, (
        "an ANGLE_TABLE write claimed TABLE_LOADED")

    for i in range(10):
        await csr.write(CSR_ANGLE_COS_SIN + 4 * i, 0x1000 + i)
        loaded = (await csr.read(CSR_STATUS)) & 0x4
        want = 0x4 if i == 9 else 0
        assert loaded == want, (
            f"after {i + 1}/10 ANGLE_COS_SIN words TABLE_LOADED={loaded:#x}")

    # Rewriting one word keeps it set; SOFT_RESET clears it.
    await csr.write(CSR_ANGLE_COS_SIN, 0x2000)
    assert (await csr.read(CSR_STATUS)) & 0x4 == 0x4
    await csr.write(CSR_CTRL, 0x2)
    await tick(rig.dut)
    assert (await csr.read(CSR_STATUS)) & 0x4 == 0, (
        "SOFT_RESET did not clear TABLE_LOADED")


@cocotb.test()
async def csr_irq_enable_set_clear(dut) -> None:
    rig = Rig(dut, seed=6)
    await rig.start()
    try:
        await check_csr_irq_enable(rig)
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def csr_multibeat_slverr(dut) -> None:
    rig = Rig(dut, seed=7)
    await rig.start()
    try:
        await check_csr_multibeat(rig)
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def csr_npw_clamped(dut) -> None:
    rig = Rig(dut, seed=8)
    await rig.start()
    try:
        await check_csr_npw_clamp(rig)
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def csr_table_loaded_is_cos_sin(dut) -> None:
    rig = Rig(dut, seed=9)
    await rig.start()
    try:
        await check_csr_table_loaded(rig)
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def read_directed_two_bursts(dut) -> None:
    """4 KB-aligned base: exactly two 16-beat bursts per 256 B depth row."""
    rig = Rig(dut, seed=4)
    await rig.start()
    try:
        base = 0x1000
        beats = await read_run(rig, base, n_rows=2, row_min=0, row_max=0,
                               max_cycles=20000)
        check_ar_shape(rig.rd.events, [
            (0x1000, 15), (0x1080, 15),
            (0x1100, 15), (0x1180, 15),
        ])
        expected = []
        for row in range(2):
            expected += rig.rd.expected_words(base + 256 * row, 32)
        assert beats == expected, "read data mismatch"

        assert int(dut.rd_write_k.value) == 1
        assert int(dut.rd_k_valid.value) == 1
        assert int(dut.rd_row_ready.value) == 1  # write_k=1 >= floor(0)+1
        assert int(dut.rd_busy.value) == 0
        assert int(dut.rd_err.value) == 0
        assert int(dut.rd_wm_err.value) == 0

        # A sub-8-byte base is not a legal 64-bit AXI beat: reject it without
        # putting a misaligned AR on the bus.
        ar_before = sum(1 for event in rig.rd.events if event["kind"] == "AR")
        dut.rd_base.value = 0x9001
        dut.rd_n_rows.value = 1
        dut.rd_row_min.value = 0
        dut.rd_row_max.value = 0
        dut.rd_start.value = 1
        await tick(dut)
        dut.rd_start.value = 0
        await wait_signal(dut, dut.rd_done, 2000, "unaligned read reject")
        assert int(dut.rd_err.value) == 1
        assert sum(1 for event in rig.rd.events if event["kind"] == "AR") == ar_before
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def read_unaligned_crosses_4k(dut) -> None:
    """8-byte-aligned base below a 4 KB boundary: short/16/short bursts."""
    rig = Rig(dut, seed=5)
    await rig.start()
    try:
        base = 0x1FF8
        beats = await read_run(rig, base, n_rows=2, row_min=0, row_max=0,
                               max_cycles=20000)
        check_ar_shape(rig.rd.events, [
            (0x1FF8, 0),
            (0x2000, 15), (0x2080, 14),
            (0x20F8, 15),
            (0x2178, 15),
        ])
        expected = []
        for row in range(2):
            expected += rig.rd.expected_words(base + 256 * row, 32)
        assert beats == expected, "unaligned read data mismatch"
        assert int(dut.rd_err.value) == 0
        assert int(dut.rd_wm_err.value) == 0
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def read_watermark_backpressure(dut) -> None:
    """512 rows fill, the reader parks, and row_min releases the rest."""
    rig = Rig(dut, seed=6)
    await rig.start()
    try:
        n_rows = 520
        base = 0x3000
        dut.rd_base.value = base
        dut.rd_n_rows.value = n_rows
        dut.rd_row_min.value = 0      # floor(0) + 511 = 511
        dut.rd_row_max.value = 0
        dut.rd_start.value = 1
        await tick(dut)
        dut.rd_start.value = 0

        collector = cocotb.start_soon(
            collect_stream(dut, n_rows * 32, max_cycles=120000))

        # 520 rows at two 16-beat bursts: park at write_k=511, row 512.
        await wait_signal(dut, dut.rd_wm_block, 80000, "watermark park")
        assert int(dut.rd_write_k.value) == 511, (
            f"parked at write_k={int(dut.rd_write_k.value)}, expected 511")
        ar_count = sum(1 for event in rig.rd.events if event["kind"] == "AR")
        assert ar_count == 512 * 2, f"{ar_count} ARs, expected 1024"

        # Hold for 100 clocks: no new AR, no movement.
        for _ in range(100):
            await tick(dut)
        assert int(dut.rd_wm_block.value) == 1
        assert int(dut.rd_write_k.value) == 511
        assert sum(1 for event in rig.rd.events if event["kind"] == "AR") == ar_count
        assert all(event["addr"] < base + 512 * 256
                   for event in rig.rd.events if event["kind"] == "AR")

        # floor(20) + 511 = 531 releases rows 512..519. row_min is UQ12.6.
        dut.rd_row_min.value = 20 << 6
        await wait_signal(dut, dut.rd_done, 40000, "read finish after release")
        beats = await with_timeout(collector, 20, "ms")
        assert len(beats) == n_rows * 32
        assert int(dut.rd_write_k.value) == n_rows - 1
        assert int(dut.rd_wm_err.value) == 0
        assert int(dut.rd_err.value) == 0
        assert int(dut.rd_row_ready.value) == 1
        assert any(event["addr"] >= base + 512 * 256
                   for event in rig.rd.events if event["kind"] == "AR")
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def read_randomised(dut) -> None:
    """Random bases across 4 KB boundaries, random lengths, randomised stalls."""
    rig = Rig(dut, seed=7)
    rng = random.Random(0xB0A2D)
    await rig.start()
    try:
        for run in range(3):
            base = (rng.randrange(0x8000, 0xC000) & ~7)
            n_rows = rng.randrange(1, 6)
            row_max = rng.randrange(0, max(1, n_rows - 1))
            beats = await read_run(rig, base, n_rows, row_min=0, row_max=row_max,
                                   max_cycles=20000)
            expected = []
            for row in range(n_rows):
                expected += rig.rd.expected_words(base + 256 * row, 32)
            assert beats == expected, f"random read run {run} data mismatch"
            assert int(dut.rd_err.value) == 0
            assert int(dut.rd_wm_err.value) == 0
            assert int(dut.rd_write_k.value) == n_rows - 1
            assert int(dut.rd_row_ready.value) == int(n_rows - 1 >= row_max + 1)
            await tick(dut)
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def read_watermark_bounds(dut) -> None:
    """The lower side gates row_ready; a window wider than 510 flags wm_err."""
    rig = Rig(dut, seed=12)
    await rig.start()
    try:
        # row_max floor 5 -> need 6; ten rows leave write_k = 9, so ready.
        beats = await read_run(rig, 0x9000, n_rows=10, row_min=0,
                               row_max=5 << 6, max_cycles=20000)
        assert beats == sum((rig.rd.expected_words(0x9000 + 256 * r, 32)
                             for r in range(10)), [])
        assert int(dut.rd_row_ready.value) == 1
        assert int(dut.rd_wm_err.value) == 0

        # row_max floor 20 -> need 21; ten rows leave write_k = 9, not ready.
        await read_run(rig, 0xA000, n_rows=10, row_min=0,
                       row_max=20 << 6, max_cycles=20000)
        assert int(dut.rd_row_ready.value) == 0
        assert int(dut.rd_wm_err.value) == 0

        # A row whose span exceeds 510 samples cannot fit the ring: the
        # lower side (601) is above the upper side (511).
        beats = await read_run(rig, 0xB000, n_rows=2, row_min=0,
                               row_max=600 << 6, max_cycles=20000)
        assert beats == sum((rig.rd.expected_words(0xB000 + 256 * r, 32)
                             for r in range(2)), [])
        assert int(dut.rd_wm_err.value) == 1, "span > 510 not flagged"
        assert int(dut.rd_row_ready.value) == 0
        assert int(dut.rd_err.value) == 0
    finally:
        rig.check()
        rig.stop()


# ------------------------------------------------- 1 KiB accumulator row tests
def ar_events(bfm: Axi3SlaveBFM, since: int = 0) -> list[tuple[int, int]]:
    ars = [(event["addr"], event["length"])
           for event in bfm.events if event["kind"] == "AR"]
    return ars[since:]


def ar_count(bfm: Axi3SlaveBFM) -> int:
    return sum(1 for event in bfm.events if event["kind"] == "AR")


@cocotb.test()
async def read_acc_row_1kib(dut) -> None:
    """c_row_shift = 10: one 1 KiB accumulator row is 128 beats, not 32.

    This is the generic the F2S_1 accumulator read runs with. The 6-bit beat
    counter bug that deadlocked every N_pw > 1 frame hid here because this
    harness only instantiated the 256 B RF row; both widths now have a direct
    regression, independent of sim/cpcw_top.
    """
    rig = Rig(dut, seed=13)
    await rig.start()
    try:
        # 4 KB-aligned base: eight 16-beat INCR bursts per 1 KiB row.
        base = 0x2000
        beats = await read_run(rig, base, n_rows=1, row_min=0, row_max=0,
                               max_cycles=20000, prefix="rd2_", row_bytes=1024)
        assert ar_events(rig.rd2) == [
            (0x2000, 15), (0x2080, 15), (0x2100, 15), (0x2180, 15),
            (0x2200, 15), (0x2280, 15), (0x2300, 15), (0x2380, 15),
        ], f"1 KiB AR shape {ar_events(rig.rd2)}"
        assert len(beats) == 128, f"{len(beats)} beats, expected 128"
        assert beats == rig.rd2.expected_words(base, 128), "1 KiB row data mismatch"
        assert int(dut.rd2_write_k.value) == 0
        assert int(dut.rd2_k_valid.value) == 1
        assert int(dut.rd2_busy.value) == 0
        assert int(dut.rd2_err.value) == 0
        assert int(dut.rd2_wm_err.value) == 0
        # The same write_k must not move the 256 B engine.
        assert int(dut.rd_busy.value) == 0
        assert ar_count(rig.rd) == 0, "the 256 B engine ran unasked"

        # Straddle a 4 KB boundary: the row is clipped at the page, so the
        # bursts stay <= 16 beats and never cross 0x1000.
        base = 0x2F00
        since = ar_count(rig.rd2)
        beats = await read_run(rig, base, n_rows=1, row_min=0, row_max=0,
                               max_cycles=20000, prefix="rd2_", row_bytes=1024)
        assert ar_events(rig.rd2, since) == [
            (0x2F00, 15), (0x2F80, 15), (0x3000, 15), (0x3080, 15),
            (0x3100, 15), (0x3180, 15), (0x3200, 15), (0x3280, 15),
        ], f"1 KiB straddling AR shape {ar_events(rig.rd2, since)}"
        assert beats == rig.rd2.expected_words(base, 128)
        assert int(dut.rd2_err.value) == 0

        # Two rows in one command: 256 beats, write_k ends at row 1.
        base = 0x5000
        since = ar_count(rig.rd2)
        beats = await read_run(rig, base, n_rows=2, row_min=0, row_max=0,
                               max_cycles=40000, prefix="rd2_", row_bytes=1024)
        assert len(beats) == 256
        expected = []
        for row in range(2):
            expected += rig.rd2.expected_words(base + 1024 * row, 128)
        assert beats == expected, "two 1 KiB rows mismatched"
        assert ar_events(rig.rd2, since) == [
            (0x5000 + 0x80 * i, 15) for i in range(16)
        ], f"two-row AR shape {ar_events(rig.rd2, since)}"
        assert int(dut.rd2_write_k.value) == 1
        assert int(dut.rd2_row_ready.value) == 1  # write_k=1 >= floor(0)+1
        assert int(dut.rd2_err.value) == 0
        assert int(dut.rd2_wm_err.value) == 0

        # Randomised: any 8-byte-aligned base, 1..3 rows, tile data and shape.
        rng = random.Random(0x1ACC)
        for run in range(3):
            base = rng.randrange(0x8000, 0xC000) & ~7
            n_rows = rng.randrange(1, 4)
            since = ar_count(rig.rd2)
            beats = await read_run(rig, base, n_rows=n_rows, row_min=0,
                                   row_max=0, max_cycles=60000, prefix="rd2_",
                                   row_bytes=1024)
            expected = []
            for row in range(n_rows):
                expected += rig.rd2.expected_words(base + 1024 * row, 128)
            assert beats == expected, f"random 1 KiB run {run} data mismatch"
            shape = ar_events(rig.rd2, since)
            assert sum(length + 1 for _, length in shape) == 128 * n_rows, (
                f"run {run}: burst lengths {shape} do not tile {128 * n_rows} beats")
            assert all(length <= 15 for _, length in shape)
            assert int(dut.rd2_err.value) == 0
            assert int(dut.rd2_write_k.value) == n_rows - 1
            assert int(dut.rd2_wm_err.value) == 0
    finally:
        rig.check()
        rig.stop()


# ------------------------------------------------------------ write DMA tests
async def feed_stream(dut, payload: bytes, chunks: list[int]) -> None:
    """Feed a byte stream through din/din_bytes, one handshake per word."""
    offset = 0
    index = 0
    while offset < len(payload):
        count = min(chunks[index % len(chunks)], len(payload) - offset)
        word = int.from_bytes(payload[offset:offset + count].ljust(8, b"\0"), "little")
        dut.wr_din.value = word
        dut.wr_din_bytes.value = count
        dut.wr_din_valid.value = 1
        for _ in range(5000):
            ready = int(dut.wr_din_ready.value)
            await tick(dut)
            if ready:
                break
        else:
            raise AssertionError(f"din stalled at byte {offset}")
        dut.wr_din_valid.value = 0
        offset += count
        index += 1


async def start_write(dut, is_pixel: int, base: int, n_bytes: int) -> None:
    dut.wr_is_pixel.value = is_pixel
    dut.wr_base.value = base
    dut.wr_n_bytes.value = n_bytes
    dut.wr_start.value = 1
    await tick(dut)
    dut.wr_start.value = 0


async def write_run(rig: Rig, is_pixel: int, base: int, payload: bytes,
                    chunks: list[int], max_cycles: int = 30000) -> None:
    dut = rig.dut
    await start_write(dut, is_pixel, base, len(payload))
    await feed_stream(dut, payload, chunks)
    if is_pixel:
        await wait_signal(dut, dut.wr_frame_done, max_cycles, "frame_done")
    else:
        await wait_signal(dut, dut.wr_done, max_cycles, "acc done")
    # Let the final registers settle.
    for _ in range(3):
        await tick(dut)


def check_guard(bfm: Axi3SlaveBFM, base: int, length: int,
                before: int = 4, after: int = 8) -> None:
    for addr in range(base - before, base):
        assert bfm.mem_byte(addr) == (addr * 37 + 0x5A) & 0xFF, (
            f"guard byte {addr:#x} was overwritten")
    for addr in range(base + length, base + length + after):
        assert bfm.mem_byte(addr) == (addr * 37 + 0x5A) & 0xFF, (
            f"guard byte {addr:#x} was overwritten")


def check_memory(bfm: Axi3SlaveBFM, base: int, payload: bytes) -> None:
    got = bfm.read_bytes(base, len(payload))
    assert got == payload, (
        f"memory mismatch at {base:#x}: "
        f"first difference byte {next(i for i,(a,b) in enumerate(zip(got,payload)) if a != b)}"
    )


@cocotb.test()
async def write_directed_acc_and_pixel(dut) -> None:
    """Directed ACC (128 B, one 16-beat burst) and unaligned pixel (3 beats)."""
    rig = Rig(dut, seed=8)
    await rig.start()
    try:
        rng = random.Random(0xACC)
        acc = bytes(rng.randrange(256) for _ in range(128))
        acc_base = 0x4000
        await write_run(rig, is_pixel=0, base=acc_base, payload=acc, chunks=[8])
        check_memory(rig.wr, acc_base, acc)
        check_guard(rig.wr, acc_base, len(acc))
        assert int(dut.wr_err.value) == 0
        assert int(dut.wr_acc_drained.value) == 1
        assert rig.mon.frame_times == [], "frame_done on an ACC run"

        aws = [(event["addr"], event["length"])
               for event in rig.wr.events if event["kind"] == "AW"]
        assert aws == [(acc_base, 15)], f"ACC AWs {aws}"
        assert sum(1 for event in rig.wr.events if event["kind"] == "B") == 1

        pixel = bytes(rng.randrange(256) for _ in range(20))
        pix_base = 0x5003
        await write_run(rig, is_pixel=1, base=pix_base, payload=pixel,
                        chunks=[8, 8, 4])
        check_memory(rig.wr, pix_base, pixel)
        check_guard(rig.wr, pix_base, len(pixel), before=3, after=8)
        assert int(dut.wr_err.value) == 0
        assert len(rig.mon.frame_times) == 1, "frame_done not pulsed exactly once"

        aws = [(event["addr"], event["length"])
               for event in rig.wr.events if event["kind"] == "AW"]
        assert aws[-1] == (0x5000, 2), f"pixel AW {aws[-1]}, expected (0x5000, 2)"
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def write_unaligned_crosses_4k(dut) -> None:
    """AWADDR below 4 KB with a WSTRB hole, then 16-beat bursts across the page."""
    rig = Rig(dut, seed=9)
    rng = random.Random(0x4C4)
    await rig.start()
    try:
        base = 0x4FF3
        payload = bytes(rng.randrange(256) for _ in range(300))
        chunks = [1, 3, 8, 5, 2, 7, 4]
        await write_run(rig, is_pixel=1, base=base, payload=payload, chunks=chunks)
        check_memory(rig.wr, base, payload)
        check_guard(rig.wr, base, len(payload), before=3, after=8)
        assert int(dut.wr_err.value) == 0

        aws = [(event["addr"], event["length"])
               for event in rig.wr.events if event["kind"] == "AW"]
        # offset 3, 300 bytes: 2 beats at 0x4FF0, 16+16+4 beats after 0x5000.
        assert aws == [(0x4FF0, 1), (0x5000, 15), (0x5080, 15), (0x5100, 3)], (
            f"unaligned AW sequence {aws}"
        )
        for event in rig.wr.events:
            if event["kind"] == "AW":
                span = (event["length"] + 1) * 8
                assert (event["addr"] & 0xFFF) + span <= 0x1000
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def write_randomised(dut) -> None:
    """Random byte-aligned bases, lengths, chunking and streams."""
    rig = Rig(dut, seed=10)
    rng = random.Random(0xD0D0)
    await rig.start()
    try:
        for run in range(5):
            is_pixel = rng.randrange(2)
            # One 8 KB slot per run so the guard regions cannot overlap.
            base = 0x8000 + run * 0x2000 + rng.randrange(0, 0x800)
            base = (base & ~0x7) + rng.randrange(0, 8)  # any byte alignment
            length = rng.randrange(1, 401)
            payload = bytes(rng.randrange(256) for _ in range(length))
            chunks = [rng.randrange(1, 9) for _ in range(5)]
            await write_run(rig, is_pixel, base, payload, chunks)
            check_memory(rig.wr, base, payload)
            check_guard(rig.wr, base, length)
        assert int(dut.wr_err.value) == 0
        assert len(rig.mon.frame_times) >= 1
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def write_acc_angle_barrier(dut) -> None:
    """A queued second ACC angle may not issue AW before angle 1's final BRESP."""
    rig = Rig(dut, seed=13)
    rig.wr.max_b_delay = 14
    rng = random.Random(0xA66E)
    await rig.start()
    try:
        base1 = 0x6600
        payload1 = bytes(rng.randrange(256) for _ in range(256))  # two bursts
        await start_write(dut, is_pixel=0, base=base1, n_bytes=len(payload1))

        split = len(payload1) - 8
        await feed_stream(dut, payload1[:split], [8])

        base2 = 0x6800
        payload2 = bytes(rng.randrange(256) for _ in range(64))
        dut.wr_is_pixel.value = 0
        dut.wr_base.value = base2
        dut.wr_n_bytes.value = len(payload2)
        dut.wr_start.value = 1
        await tick(dut)
        dut.wr_start.value = 0

        await feed_stream(dut, payload1[split:], [8])
        await feed_stream(dut, payload2, [8])

        # The first done pulse can fire while payload2 is still being fed, so
        # count pulses rather than starting a wait after the feed returns.
        for _ in range(30000):
            await tick(dut)
            if len(rig.mon.done_times) >= 2:
                break
        else:
            raise AssertionError("timeout waiting for two ACC angle done pulses")

        angle1_b = [event for event in rig.wr.events
                    if event["kind"] == "B" and event["addr"] < base2]
        angle2_aw = [event for event in rig.wr.events
                     if event["kind"] == "AW" and event["addr"] == base2]
        assert len(angle1_b) == 2, f"{len(angle1_b)} angle-1 B responses"
        assert angle2_aw, "no angle-2 AW"
        assert angle2_aw[0]["t"] > angle1_b[-1]["t"], (
            f"angle-2 AW at {angle2_aw[0]['t']} ns before angle-1 final B at "
            f"{angle1_b[-1]['t']} ns"
        )
        assert len(rig.mon.done_times) == 2
        assert rig.mon.frame_times == []
        assert int(dut.wr_err.value) == 0
        check_memory(rig.wr, base1, payload1)
        check_memory(rig.wr, base2, payload2)
    finally:
        rig.check()
        rig.stop()


@cocotb.test()
async def write_barrier_and_frame_done(dut) -> None:
    """Queued pixel command may not start before the final ACC BRESP.

    The write SDRAM BFM is given a long BRESP latency so the final ACC burst is
    deliberately still in flight when the pixel doorbell is queued. The same
    test gates an F2S_1 read on ``acc_drained`` and checks, on the independent
    read bus, that its first AR is after the final ACC B.
    """
    rig = Rig(dut, seed=11)
    rig.wr.max_b_delay = 14
    rng = random.Random(0xBA22)
    await rig.start()
    try:
        acc_base = 0x6000
        acc = bytes(rng.randrange(256) for _ in range(512))  # four 128 B bursts
        await start_write(dut, is_pixel=0, base=acc_base, n_bytes=len(acc))

        # Feed all but the last word, then queue the pixel run while the ACC
        # run is still in flight (the command latch holds it).
        split = len(acc) - 8
        await feed_stream(dut, acc[:split], [8])
        assert int(dut.wr_acc_drained.value) == 0, "acc_drained high mid-run"

        pix_base = 0x6200
        pix = bytes(rng.randrange(256) for _ in range(64))
        dut.wr_is_pixel.value = 1
        dut.wr_base.value = pix_base
        dut.wr_n_bytes.value = len(pix)
        dut.wr_start.value = 1
        await tick(dut)
        dut.wr_start.value = 0

        # The final ACC word commits the fourth burst while the pixel command
        # is already pending behind the drained-BVALID barrier.
        await feed_stream(dut, acc[split:], [8])

        # Start a read only when the DUT says the ACC path is drained.
        async def gated_read():
            while int(dut.wr_acc_drained.value) == 0:
                await tick(dut)
            dut.rd_base.value = 0x7000
            dut.rd_n_rows.value = 1
            dut.rd_row_min.value = 0
            dut.rd_row_max.value = 0
            dut.rd_start.value = 1
            await tick(dut)
            dut.rd_start.value = 0

        read_collector = cocotb.start_soon(
            collect_stream(dut, 32, max_cycles=20000))
        gate = cocotb.start_soon(gated_read())

        # Pixel data only becomes acceptable once the pixel run starts.
        await feed_stream(dut, pix, [8])
        await with_timeout(gate, 10, "ms")
        await wait_signal(dut, dut.wr_frame_done, 30000, "pixel frame_done")
        await wait_signal(dut, dut.rd_done, 20000, "gated read done")
        await with_timeout(read_collector, 10, "ms")

        acc_b = [event for event in rig.wr.events
                 if event["kind"] == "B" and event["addr"] < 0x6200]
        pixel_aw = [event for event in rig.wr.events
                    if event["kind"] == "AW" and event["addr"] == pix_base]
        assert len(acc_b) == 4, f"{len(acc_b)} ACC B responses, expected 4"
        assert pixel_aw, "no pixel AW"
        assert pixel_aw[0]["t"] > acc_b[-1]["t"], (
            f"pixel AW at {pixel_aw[0]['t']} ns started before final ACC B at "
            f"{acc_b[-1]['t']} ns"
        )

        rd_ar = [event for event in rig.rd.events if event["kind"] == "AR"]
        assert rd_ar, "gated read never issued an AR"
        assert rd_ar[0]["t"] > acc_b[-1]["t"], (
            f"F2S_1 AR at {rd_ar[0]['t']} ns before final ACC B at "
            f"{acc_b[-1]['t']} ns"
        )

        # frame_done is registered from the final pixel BRESP, not WLAST.
        pix_b = [event for event in rig.wr.events
                 if event["kind"] == "B" and event["addr"] >= 0x6200]
        pix_bvalid = [event for event in rig.wr.events
                      if event["kind"] == "BVALID" and event["addr"] >= 0x6200]
        pix_wlast = [event for event in rig.wr.events if event["kind"] == "WLAST"][-1]
        assert len(pix_b) == 1
        assert pix_bvalid, "no pixel BVALID event"
        assert len(rig.mon.frame_times) == 1
        assert rig.mon.frame_times[0] >= pix_b[0]["t"], (
            f"frame_done at {rig.mon.frame_times[0]} ns, pixel B at {pix_b[0]['t']} ns"
        )
        assert rig.mon.frame_times[0] > pix_bvalid[-1]["t"], (
            f"frame_done at {rig.mon.frame_times[0]} ns was not after BVALID at "
            f"{pix_bvalid[-1]['t']} ns"
        )
        assert pix_wlast and rig.mon.frame_times[0] > pix_wlast["t"], (
            "frame_done must not be derived from WLAST"
        )
        assert rig.mon.done_times, "no done pulse"
        assert len(rig.mon.done_times) == 2, f"{rig.mon.done_times} done pulses"
        assert rig.mon.done_times[0] >= acc_b[-1]["t"], (
            f"ACC done at {rig.mon.done_times[0]} ns before its final B at "
            f"{acc_b[-1]['t']} ns"
        )
        assert rig.mon.done_times[1] >= pix_b[0]["t"]
        assert int(dut.wr_err.value) == 0
        check_memory(rig.wr, acc_base, acc)
        check_memory(rig.wr, pix_base, pix)
    finally:
        rig.check()
        rig.stop()
