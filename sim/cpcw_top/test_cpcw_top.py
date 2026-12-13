"""End-to-end CPWC frame tests against host/ref_fixed.py.

Two BFMs drive the production core:

* ``Lwh2fMasterBFM``  - the CSR window (32-bit AXI3, out-of-order AW/W);
* ``Axi3SlaveBFM`` x3 - random-latency SDRAM behind F2S_0/1/2, sharing one
  sparse byte memory so an ACC_POOL write by F2S_2 is visible to the F2S_1
  reader.

The model is ``host/ref_fixed.py`` on the same 256-column lateral grid and the
same first R rows of the tue-carotid geometry that the fabric's reset ROM
holds.  Every frame compares uint8 pixels, FRAME_PEAK_ENV and FRAME_SEQ at
0 LSB (the harness fails on any pixel more than 1 LSB out); the 2-frame test
additionally proves that the second frame is compressed against the first
frame's envelope peak (the lagged LOG_REF_PEAK contract), and the single-frame
tests arm with the model peak so the pixels and peak of one frame are directly
comparable.  Both also pin the FRAME_SEQ phase: the pixels of the frame that
just completed are in bank ``(FRAME_SEQ - 1) & 1``, never ``FRAME_SEQ & 1``
(ADR-0003 amendment 2026-11-24).

Default ``make`` runs scaled-row smoke frames (fast).  ``CPCW_TOP_SLOW=1``
runs the full 256 x 768 frame.

The A1-A5 correctness pass (ADR-0003 amendment 2026-12-12) added four checks
that the old fabric failed:

* ``acc_pool_*`` compares ``ACC_POOL`` against ``res.i_q4`` **bit for bit** at
  ``N_pw`` 1, 3 and 5.  The final angle used to write nothing, so ``N_pw = 1``
  left the pool empty and ``N_pw = 5`` was one angle short (A1).  The two-frame
  case also proves the ``ACC0``/``ACC1`` isolation: after frame 1, the bank of
  frame 0 still holds frame 0 (A2).
* ``midframe_cos_sin_log_mode_latched`` overwrites ``ANGLE_COS_SIN`` and
  ``LOG_MODE`` while the frame runs; the frame must still be the armed frame
  (A4).
* ``npw_six_clamps_to_five`` writes ``N_PW = 6`` and checks the clamped 5-angle
  frame is bit-exact (A5.2).
* ``soft_reset_drained_abort`` parks a frame on the watermark error, recovers it
  with ``CONTROL.SOFT_RESET`` and proves the next frame is bit-exact (A3).
"""

from __future__ import annotations

import os
import random
import re
from pathlib import Path

import cocotb
import numpy as np
from cocotb.clock import Clock
from cocotb.triggers import RisingEdge, Timer
from cocotb.utils import get_sim_time

from host import ref_fixed as fx
from host.dataset import Dataset
from host import ref_fp64 as fp

CLK_PERIOD_NS = 10

# True once any test has called program_geom(). C_DEFAULT_GEOM is the M10K
# power-up image of row_geom_table, and a CSR write replaces an entry in place:
# there is no reset path back to the aggregate, so a ROM test that runs after a
# programmed test would silently compare against another test's geometry.
_geom_programmed = False

# CSR offsets (sw/include/us_csr_map.h, ADR-0003)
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
CSR_SCRATCH = 0x064
CSR_ANGLE_COS_SIN = 0x070
CSR_LOG_REF = 0x098
CSR_FRAME_PEAK = 0x09C
CSR_GEOM_ROW = 0x168
CSR_GEOM_SEL = 0x16C
CSR_GEOM_DATA = 0x170
CSR_GEOM_WE = 0x174

CTRL_ARM = 0x0000_000D          # ENABLE | IRQ_GLOBAL_EN | SINGLE_SHOT

# Pool addresses used by the fixture (arbitrary, 8-byte aligned, distinct).
RF_A = 0x0010_0000
RF_B = 0x0040_0000
ACC = 0x0100_0000
PIX_A = 0x0200_0000
PIX_B = 0x0240_0000
PIX_BANKS = (PIX_A, PIX_B)


def completed_bank(frame_seq: int) -> int:
    """Bank of record for a FRAME_SEQ read-back (ADR-0003, amendment 2026-11-24).

    The sequencer increments FRAME_SEQ in FRAME_END, so after frame k the
    register already reads k + 1 while the pixels of frame k are still in bank
    k & 1. Software reads bank 0 for the first completed frame (FRAME_SEQ == 1)
    and alternates from there; FRAME_SEQ == 0 means "nothing completed yet" and
    never names a bank. Defect C2 in docs/journal/2026-11-24.md is exactly this
    off-by-one, so the harness states the rule once, here.
    """
    assert frame_seq >= 1, f"FRAME_SEQ {frame_seq} does not name a bank"
    return (frame_seq - 1) & 1

ANGLE_STRIDE = 0x0007_0000       # 448 KiB per angle
ACC_ROW = 1024
# ACC0 -> ACC1 offset, from the documented layout: US_POOL_ACC1_OFFSET
# (0x586000) - US_POOL_ACC_OFFSET (0x460000) = 0x126000.  It is NOT the
# 0xC0000 size of one bank: the two banks are not adjacent, and adding the size
# lands inside PIX_A.  Derived here from the addresses, deliberately not copied
# from the RTL constant, so a wrong stride in the RTL fails this suite.
ACC_BANK = 0x0012_6000
ACC_BANK_BYTES = 0x000C_0000     # extent of one accumulator bank
PIX_ROW = 256

# --------------------------------------------------------------------- bus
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


def now_ns() -> int:
    return int(get_sim_time(unit="ns"))


class Lwh2fMasterBFM:
    """AXI3 master for the 32-bit LWH2F CSR slave."""

    def __init__(self, dut, seed: int = 0, p_ready: float = 1.0):
        self.bus = Bus(dut, "csr_")
        self.rng = random.Random(seed)
        self.p_ready = p_ready

    async def _drive_aw(self, addr: int, ident: int) -> None:
        bus = self.bus
        bus.awid.value = ident
        bus.awaddr.value = addr
        bus.awlen.value = 0
        bus.awsize.value = 2
        bus.awburst.value = 1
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

    async def _drive_w(self, data: int, strb: int, ident: int) -> None:
        bus = self.bus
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

    async def write(self, addr: int, data: int, strb: int = 0xF,
                    ident: int = 0) -> None:
        aw = cocotb.start_soon(self._drive_aw(addr, ident))
        w = cocotb.start_soon(self._drive_w(data, strb, ident))
        await aw
        await w
        bus = self.bus
        await bus.cycle()
        for _ in range(400):
            bvalid = int(bus.bvalid.value)
            bresp = int(bus.bresp.value)
            bready = 1 if self.rng.random() < self.p_ready else 0
            bus.bready.value = bready
            await bus.cycle()
            if bvalid and bready:
                bus.bready.value = 0
                assert bresp == 0, f"BRESP {bresp} for write {addr:#x}"
                return
        raise AssertionError(f"timeout waiting for B of {addr:#x}")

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
        for _ in range(400):
            rvalid = int(bus.rvalid.value)
            rdata = int(bus.rdata.value)
            rresp = int(bus.rresp.value)
            rlast = int(bus.rlast.value)
            rready = 1 if self.rng.random() < self.p_ready else 0
            bus.rready.value = rready
            await bus.cycle()
            if rvalid and rready:
                bus.rready.value = 0
                assert rresp == 0, f"RRESP {rresp} for read {addr:#x}"
                assert rlast == 1, f"RLAST low on {addr:#x}"
                return rdata
        raise AssertionError(f"timeout waiting for R of {addr:#x}")


class Axi3SlaveBFM:
    """Random-latency AXI3 slave with a shared sparse byte memory."""

    def __init__(self, dut, prefix: str, mem: dict, seed: int = 0,
                 p_ready: float = 0.65, max_b_delay: int = 4,
                 max_r_delay: int = 3, read_channel: bool = True,
                 write_channel: bool = True):
        self.dut = dut
        self.bus = Bus(dut, prefix)
        self.prefix = prefix
        self.mem = mem
        self.rng = random.Random(seed)
        self.p_ready = p_ready
        self.max_b_delay = max_b_delay
        self.max_r_delay = max_r_delay
        self.read_channel = read_channel
        self.write_channel = write_channel
        self.events: list[dict] = []
        self.errors: list[str] = []
        self.aw_desc = None
        self.w_beats = []
        self.b_pending = False
        self.b_delay = 0
        self.b_addr = 0
        self.ar_desc = None
        self.r_delay = 0
        self.r_beat = 0
        self._tasks = []

    def mem_byte(self, addr: int) -> int:
        return self.mem.get(addr & 0xFFFFFFFF, 0)

    def write_byte(self, addr: int, value: int) -> None:
        self.mem[addr & 0xFFFFFFFF] = value & 0xFF

    def read_word(self, addr: int, nbytes: int = 8) -> int:
        return int.from_bytes(bytes(self.mem_byte(addr + i) for i in range(nbytes)),
                              "little")

    def log(self, kind: str, **fields) -> None:
        self.events.append({"kind": kind, "t": now_ns(), **fields})

    def fail(self, msg: str) -> None:
        self.errors.append(msg)

    def assert_ok(self) -> None:
        assert not self.errors, "AXI3 BFM errors:\n  " + "\n  ".join(self.errors[:12])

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
                    self.fail(f"AW {cur['addr']:#x} with a burst in flight")
                self.aw_desc = cur
                self._check_aw(cur)
                self.log("AW", addr=cur["addr"], length=cur["len"])
                self._maybe_complete_burst()
                held = None
            elif prev_valid:
                if held is None:
                    held = cur
                elif cur != held:
                    self.fail(f"AW payload changed at {cur['addr']:#x}")
            ready = 1 if self.rng.random() < self.p_ready else 0
            bus.awready.value = ready
            prev_valid = int(bus.awvalid.value)
            prev_ready = ready
            if prev_valid:
                cur = {"addr": int(bus.awaddr.value), "len": int(bus.awlen.value),
                       "size": int(bus.awsize.value),
                       "burst": int(bus.awburst.value),
                       "id": int(bus.awid.value)}
            await bus.cycle()

    def _check_aw(self, cur: dict) -> None:
        if cur["len"] > 15:
            self.fail(f"AWLEN {cur['len']} > 15")
        if cur["size"] != 3:
            self.fail(f"AWSIZE {cur['size']} != 3")
        if cur["burst"] != 1:
            self.fail(f"AWBURST {cur['burst']} != INCR")
        if cur["addr"] & 7:
            self.fail(f"AWADDR {cur['addr']:#x} not 8-byte aligned")
        span = (cur["len"] + 1) * 8
        if (cur["addr"] & 0xFFF) + span > 0x1000:
            self.fail(f"AW {cur['addr']:#x}+{span} crosses 4 KB")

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
                    self.log("WLAST")
                self._maybe_complete_burst()
            ready = 1 if self.rng.random() < self.p_ready else 0
            bus.wready.value = ready
            prev_valid = int(bus.wvalid.value)
            prev_ready = ready
            if prev_valid:
                cur = {"data": int(bus.wdata.value), "strb": int(bus.wstrb.value),
                       "last": int(bus.wlast.value), "id": int(bus.wid.value)}
            await bus.cycle()

    def _maybe_complete_burst(self) -> None:
        if self.aw_desc is None or not self.w_beats:
            return
        if not self.w_beats[-1]["last"] or self.b_pending:
            return
        desc = self.aw_desc
        beats = desc["len"] + 1
        if len(self.w_beats) != beats:
            self.fail(f"{desc['addr']:#x}: {len(self.w_beats)} beats for LEN={desc['len']}")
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
                self.log("B", addr=self.b_addr)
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
                    self.fail(f"AR {cur['addr']:#x} with a read in flight")
                self.ar_desc = cur
                self._check_ar(cur)
                self.r_delay = self.rng.randint(0, self.max_r_delay)
                self.r_beat = 0
                self.log("AR", addr=cur["addr"], length=cur["len"])
                held = None
            elif prev_valid:
                if held is None:
                    held = cur
                elif cur != held:
                    self.fail(f"AR payload changed at {cur['addr']:#x}")
            ready = 0 if self.ar_desc is not None else (
                1 if self.rng.random() < self.p_ready else 0)
            bus.arready.value = ready
            prev_valid = int(bus.arvalid.value)
            prev_ready = ready
            if prev_valid:
                cur = {"addr": int(bus.araddr.value), "len": int(bus.arlen.value),
                       "size": int(bus.arsize.value),
                       "burst": int(bus.arburst.value),
                       "id": int(bus.arid.value)}
            await bus.cycle()

    def _check_ar(self, cur: dict) -> None:
        if cur["len"] > 15:
            self.fail(f"ARLEN {cur['len']} > 15")
        if cur["size"] != 3:
            self.fail(f"ARSIZE {cur['size']} != 3")
        if cur["burst"] != 1:
            self.fail(f"ARBURST {cur['burst']} != INCR")
        if cur["addr"] & 7:
            self.fail(f"ARADDR {cur['addr']:#x} not 8-byte aligned")
        span = (cur["len"] + 1) * 8
        if (cur["addr"] & 0xFFF) + span > 0x1000:
            self.fail(f"AR {cur['addr']:#x}+{span} crosses 4 KB")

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
                    self.log("RLAST")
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
        for t in self._tasks:
            t.cancel()
        self._tasks = []


class Rig:
    def __init__(self, dut, seed: int = 1, p_ready: float = 0.65,
                 max_b_delay: int = 4, max_r_delay: int = 3):
        self.dut = dut
        self.mem: dict[int, int] = {}
        self.csr = Lwh2fMasterBFM(dut, seed=seed, p_ready=1.0)
        self.rd0 = Axi3SlaveBFM(dut, "f2s_0_", self.mem, seed=seed + 1,
                                write_channel=False)
        self.rd1 = Axi3SlaveBFM(dut, "f2s_1_", self.mem, seed=seed + 2,
                                p_ready=p_ready, write_channel=False,
                                max_r_delay=max_r_delay)
        self.rd2 = Axi3SlaveBFM(dut, "f2s_2_", self.mem, seed=seed + 3,
                                read_channel=False, p_ready=p_ready,
                                max_b_delay=max_b_delay)
        self.clock = None

    async def start(self) -> None:
        self.clock = Clock(self.dut.clk, CLK_PERIOD_NS, unit="ns")
        cocotb.start_soon(self.clock.start())
        # Drive only the test-side (master/slave-response) inputs; forcing an
        # output would fight the DUT and resolve to X.
        csr_in = ("awid", "awaddr", "awlen", "awsize", "awburst", "awlock",
                  "awcache", "awprot", "awvalid", "wid", "wdata", "wstrb",
                  "wlast", "wvalid", "bready", "arid", "araddr", "arlen",
                  "arsize", "arburst", "arlock", "arcache", "arprot",
                  "arvalid", "rready")
        f2s_in = ("arready", "rdata", "rresp", "rlast", "rid", "rvalid",
                  "awready", "wready", "bresp", "bid", "bvalid")
        for name in csr_in:
            h = getattr(self.dut, "csr_" + name, None)
            if h is not None:
                h.value = 0
        for prefix in ("f2s_0_", "f2s_1_", "f2s_2_"):
            for name in f2s_in:
                h = getattr(self.dut, prefix + name, None)
                if h is not None:
                    h.value = 0
        self.dut.rst_n.value = 0
        for _ in range(6):
            await RisingEdge(self.dut.clk)
        self.dut.rst_n.value = 1
        for _ in range(3):
            await RisingEdge(self.dut.clk)
        # Idle masters' outputs default low; the BFMs drive theirs.
        self.rd0.start()
        self.rd1.start()
        self.rd2.start()

    def stop(self) -> None:
        self.rd0.stop()
        self.rd1.stop()
        self.rd2.stop()

    def assert_ok(self) -> None:
        self.rd0.assert_ok()
        self.rd1.assert_ok()
        self.rd2.assert_ok()


# ------------------------------------------------------------------- model
def build_case(rows: int, angles_deg: list[float], seed: int = 7,
               amp: int = 2000, z0_mm: float = 5.0, z1_mm: float = 35.0,
               require_lambda4: bool = True, cols: int = 256):
    """Synthetic dataset on exactly the fabric's default geometry."""
    fs, c, fc = 31.25e6, 1540.0, 5.0e6
    pitch = 0.3e-3                       # L11-5v, exact 0.300 mm
    n_el, n_ax = 128, 1792
    element_x = (np.arange(n_el) - (n_el - 1) / 2.0) * pitch
    x = np.linspace(element_x.min(), element_x.max(), 256)[:cols]
    if rows == 768 and z0_mm == 5.0 and z1_mm == 35.0:
        z = np.linspace(5e-3, 35e-3, 768)
    else:
        z = np.linspace(z0_mm * 1e-3, z1_mm * 1e-3, rows)
    grid = fp.Grid(x=x, z=z)
    angles = np.radians(np.asarray(angles_deg, np.float64))
    rng = np.random.default_rng(seed)
    samples = rng.integers(-amp, amp + 1, (len(angles), n_ax, n_el),
                           dtype=np.int16)
    ds = Dataset(
        name="cpcw-top-fixture", probe="verasonics_l11_5v", fs=fs, fc=fc, c=c,
        element_x=element_x, angles=angles,
        t0_delays=np.zeros((len(angles), n_el)),
        initial_times=np.zeros(len(angles)),
        samples=samples,
    )
    cfg = fx.FixedConfig(gain_shift=6, ref_peak=None,
                         require_lambda_4=require_lambda4, slab_rows=128)
    geo = fx.prepare_geometry(ds, grid, cfg)
    res = fx.beamform_fixed(ds, grid, angles=list(range(len(angles))),
                            cfg=cfg, geometry=geo)
    return ds, grid, geo, res, cfg


def cos_sin(deg: float) -> tuple[int, int]:
    th = np.radians(deg)
    q = 1 << 21
    return int(round(np.cos(th) * q)), int(round(np.sin(th) * q))


def default_geometry(rows: int = 768):
    """The 256 x `rows` geometry C_DEFAULT_GEOM is generated from.

    Same probe, fs, pitch and grid origin as `build_case`, but only the first
    `rows` depth samples (z = 5 mm + i*30/767 mm), so a scaled simulation reads
    ROM rows 0..rows-1 and the model sees their real depths.
    """
    fs, c, fc = 31.25e6, 1540.0, 5.0e6
    pitch = 0.3e-3
    n_el = 128
    element_x = (np.arange(n_el) - (n_el - 1) / 2.0) * pitch
    x = np.linspace(element_x.min(), element_x.max(), 256)
    z = 5e-3 + np.arange(rows) * (30e-3 / 767.0)
    grid = fp.Grid(x=x, z=z)
    ds = Dataset(
        name="cpcw-defaults", probe="verasonics_l11_5v", fs=fs, fc=fc, c=c,
        element_x=element_x, angles=np.zeros(1),
        t0_delays=np.zeros((1, n_el)), initial_times=np.zeros(1),
        samples=np.zeros((1, 1792, n_el), np.int16),
    )
    cfg = fx.FixedConfig(gain_shift=6, ref_peak=None, require_lambda_4=True,
                         slab_rows=128)
    return fx.prepare_geometry(ds, grid, cfg)


def read_default_geom() -> np.ndarray:
    """Parse C_DEFAULT_GEOM out of the VHDL package (96-bit words, 768 rows)."""
    path = Path(__file__).resolve().parents[2] / "rtl/pkg/cpcw_defaults_pkg.vhd"
    text = path.read_text()
    body = text.split("constant C_DEFAULT_GEOM : t_geom_mem := (", 1)[1]
    body = body.split(");", 1)[0]
    words = [int(h, 16) for h in re.findall(r'x"([0-9A-Fa-f]{24})"', body)]
    assert len(words) == 768, f"C_DEFAULT_GEOM has {len(words)} rows"
    return np.array(words, dtype=object)


def geom_field(words: np.ndarray, hi: int, lo: int) -> np.ndarray:
    return np.array([(int(w) >> lo) & ((1 << (hi - lo + 1)) - 1)
                     for w in words], dtype=np.int64)


def load_rf(mem: dict[int, int], base: int, samples: np.ndarray,
            n_ang: int, n_ax: int | None = None) -> None:
    n = samples.shape[1] if n_ax is None else min(n_ax, samples.shape[1])
    for a in range(n_ang):
        raw = np.ascontiguousarray(samples[a][:n], dtype="<i2").tobytes()
        off = base + a * ANGLE_STRIDE
        mem.update({(off + i) & 0xFFFFFFFF: b for i, b in enumerate(raw)})


async def program_geom(csr, geo, angles_deg: list[float], rows: int) -> int:
    """Write the 96-bit row_geom entries for a custom (shallow) smoke grid."""
    global _geom_programmed
    _geom_programmed = True
    q = 1 << 21
    ang = [np.radians(d) for d in angles_deg]
    cs = [int(round(np.cos(t) * q)) for t in ang]
    sn = [int(round(np.sin(t) * q)) for t in ang]
    hi_last = 0
    for i in range(rows):
        z = int(geo.z_q6[i])
        inv = (1 << 22) // z
        gain = int(geo.gain_q15[i])
        lo, hi = 1 << 30, -1
        for c, s in zip(cs, sn):
            tx = (z * c + (geo.x_q6.astype(np.int64) - geo.xc_q6) * s
                  + (1 << 20)) >> 21
            sv = (geo.r_q6[:, i, :].astype(np.int64) + tx[:, None]
                  )[geo.active[:, i, :]]
            lo = min(lo, int(sv.min()))
            hi = max(hi, int(sv.max()))
        hi_last = max(hi_last, hi)
        word = (gain << 80) | (0 << 68) | ((hi & 0x1FFFF) << 51) | \
               ((lo & 0x1FFFF) << 34) | ((inv & 0x3FFFF) << 16) | (z & 0xFFFF)
        chunks = ((word >> 0) & 0xFFFFFFFF, (word >> 32) & 0xFFFFFFFF,
                  (word >> 64) & 0xFFFFFFFF, (word >> 80) & 0xFFFF)
        for sel, chunk in enumerate(chunks):
            await csr.write(CSR_GEOM_ROW, i)
            await csr.write(CSR_GEOM_SEL, sel)
            await csr.write(CSR_GEOM_DATA, chunk)
            await csr.write(CSR_GEOM_WE, 1)
    return (hi_last >> 6) + 2


async def wait_frames(dut, want: int, max_cycles: int,
                      midframe=None) -> None:
    fired = False
    for _ in range(max_cycles):
        if int(dut.dbg_frame_seq.value) >= want:
            return
        if midframe is not None and not fired and int(dut.dbg_seq_state.value) >= 8:
            fired = True
            await midframe()
        await RisingEdge(dut.clk)
    raise AssertionError(
        f"timeout: FRAME_SEQ {int(dut.dbg_frame_seq.value)} < {want} "
        f"(state {int(dut.dbg_seq_state.value)})")


async def arm_and_wait(rig: Rig, dut, npw: int, angles_deg: list[float],
                       rf_base: int, pix_base: int, log_ref: int,
                       rows: int, max_cycles: int,
                       npw_write: int | None = None,
                       midframe=None) -> tuple[int, int, int]:
    """Arm one frame and return (FRAME_PEAK_ENV, FRAME_SEQ, elapsed clocks).

    The clock count spans the CSR_CTRL write to the FRAME_SEQ increment, so it
    is the arm-to-FRAME_SEQ clock count under whatever AXI3
    backpressure the rig is driving.  It is the throughput number the Path A
    budget tests assert on.

    `npw_write` writes a different value than the depth the fixture models, so
    the N_PW clamp can be proven (write 6, run the 5-angle frame it clamps to).
    `midframe` runs once, the first time the sequencer is past ROW_GEOM, so a
    test can write a CSR in the middle of a frame.
    """
    csr = rig.csr
    for i, deg in enumerate(angles_deg):
        c, s = cos_sin(deg)
        await csr.write(CSR_ANGLE_COS_SIN + 8 * i, c & 0xFFFFFFFF)
        await csr.write(CSR_ANGLE_COS_SIN + 8 * i + 4, s & 0xFFFFFFFF)
    await csr.write(CSR_N_PW, npw if npw_write is None else npw_write)
    await csr.write(CSR_GAIN, 6)
    await csr.write(CSR_LOG_MODE, 0)
    await csr.write(CSR_LOG_REF, log_ref & 0x3FFFF)
    await csr.write(CSR_ACC_POOL, ACC)
    await csr.write(CSR_RF_POOL, rf_base)
    await csr.write(CSR_PIXEL_POOL, pix_base)
    before = int(dut.dbg_frame_seq.value)
    got_npw = await csr.read(CSR_N_PW)
    assert got_npw == npw, f"N_PW readback {got_npw} != {npw}"
    t_arm = now_ns()
    await csr.write(CSR_CTRL, CTRL_ARM)
    cb = None if midframe is None else (lambda: midframe(dut, rig))
    await wait_frames(dut, before + 1, max_cycles, midframe=cb)
    await RisingEdge(dut.clk)
    t_done = now_ns()
    assert int(dut.dbg_err.value) == 0, "sequencer/DMA error sticky bit is set"
    peak = await csr.read(CSR_FRAME_PEAK)
    seq = await csr.read(CSR_FRAME_SEQ)
    return peak, seq, (t_done - t_arm) // CLK_PERIOD_NS


def read_pixels(mem: dict[int, int], base: int, rows: int,
                cols: int) -> np.ndarray:
    raw = bytes(mem.get((base + i) & 0xFFFFFFFF, 0)
                for i in range(rows * cols))
    return np.frombuffer(raw, np.uint8).reshape(rows, cols)


def read_acc(mem: dict[int, int], base: int, rows: int,
             cols: int) -> np.ndarray:
    """The int32 compound of `cols` columns x `rows` rows from an ACC bank."""
    raw = bytes(mem.get((base + i) & 0xFFFFFFFF, 0)
                for i in range(rows * ACC_ROW))
    return np.frombuffer(raw, "<i4").reshape(rows, ACC_ROW // 4)[:, :cols]


def acc_bank_base(bank: int) -> int:
    """Physical base of accumulator bank `bank` (0 = ACC0, 1 = ACC1)."""
    return ACC + (ACC_BANK if bank else 0)


def check_acc(mem: dict[int, int], bank: int, res, rows: int,
              cols: int) -> None:
    """ACC_POOL must be bit-exact `res.i_q4`, the Q28.4 compound (A1).

    The fabric writes one 1 KiB row per output row on *every* angle now, so the
    pool holds the whole N_pw-angle compound.  A host that reads it must get
    exactly the image the pixels were made from, not one angle short (or, at
    N_pw = 1, an empty pool).
    """
    got = read_acc(mem, acc_bank_base(bank), rows, cols)
    want = np.ascontiguousarray(res.i_q4[:cols, :].T)
    if not np.array_equal(got, want):
        bad = np.argwhere(got != want)
        r, c = bad[0]
        raise AssertionError(
            f"ACC bank {bank}: {len(bad)} words differ, first at row {r} "
            f"col {c}: rtl {int(got[r, c])} != model {int(want[r, c])}")


def compare(rtl: np.ndarray, display: np.ndarray, cols: int) -> tuple[int, int]:
    # rtl[row, col] is memory order; the model is display[x, z].
    want = np.ascontiguousarray(display[:cols, :].T)          # (rows, cols)
    diff = np.abs(rtl.astype(np.int16) - want.astype(np.int16))
    return int(diff.max()), int(np.count_nonzero(diff > 1))


async def run_case(dut, rows: int, npw: int, angles_deg: list[float],
                   seed: int, two_frames: bool, z0: float = 5.0,
                   z1: float = 35.0, override: bool = False,
                   cols: int = 256, cycles: int | None = None,
                   p_ready: float = 0.65, max_b_delay: int = 4,
                   max_r_delay: int = 3, check_acc_pool: bool = False,
                   npw_write: int | None = None,
                   midframe=None) -> dict:
    rig = Rig(dut, seed=seed, p_ready=p_ready, max_b_delay=max_b_delay,
              max_r_delay=max_r_delay)
    dut.cfg_rows.value = rows
    dut.cfg_cols.value = cols
    await rig.start()
    # The ROM's row gain is normalised at the grid column nearest the array
    # centre (host/ref_fixed.prepare_geometry), so a model grid truncated to
    # `cols` is *not* the geometry the ROM holds: with cols < 256 there is no
    # centre column, the aperture sum is taken off-axis and every row gain is
    # slightly different. Programmed geometry (`override=True`) uses exactly
    # the truncated grid, so it keeps `cols`; the reset ROM must be modelled on
    # full width and compared only where the fabric writes pixels.
    model_cols = cols if override else 256
    ds, grid, geo, res, cfg = build_case(
        rows, angles_deg, seed=seed, z0_mm=z0, z1_mm=z1,
        require_lambda4=(rows == 768), cols=model_cols)
    n_ang = len(angles_deg)
    if override:
        n_ax = await program_geom(rig.csr, geo, angles_deg, rows)
    else:
        assert not _geom_programmed, (
            "default_geom test ran after program_geom(): C_DEFAULT_GEOM has "
            "already been overwritten and cannot be restored by rst_n")
        # The reader fetches exactly floor(row_max)+2 samples of the last row
        # (cpcw_sequencer ANGLE_PRE). Nothing past that can be read, so load
        # only that prefix: the emulator would otherwise stage 1,792 unused
        # samples per channel per angle.
        rmax_last = int(geom_field(read_default_geom(), 67, 51)[rows - 1])
        n_ax = min(ds.samples.shape[1], (rmax_last >> 6) + 4)
    load_rf(rig.mem, RF_A, ds.samples, n_ang, n_ax)
    peak0_model = int(res.env_mag[:cols].max())
    assert peak0_model > 0
    if cycles is None:
        cycles = 20_000 + rows * npw * 3_000
        if rows > 64:
            cycles = 3_000_000 * npw

    # Frame 0 is the calibration frame: the driver's first acquisition has no
    # previous peak, so its pixels are not used.  What it produces is the
    # fabric's own envelope peak, which frame 1 is compressed against.  The
    # single-frame case arms with the model peak as the reference instead, so
    # the frame's own pixels are directly comparable and only one frame runs.
    log_ref0 = peak0_model
    rtl_peak0, seq0, frame_cycles = await arm_and_wait(
        rig, dut, npw, angles_deg, RF_A, PIX_A, log_ref0, rows, cycles,
        npw_write=npw_write, midframe=midframe)
    assert seq0 == 1, f"FRAME_SEQ {seq0} != 1"
    # The frame just completed is FRAME_SEQ - 1 and lives in PIX bank
    # (FRAME_SEQ - 1) & 1; PIX_A was programmed for it (ADR-0003 amendment
    # 2026-11-24, C2).
    assert PIX_BANKS[completed_bank(seq0)] == PIX_A, (
        f"FRAME_SEQ {seq0} names bank {completed_bank(seq0)}, not PIX_A")
    assert rtl_peak0 > 0, "calibration frame produced a zero envelope peak"
    scale = rtl_peak0 / peak0_model
    assert 0.2 < scale < 5.0, (
        f"envelope scale {scale:.3f} outside a plausible fixed-point range")
    assert rtl_peak0 == peak0_model, (
        f"FRAME_PEAK_ENV {rtl_peak0} != model env peak {peak0_model}")

    if check_acc_pool:
        # A1: the pool holds the whole compound, in the same bank parity the
        # pixels use (A2).
        check_acc(rig.mem, completed_bank(seq0), res, rows, cols)

    # BVALID barrier: angle 0's ACC writes must all have seen their BRESP
    # before angle 1's first F2S_1 read is issued.  N_pw = 1 has no readback.
    if npw > 1:
        bwrites = [e["t"] for e in rig.rd2.events
                   if e["kind"] == "B" and e.get("addr", 0) < PIX_A]
        areads = [e["t"] for e in rig.rd1.events if e["kind"] == "AR"]
        assert len(bwrites) >= rows and areads, "no ACC write/read traffic"
        assert areads[0] > bwrites[rows - 1], (
            "F2S_1 read issued before angle 0's final ACC BRESP")

    if two_frames:
        # Frame 1: a different capture, compressed against frame 0's measured
        # peak (the 1-frame-lagged LOG_REF_PEAK contract).
        ds1, grid1, geo1, res1, cfg1 = build_case(
            rows, angles_deg, seed=seed + 1, z0_mm=z0, z1_mm=z1,
            require_lambda4=(rows == 768), cols=model_cols)
        load_rf(rig.mem, RF_B, ds1.samples, n_ang, n_ax)
        display1 = fx.log_compress_u8(res1.env_mag, peak=rtl_peak0,
                                      db_per_lsb=fx.DB_PER_LSB)
        got_peak1, seq1, frame1_cycles = await arm_and_wait(
            rig, dut, npw, angles_deg, RF_B, PIX_B, rtl_peak0, rows, cycles)
        rtl1 = read_pixels(rig.mem, PIX_B, rows, cols)
        dmax1, nbad1 = compare(rtl1, display1, cols)
        assert seq1 == 2, f"FRAME_SEQ {seq1} != 2"
        assert PIX_BANKS[completed_bank(seq1)] == PIX_B, (
            f"FRAME_SEQ {seq1} names bank {completed_bank(seq1)}, not PIX_B")
        model_peak1 = int(res1.env_mag[:cols].max())
        expect1 = int(round(model_peak1 * scale))
        dut._log.info("frame1: rtl_peak=%d expect=%d dmax=%d nbad=%d",
                      got_peak1, expect1, dmax1, nbad1)
        assert nbad1 == 0 and dmax1 <= 1, (
            f"frame1 pixels differ: max {dmax1} LSB, {nbad1} over 1 LSB")
        assert abs(got_peak1 - expect1) <= max(4, expect1 // 10), (
            f"frame1 peak {got_peak1} does not scale from model {model_peak1}")
        if check_acc_pool:
            # Frame 1 compounded into the *other* bank, and frame 0's bank is
            # still exactly what frame 0 left there: the double buffer is what
            # lets a consumer read a completed frame while the next one runs
            # (ADR-0003 amendment 2026-12-12, A2).
            check_acc(rig.mem, completed_bank(seq1), res1, rows, cols)
            check_acc(rig.mem, completed_bank(seq0), res, rows, cols)
        out = dict(peak0=rtl_peak0, peak1=got_peak1, dmax=dmax1, nbad=nbad1,
                   cycles=frame_cycles, cycles1=frame1_cycles)
    else:
        # Single frame: the log reference was the model peak, so the frame's
        # own pixels are directly comparable and its measured envelope peak
        # must reproduce the model exactly.
        display0 = fx.log_compress_u8(res.env_mag, peak=rtl_peak0,
                                      db_per_lsb=fx.DB_PER_LSB)
        rtl0 = read_pixels(rig.mem, PIX_A, rows, cols)
        dmax0, nbad0 = compare(rtl0, display0, cols)
        assert nbad0 == 0 and dmax0 <= 1, (
            f"frame pixels differ: max {dmax0} LSB, {nbad0} over 1 LSB")
        out = dict(peak0=rtl_peak0, dmax=dmax0, nbad=nbad0,
                   cycles=frame_cycles)

    rig.stop()
    rig.assert_ok()
    out["events_rd1"] = list(rig.rd1.events)
    out["events_rd2"] = list(rig.rd2.events)
    out["mem"] = rig.mem
    out["res"] = res
    return out


# ------------------------------------------------------------------- tests
@cocotb.test()
async def default_geom_multi_angle(dut):
    """The reset ROM, not `program_geom()`: three real steering angles.

    Rows 0..15 are the fabric's own C_DEFAULT_GEOM entries at 5.000 mm and a
    full-width 256-point lateral grid, of which the fabric writes 64 columns.
    Before the table became steering-aware, row_max at these rows was ~208
    samples while the +/-8 deg active taps reach ~270, so row_ready fired
    before the interpolation partner was resident and the pixels diverged.

    This must run before any `program_geom()` test: the table is an M10K
    power-up image, and a CSR write replaces an entry with no reset path back
    (see `_geom_programmed`).
    """
    z1 = 5.0 + 15.0 * 30.0 / 767.0
    out = await run_case(dut, rows=16, npw=3, angles_deg=[-8.0, 0.0, 8.0],
                         seed=41, two_frames=False, z0=5.0, z1=z1,
                         override=False, cols=64, cycles=600_000)
    dut._log.info("default_geom: peak %d, max %d LSB, %d bad",
                  out["peak0"], out["dmax"], out["nbad"])


@cocotb.test()
async def full_256x768_frame(dut):
    """The whole 256 x 768 frame off the reset ROM. Opt-in (`CPCW_TOP_SLOW=1`).

    Same constraint as `default_geom_multi_angle`: this reads C_DEFAULT_GEOM, so
    it must run before any `program_geom()` test - a CSR write replaces a row
    entry and `rst_n` cannot restore the M10K image. That is why it sits second
    rather than last; when it ran last, `CPCW_TOP_SLOW=1` failed on the
    `_geom_programmed` guard before the fabric had done any work at all.
    """
    if os.environ.get("CPCW_TOP_SLOW") != "1":
        return
    out = await run_case(dut, rows=768, npw=3, angles_deg=[-8.0, 0.0, 8.0],
                         seed=31, two_frames=False)
    dut._log.info("full: peak %d, max %d LSB, %d bad",
                  out["peak0"], out["dmax"], out["nbad"])


@cocotb.test()
async def npw1_two_frame_lagged_peak(dut):
    out = await run_case(dut, rows=16, npw=1, angles_deg=[0.0], seed=11,
                         two_frames=True, z0=0.5, z1=0.8, override=True,
                         cols=16)
    dut._log.info("npw1: peaks %d/%d, max %d LSB, %d bad, %d/%d clocks",
                  out["peak0"], out["peak1"], out["dmax"], out["nbad"],
                  out["cycles"], out["cycles1"])


@cocotb.test()
async def npw3_compounded_frame(dut):
    out = await run_case(dut, rows=16, npw=3, angles_deg=[-2.0, 0.0, 2.0],
                         seed=23, two_frames=False, z0=0.8, z1=1.0,
                         override=True, cols=16)
    dut._log.info("npw3: peak %d, max %d LSB, %d bad, %d clocks",
                  out["peak0"], out["dmax"], out["nbad"], out["cycles"])
    # Path A throughput gate on this fixture (ADR-0002 Amendment 7).  The
    # pre-overlap sequencer serialised F2S_1 and F2S_2 per row and measured
    # well over 55,000 clocks here; 52,000 still leaves 19 % over the measured
    # overlapped frame.
    assert out["cycles"] <= NPW3_CYCLE_BUDGET, (
        f"N_pw=3 frame took {out['cycles']} clocks, over the "
        f"{NPW3_CYCLE_BUDGET}-clock Path A budget")


@cocotb.test()
async def default_geom_steering_bounds(dut):
    """Static audit of all 768 ROM rows against the +/-21 deg tap extremes.

    The runtime test above only reaches the first rows; the near and far ends
    of the table are checked here against the same integer geometry the model
    uses, so a theta = 0 table (or a hand edit) cannot pass.
    """
    words = read_default_geom()
    row_min = geom_field(words, 50, 34)
    row_max = geom_field(words, 67, 51)
    z_q6 = geom_field(words, 15, 0)
    inv_z = geom_field(words, 33, 16)
    gain = geom_field(words, 95, 80)

    geo = default_geometry(768)
    assert np.array_equal(z_q6, geo.z_q6.astype(np.int64)), "z_q6 drift"
    assert np.array_equal(gain, geo.gain_q15.astype(np.int64)), "row gain drift"
    assert np.array_equal(inv_z, ((1 << 22) // geo.z_q6).astype(np.int64)), \
        "inv_z drift"

    act = geo.active
    r = geo.r_q6.astype(np.int64)
    big = 1 << 40
    rmin_x = np.where(act, r, big).min(axis=2)
    rmax_x = np.where(act, r, -big).max(axis=2)
    q = 1 << 21
    degs = np.concatenate([[-21.0], np.arange(-21.0, 21.0 + 0.5, 0.5), [21.0]])
    cs = [int(round(np.cos(np.radians(t)) * q)) for t in degs]
    sn = [int(round(np.sin(np.radians(t)) * q)) for t in degs]
    xq = (geo.x_q6.astype(np.int64) - int(geo.xc_q6)).astype(np.int64)

    worst_lo = 0
    worst_hi = 0
    for i in range(768):
        zq = int(geo.z_q6[i])
        tx = np.array([(zq * c + xq * s + (1 << 20)) >> 21
                       for c, s in zip(cs, sn)]).T         # (nx, na)
        tmin = int((rmin_x[:, i][:, None] + tx[None, :]).min())
        tmax = int((rmax_x[:, i][:, None] + tx[None, :]).max())
        # row_min must be at or below the first tap, row_max at or above the
        # last tap (the reader adds the +1 interpolation partner itself).
        assert int(row_min[i]) <= tmin, (
            f"row {i}: row_min {int(row_min[i])} > true {tmin} (Q6)")
        assert int(row_max[i]) >= tmax, (
            f"row {i}: row_max {int(row_max[i])} < true {tmax} (Q6)")
        worst_lo = max(worst_lo, tmin - int(row_min[i]))
        worst_hi = max(worst_hi, int(row_max[i]) - tmax)

    span = row_max - row_min
    assert np.all(np.diff(row_min) > 0), "row_min not strictly monotonic"
    assert np.all(np.diff(row_max) > 0), "row_max not strictly monotonic"
    assert int(span.max()) <= 510 * 64, f"row span {int(span.max())} > 510*64"
    f2s0_rows = (int(row_max[-1]) >> 6) + 2
    assert f2s0_rows <= 1792, f"row 767 needs {f2s0_rows} samples > 1792"
    dut._log.info("bounds ok: span %d Q6, slack -%d/+%d Q6, row767 rows %d",
                  int(span.max()), worst_lo, worst_hi, f2s0_rows)


# ------------------------------------------------------- A1/A2: the compound
# The accumulator pool is the host-visible Q28.4 image.  Before ADR-0003
# amendment 2026-12-12 the final angle never wrote it, so N_pw = 1 left the
# pool empty and N_pw = 5 was one angle short.  These tests compare the pool
# against `res.i_q4` bit for bit, at all three depths, in both banks.

@cocotb.test()
async def acc_pool_npw1_bit_exact(dut):
    """N_pw = 1: the only angle writes the pool (it used to write nothing)."""
    out = await run_case(dut, rows=16, npw=1, angles_deg=[0.0], seed=101,
                         two_frames=False, z0=0.5, z1=0.8, override=True,
                         cols=16, check_acc_pool=True)
    dut._log.info("acc npw1: peak %d, pixels %d LSB/%d bad, %d clocks",
                  out["peak0"], out["dmax"], out["nbad"], out["cycles"])


@cocotb.test()
async def acc_pool_npw3_two_banks(dut):
    """N_pw = 3 over two frames: full compound, and bank isolation (A2)."""
    out = await run_case(dut, rows=8, npw=3, angles_deg=[-2.0, 0.0, 2.0],
                         seed=103, two_frames=True, z0=0.8, z1=1.0,
                         override=True, cols=32, check_acc_pool=True,
                         p_ready=0.7, max_b_delay=3, max_r_delay=3)
    dut._log.info("acc npw3 x2: peaks %d/%d, pixels %d LSB/%d bad",
                  out["peak0"], out["peak1"], out["dmax"], out["nbad"])
    # Frame 0 must compound into ACC0 and frame 1 into ACC1, and *only* there:
    # an ACC write outside the two documented windows means the bank stride is
    # wrong (the 0xC0000 mistake puts ACC1 inside PIX_A of the real map).
    banks = [e["addr"] for e in out["events_rd2"]
             if e["kind"] == "AW" and e["addr"] < PIX_A]
    bank0 = [a for a in banks if ACC <= a < ACC + ACC_BANK_BYTES]
    bank1 = [a for a in banks
             if ACC + ACC_BANK <= a < ACC + ACC_BANK + ACC_BANK_BYTES]
    assert bank0, "no ACC write went to ACC0"
    assert bank1, (
        f"no ACC write at ACC1 base {ACC + ACC_BANK:#x}: the bank stride is "
        "not 0x126000")
    assert len(bank0) + len(bank1) == len(banks), (
        f"{len(banks) - len(bank0) - len(bank1)} ACC writes landed outside "
        f"ACC0/ACC1 (first {sorted(set(banks) - set(bank0) - set(bank1))[0]:#x})")


# ------------------------------------------------------ A4: frame-start shadow

async def scramble_steering(dut, rig: Rig) -> None:
    """Overwrite ANGLE_COS_SIN and LOG_MODE in the middle of a frame."""
    csr = rig.csr
    for i in range(5):
        await csr.write(CSR_ANGLE_COS_SIN + 8 * i, 0)
        await csr.write(CSR_ANGLE_COS_SIN + 8 * i + 4, 0)
    await csr.write(CSR_LOG_MODE, 1)


@cocotb.test()
async def midframe_cos_sin_log_mode_latched(dut):
    """A CSR write inside a frame must not steer or rescale the rest of it.

    Without the frame-start shadow the rows still to come are computed with
    cos=sin=0 and the last part of the image is compressed at 0.47 dB/LSB
    instead of 0.235, so the pixels stop matching the model of the frame that
    was armed.  With it, the whole frame is the armed frame (A4).
    """
    out = await run_case(dut, rows=16, npw=3, angles_deg=[-2.0, 0.0, 2.0],
                         seed=107, two_frames=False, z0=0.8, z1=1.0,
                         override=True, cols=16, midframe=scramble_steering)
    dut._log.info("latched: peak %d, pixels %d LSB/%d bad, %d clocks",
                  out["peak0"], out["dmax"], out["nbad"], out["cycles"])


# ------------------------------------------------------------ A5: N_PW clamp

@cocotb.test()
async def npw_six_clamps_to_five(dut):
    """N_PW = 6 is clamped to 5, and the 5-angle frame is still bit-exact.

    A stored 6 walked a sixth angle: past the five ANGLE_COS_SIN pairs, past
    the 5-angle RF arena and into the F2S_1 read of an accumulator row the
    angle never wrote (A5.2).
    """
    out = await run_case(dut, rows=8, npw=5,
                         angles_deg=[-4.0, -2.0, 0.0, 2.0, 4.0],
                         seed=109, two_frames=False, z0=0.8, z1=1.0,
                         override=True, cols=32, npw_write=6, p_ready=0.8,
                         max_b_delay=2, max_r_delay=2, check_acc_pool=True)
    dut._log.info("npw 6->5: peak %d, pixels %d LSB/%d bad, %d clocks",
                  out["peak0"], out["dmax"], out["nbad"], out["cycles"])


# -------------------------------------------------------- A3: drained abort

async def program_raw_geom(csr, rows: int, word_fn) -> None:
    for i in range(rows):
        word = word_fn(i)
        for sel, chunk in enumerate(((word >> 0) & 0xFFFFFFFF,
                                     (word >> 32) & 0xFFFFFFFF,
                                     (word >> 64) & 0xFFFFFFFF,
                                     (word >> 80) & 0xFFFF)):
            await csr.write(CSR_GEOM_ROW, i)
            await csr.write(CSR_GEOM_SEL, sel)
            await csr.write(CSR_GEOM_DATA, chunk)
            await csr.write(CSR_GEOM_WE, 1)


@cocotb.test()
async def soft_reset_drained_abort(dut):
    """SOFT_RESET recovers a frame parked on a geometry error (A3).

    The bad table asks for a 600-sample window, which cannot fit the
    512-sample ring: F2S_0 raises the sticky watermark error and parks in
    WM_WAIT, and the sequencer waits for a `row_ready` that can never come.
    Before A3 only a fabric reset (which also resets `das_array`) left that
    state.  Now SOFT_RESET stops the frame, lets every master leave the bus,
    returns to IDLE and clears the sticky errors, and the next armed frame is
    bit-exact.
    """
    rows, cols, npw = 8, 32, 3
    angles = [-2.0, 0.0, 2.0]
    rig = Rig(dut, seed=71)
    dut.cfg_rows.value = rows
    dut.cfg_cols.value = cols
    await rig.start()
    ds, grid, geo, res, cfg = build_case(
        rows, angles, seed=71, z0_mm=0.8, z1_mm=1.0,
        require_lambda4=False, cols=cols)
    global _geom_programmed
    _geom_programmed = True
    load_rf(rig.mem, RF_A, ds.samples, len(angles))

    def bad_word(i: int) -> int:
        z = int(geo.z_q6[i])
        inv = (1 << 22) // z
        gain = int(geo.gain_q15[i])
        rmax = 600 << 6                  # 600 samples > the 511-sample ring
        return ((gain << 80) | ((rmax & 0x1FFFF) << 51) | (0 << 34) |
                ((inv & 0x3FFFF) << 16) | (z & 0xFFFF))

    try:
        await program_raw_geom(rig.csr, rows, bad_word)
        csr = rig.csr
        await csr.write(CSR_N_PW, npw)
        await csr.write(CSR_ACC_POOL, ACC)
        await csr.write(CSR_RF_POOL, RF_A)
        await csr.write(CSR_PIXEL_POOL, PIX_A)
        await csr.write(CSR_LOG_REF, 1)
        t_arm = now_ns()
        await csr.write(CSR_CTRL, CTRL_ARM)

        # Park: the watermark error is sticky and the FSM sits in ROW_WAIT.
        parked = False
        for _ in range(400_000):
            if int(dut.dbg_err.value) == 1 and int(dut.dbg_seq_state.value) == 6:
                parked = True
                break
            await RisingEdge(dut.clk)
        assert parked, (
            f"frame never parked: err {int(dut.dbg_err.value)}, state "
            f"{int(dut.dbg_seq_state.value)}")
        assert int(dut.dbg_busy.value) == 1
        assert (await csr.read(CSR_STATUS)) & 0x10, "ERR_BVALID did not latch"
        assert (await csr.read(CSR_FRAME_SEQ)) == 0, "a frame completed while parked"
        dut._log.info("parked after %d clocks, err=%d state=%d",
                      (now_ns() - t_arm) // CLK_PERIOD_NS,
                      int(dut.dbg_err.value), int(dut.dbg_seq_state.value))

        # Abort.  IDLE is the handshake: the FSM is back, nothing is on the bus.
        await csr.write(CSR_CTRL, 0x0000_0002)
        idle = False
        for _ in range(4000):
            if (await csr.read(CSR_STATUS)) & 0x2:
                idle = True
                break
        assert idle, f"SOFT_RESET never reached IDLE (state {int(dut.dbg_seq_state.value)})"
        # The abort is drained asynchronously: the engines' own sticky bits are
        # cleared by the one-cycle `dma_clr` after the FSM returns, so wait a
        # bounded number of clocks for the error to fall rather than sampling
        # one cycle after the STATUS read.
        cleared = False
        for _ in range(200):
            if int(dut.dbg_err.value) == 0 and int(dut.dbg_busy.value) == 0:
                cleared = True
                break
            await RisingEdge(dut.clk)
        assert cleared, "sticky error survived SOFT_RESET"
        assert int(dut.dbg_busy.value) == 0
        assert (await csr.read(CSR_FRAME_SEQ)) == 0, "abort incremented FRAME_SEQ"
        assert (await csr.read(CSR_STATUS)) & 0x3C == 0, "sticky bits survived"
        dut._log.info("abort drained after %d clocks",
                      (now_ns() - t_arm) // CLK_PERIOD_NS)

        # The fabric is usable again: a sane geometry and a normal frame.
        await program_geom(csr, geo, angles, rows)
        peak0_model = int(res.env_mag[:cols].max())
        peak, seq, cycles = await arm_and_wait(
            rig, dut, npw, angles, RF_A, PIX_A, peak0_model, rows, 600_000)
        assert seq == 1, f"FRAME_SEQ {seq} after recovery"
        assert peak == peak0_model, f"recovered peak {peak} != {peak0_model}"
        display = fx.log_compress_u8(res.env_mag, peak=peak,
                                     db_per_lsb=fx.DB_PER_LSB)
        rtl = read_pixels(rig.mem, PIX_A, rows, cols)
        dmax, nbad = compare(rtl, display, cols)
        dut._log.info("recovered frame: %d LSB, %d bad, %d clocks",
                      dmax, nbad, cycles)
        assert nbad == 0 and dmax <= 1, (
            f"recovered frame differs: max {dmax} LSB, {nbad} over 1 LSB")
        check_acc(rig.mem, 0, res, rows, cols)
    finally:
        rig.stop()
        rig.assert_ok()


# --------------------------------------------------------------------- Path A
# Throughput budgets (ADR-0002 Amendment 7).  The pre-overlap sequencer
# serialised F2S_1 and F2S_2 per row; the ping-pong schedule hides both under
# the DAS row.  NPW3 is asserted inside `npw3_compounded_frame` so the suite
# does not pay for a second 16 x 16 frame.  NPW5 uses the 8 x 32 fixture.
# Benchmarks are recorded in docs/journal/2026-12-09.md.
NPW3_CYCLE_BUDGET = 52_000
NPW5_CYCLE_BUDGET = 78_000


def _acc_windows(events_rd2: list[dict]) -> list[tuple[int, int]]:
    """(AW, B) clock windows of the int32 ACC_POOL bursts, in order."""
    aws = [e["t"] for e in events_rd2
           if e["kind"] == "AW" and e["addr"] < PIX_A]
    bs = [e["t"] for e in events_rd2 if e["kind"] == "B" and e["addr"] < PIX_A]
    return list(zip(aws, bs))


@cocotb.test()
async def patha_intra_angle_overlap(dut):
    """A row's F2S_1 read must be in flight during another row's F2S_2 write.

    The pre-overlap sequencer could not issue a read until the previous
    ACC_POOL BRESP, so no AR was ever inside an AW..B window.  The Path A
    schedule prefetches row z+1 while row z computes and drains row z's write
    in the background, so at least one AR must fall inside a burst window.
    This is structural and holds at any frame size.  `run_case` also enforces
    the strict inter-angle barrier (`areads[0] > bwrites[rows-1]`) for this
    N_pw = 3 fixture, so the overlap cannot be bought by breaking the barrier.
    """
    out = await run_case(dut, rows=8, npw=3, angles_deg=[-2.0, 0.0, 2.0],
                         seed=91, two_frames=False, z0=0.8, z1=1.0,
                         override=True, cols=32, p_ready=0.7,
                         max_b_delay=3, max_r_delay=3)
    windows = _acc_windows(out["events_rd2"])
    areads = [e["t"] for e in out["events_rd1"] if e["kind"] == "AR"]
    assert windows and areads, "no ACC read/write traffic"
    inside = [t for t in areads if any(a < t < b for a, b in windows)]
    assert inside, (
        "no F2S_1 read overlapped an F2S_2 ACC burst: the accumulator round "
        "trip is still serialised")
    dut._log.info("patha overlap: %d/%d reads inside an ACC burst, "
                  "%d clocks, %d LSB, %d bad",
                  len(inside), len(areads), out["cycles"], out["dmax"],
                  out["nbad"])


@cocotb.test()
async def patha_npw5_cycle_budget(dut):
    out = await run_case(dut, rows=8, npw=5,
                         angles_deg=[-4.0, -2.0, 0.0, 2.0, 4.0],
                         seed=93, two_frames=False, z0=0.8, z1=1.0,
                         override=True, cols=32, p_ready=0.8,
                         max_b_delay=2, max_r_delay=2, check_acc_pool=True)
    dut._log.info("patha npw5: %d clocks (budget %d), %d LSB, %d bad",
                  out["cycles"], NPW5_CYCLE_BUDGET, out["dmax"], out["nbad"])
    assert out["cycles"] <= NPW5_CYCLE_BUDGET, (
        f"N_pw=5 frame took {out['cycles']} clocks, over the "
        f"{NPW5_CYCLE_BUDGET}-clock Path A budget")
