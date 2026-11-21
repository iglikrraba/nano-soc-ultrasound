"""cocotb tests for the receive beamforming front end (``sim/das_lane``).

The oracle is ``host/out/vectors/das_lane.npz``: 8 pixels x 128 channels, the
full 0..510 ring window, poisoned ``even[0]``, zero apodisation at the aperture
edges and deliberate negative-RF rounding ties. Every expected number below is
derived from that file plus the published fixed-point laws in
``docs/architecture/cpcw-datapath.md``; nothing is recomputed from a float.

What is checked, stage by stage, inside all sixteen lanes:

    dx_0        xp - x_e                      17-bit Q10.6
    inside_0    aperture test                 comb from u_1 (port + 2)
    ndx_0       apodisation index             comb from u_1 (port + 2)
    sqrt_y      round(sqrt(dx^2 + z^2))      17-bit UQ11.6
    apod_1      row_apod_lut output register
    tap_21      (r + tx) >> 6                9-bit ring address
    frac_21     (r + tx) & 63
    a_g / b_g   ring pair, zeroed when outside
    apod_d      apodisation weight after the MLAB delay line
    rf_i_23     interpolated sample, Q15.3
    acc_24      per-angle contribution, Q26.6

and, separately, ``tx_steer`` (with its four-clock xp/z lead), the circular
``rf_ring`` addressing including the ``(j + 1) mod 256`` wrap, the per-lane
``row_apod_lut`` shadow write, and the 16-to-1 ``adder_tree16`` pixel sum.

Three deliberate model details:

* The golden fixture computes the apodisation index with an exact divide
  (``dx*f2 // (z*64)``). The fabric uses the adopted row reciprocal
  ``inv_z = 2^22 // z`` and ``(3*dx*inv_z) >> 16``, which is one LSB lower for
  21 of the 326 active contributions. ``contrib_q6`` is therefore checked
  bit-exactly against the reciprocal form (the fabric's law), and a provenance
  check proves the file's exact form differs only at those 21 contributions.
  The golden file cannot be edited and S = 22 is the documented choice.
* The same reciprocal moves the aperture edge by one step for exactly two
  inactive contributions whose exact index is 64: the fabric sees nf = 63 and
  treats them as active with the tiny edge weight. The stage scoreboard uses
  the fabric flag and the provenance check pins those two cases.
* ``acc_valid`` carries no per-contribution information (``valid_in`` is tied
  high), so its contract is the warm-up boundary only: the first contribution
  after a reset is valid exactly ``C_PIPE_LAT`` clocks later.

Ring addressing in the lane tests: pixels 0..5 stream the real broadside
geometry, so the 9-bit tap is ``(r + z) >> 6 mod 512`` and the harness places
each golden (a, b) pair at that absolute address. Pixels 6 and 7 carry explicit
window-relative addresses (``rel`` = 510 and the 0..510 sweep), so the harness
drives ``tx = rel*64 + frac - r`` lane by lane and the address is ``rel``
itself. Both are legitimate lane inputs; the shared tx_steer path is proved
separately, including its four-clock lead.

Vector lookup: ``$DAS_LANE_VECTORS``, ``sim/das_lane/vectors/das_lane.npz``,
``<repo>/host/out/vectors/das_lane.npz``, then the shared checkout path.
"""

from __future__ import annotations

import math
import os
from collections import defaultdict
from pathlib import Path

import cocotb
import numpy as np
from cocotb.clock import Clock
from cocotb.triggers import FallingEdge

CLK_PERIOD_NS = 10                  # 100 MHz fabric clock

LANES = 16
CH_PER_LANE = 8
CHANNELS = LANES * CH_PER_LANE      # 128
N_PIX = 8

F2_Q12 = 12288                      # 2*F# in Q12: 2 * 1.5 * 4096
TWO_FNUM = 192                      # 2*F# in 1/64 sample units
PIPE_LAT = 28                       # lane port cycle -> acc_24
TREE_LAT = 5                        # adder_tree16 input -> pixel_acc
IDX_FRAC = 6
ACC_FRAC = 6
INTERP_FRAC = 3
APOD_BITS = 15
APOD_ENTRIES = 64

MASK33 = (1 << 33) - 1


def ring_pair(even: np.ndarray, odd: np.ndarray, tap: np.ndarray):
    """The window-relative pair the ring must present for ``tap``."""
    even = even.astype(np.int64)
    odd = odd.astype(np.int64)
    tap = np.asarray(tap, np.int64)
    rows = even.shape[0]
    ch = np.arange(even.shape[1])
    j = tap >> 1
    sel = (tap & 1).astype(bool)
    j1 = (j + 1) & (rows - 1)
    ev = even[j, ch]
    od = odd[j, ch]
    a = np.where(sel, od, ev)
    b = np.where(sel, even[j1, ch], od)
    return a, b


def isqrt_round(x: np.ndarray) -> np.ndarray:
    """``sqrt_pipe``'s rounded root: floor(sqrt(x)) + (x - r^2 > r)."""
    out = np.empty(x.shape, np.int64)
    for idx in np.ndindex(x.shape):
        n = int(x[idx])
        r = math.isqrt(n)
        out[idx] = r + (1 if n - r * r > r else 0)
    return out


def round_shift(v, s: int):
    return (np.asarray(v, np.int64) + (1 << (s - 1))) >> s


def vector_file() -> Path:
    override = os.environ.get("DAS_LANE_VECTORS")
    candidates = []
    if override:
        candidates.append(Path(override))
    here = Path(__file__).resolve().parent
    candidates.append(here / "vectors" / "das_lane.npz")
    candidates.append(here.parents[1] / "host" / "out" / "vectors" / "das_lane.npz")
    candidates.append(Path("/media/igli/externaldrive/nano-soc-ultrasound/"
                           "host/out/vectors/das_lane.npz"))
    for path in candidates:
        if path.is_file():
            return path
    raise AssertionError(
        "das_lane.npz not found; set DAS_LANE_VECTORS or run from the main "
        "checkout where host/out/vectors/ exists")


class Golden:
    """The vector file plus the fabric-consistent derivations."""

    def __init__(self, path: Path):
        d = np.load(path)
        self.path = path
        self.x = d["x_q6"].astype(np.int64)
        self.z = d["z_q6"].astype(np.int64)
        self.xe = d["xe_q6"].astype(np.int64)
        self.dx = d["dx_q6"].astype(np.int64)
        # The file stores |dx|; the lane port drives the signed difference.
        assert np.array_equal(
            self.dx, np.abs(self.x[:, None] - self.xe[None, :]))
        self.inside_golden = d["inside"].astype(bool)
        self.tap = d["tap"].astype(np.int64)
        self.rel = d["rel"].astype(np.int64)
        self.frac = d["frac"].astype(np.int64)
        self.base = d["base"].astype(np.int64)
        self.v_q3 = d["v_q3"].astype(np.int64)
        self.contrib_golden = d["contrib_q6"].astype(np.int64)
        self.acc_golden = d["acc_q6"].astype(np.int64)
        self.apod_golden = d["apod_q15"].astype(np.int64)
        self.ring_even = d["ring_even"].astype(np.int16)
        self.ring_odd = d["ring_odd"].astype(np.int16)
        # The exported window repeats one 64-entry row (gain = 32767 in the
        # fixture), so every lane and every pixel uses the same table.
        row = d["row_apod_q15"][0].astype(np.int64)
        self.row_apod = np.tile(row, (N_PIX, 1))
        self.a, self.b = ring_pair(self.ring_even, self.ring_odd, self.rel)
        self.inv_z = (1 << 22) // self.z

        # Fabric index law: u = (|dx| * 2F#) >> 6, nf = (u * inv_z) >> 16.
        # The shadow memory is 128 deep but the window is 64 wide, and the
        # aperture edge |dx|*2F# = z is index 64, so an active tap is nf < 64.
        u0 = (self.dx * TWO_FNUM) >> 6
        self.nf = (u0 * self.inv_z[:, None]) >> 16
        self.inside = self.nf < APOD_ENTRIES
        self.ndx0 = np.where(self.inside, self.nf, 0)
        self.inside_delta = self.inside_golden != self.inside

        # The fixture's exact divide, kept only for the provenance check.
        self.idx_raw = (self.dx * F2_Q12) // (self.z[:, None] * (1 << IDX_FRAC))
        self.idx_exact = np.minimum(APOD_ENTRIES - 1, self.idx_raw)

        self.r = isqrt_round(self.dx * self.dx + self.z[:, None] ** 2)
        self.tap_real = (self.r + self.z[:, None]) >> IDX_FRAC
        self.frac_real = (self.r + self.z[:, None]) & ((1 << IDX_FRAC) - 1)
        # The file's own absolute/relative tap relationship, so a regenerated
        # vector cannot silently disagree with the assumptions above.
        assert np.array_equal(self.tap[:6], self.tap_real[:6])
        assert np.array_equal(self.frac_real[:6], self.frac[:6])
        assert np.array_equal(self.tap[6:], self.base[6:, None] + self.rel[6:])

        # Ring address seen by the fabric.
        self.ring_addr = np.empty((N_PIX, CHANNELS), np.int64)
        self.ring_addr[:6] = self.tap_real[:6] & 0x1FF
        self.ring_addr[6:] = self.rel[6:]
        # Per-lane tx: broadside z for 0..5, forced index for 6 and 7.
        self.tx = np.empty((N_PIX, CHANNELS), np.int64)
        self.tx[:6] = self.z[:6, None]
        self.tx[6:] = self.rel[6:] * 64 + self.frac[6:] - self.r[6:]

        # Weight the lane actually reads at its own index (0 when inactive).
        self.apod_at_nf = np.zeros((N_PIX, CHANNELS), np.int64)
        for p in range(N_PIX):
            self.apod_at_nf[p] = self.row_apod[p][self.ndx0[p]]

        sh = APOD_BITS - (ACC_FRAC - INTERP_FRAC)     # 12
        self.contrib_rtl = np.where(
            self.inside,
            round_shift(self.v_q3 * self.apod_at_nf, sh),
            0)
        self.acc_rtl = self.contrib_rtl.sum(axis=1)
        self.index_delta = np.where(self.inside,
                                    self.idx_exact - self.nf, 0)

        # The file's interpolation and apodisation, re-derived from a/b/frac
        # and the row window rather than trusted as opaque numbers.
        interp = ((self.a << 6) + (self.b - self.a) * self.frac + 4) >> 3
        assert np.array_equal(interp, self.v_q3)
        apod_expect = np.zeros_like(self.apod_golden)
        for p in range(N_PIX):
            apod_expect[p] = np.where(self.inside_golden[p],
                                      self.row_apod[p][self.idx_exact[p]], 0)
        assert np.array_equal(apod_expect, self.apod_golden)


X = object()


class Bench:
    """Cycle-stepped driver and scoreboard.

    Inputs are applied at the falling edge of cycle ``c``; a synchronous port
    sees them in cycle ``c+1``, which is the ``n -> n+1`` register convention
    das_lane's header uses. Checks are scheduled with those same cycle numbers.
    """

    SPEC = {
        # name          bits  signed
        "dx_0":        (17, True),
        "inside_0":    (1, False),
        "ndx_0":       (7, False),
        "apod_ndx":    (7, False),
        "sqrt_y":      (17, False),
        "apod_1":      (16, False),
        "tap_21":      (9, False),
        "frac_21":     (6, False),
        "a_g":         (16, True),
        "b_g":         (16, True),
        "apod_d":      (16, False),
        "rf_i_23":     (19, True),
        "acc_24":      (32, True),
        "acc_valid":   (1, False),
    }

    def __init__(self, dut):
        self.dut = dut
        self.cycle = 0
        self.pending = defaultdict(list)
        self.failures = []
        self.checked = 0
        self._handles = {}
        self._flat_cycle = -1
        self._flat = {}

    # ------------------------------------------------------------- driving
    def init_inputs(self):
        d = self.dut
        d.rst_n.value = 0
        for name in ("tx_flat", "steer_z", "steer_xp", "steer_xc", "sin_q21",
                     "wr_k", "wr_ch", "wr_data", "ref_tap_flat", "ref_ch_flat",
                     "lut_lane", "lut_addr", "lut_data"):
            getattr(d, name).value = 0
        # Idle geometry is deliberately far outside the aperture (|dx| = 60000
        # against 400 samples of depth), so a test's setup phase cannot feed a
        # leftover ring word into the multipliers. Tests that need an active
        # tap drive their own geometry per beat.
        d.xp_q6.value = (-30000) & 0xFFFF
        d.x_e_flat.value = packed([30000] * LANES, 16)
        d.z2_q12.value = 400 * 400
        d.inv_z.value = (1 << 22) // 400
        d.two_fnum.value = TWO_FNUM
        d.ch_in.value = 0
        d.tx_sel.value = 0
        d.cos_q21.value = 1 << 21
        d.wr_en.value = 0
        d.ref_force.value = 0
        d.lut_we.value = 0

    async def step(self, **inputs):
        await FallingEdge(self.dut.clk)
        self._check_cycle()
        # ch_last is aligned with the lane accumulator stream: contribution 7
        # of a group launched at G reaches the tree at G + 7 + 28 = G + 35,
        # and every group starts at a multiple of 8.
        self.dut.ch_last.value = 1 if (self.cycle % 8) == 3 else 0
        for name, value in inputs.items():
            getattr(self.dut, name).value = value
        self.cycle += 1

    async def idle(self, n=1):
        for _ in range(n):
            await self.step()

    async def reset(self, cycles=4):
        """Hold rst_n low for ``cycles`` steps, then release on the next one."""
        self.dut.rst_n.value = 0
        for _ in range(cycles):
            await self.step(rst_n=0)
        await self.step(rst_n=1)

    async def pad_to_group(self):
        while self.cycle % 8:
            await self.step()

    # ------------------------------------------------------------- filling
    async def _fill_run(self, writes):
        for bank, row, ch, data in writes:
            payload = "X" * 16 if data is X else int(data) & 0xFFFF
            await self.step(wr_en=1, wr_k=((row & 0xFF) << 1) | (bank & 1),
                            wr_ch=ch, wr_data=payload)
        await self.step(wr_en=0)

    async def load_lut(self, values):
        for lane in range(LANES):
            for addr in range(APOD_ENTRIES):
                await self.step(lut_we=1, lut_lane=lane, lut_addr=addr,
                                lut_data=int(values[addr]) & 0xFFFF)
        await self.step(lut_we=0)

    async def load_ring_pixel(self, g: Golden, p: int, x_outside=False):
        """Place the golden ring pair at the address the fabric will read.

        Each channel is read exactly once per pixel, so its (a, b) pair can be
        written at its own absolute address without conflicts. With
        ``x_outside`` the inactive pairs are written as 'X' instead of data.
        """
        writes = []
        for c in range(CHANNELS):
            addr = int(g.ring_addr[p, c]) & 0x1FF
            bad = x_outside and not g.inside[p, c]
            a = X if bad else int(g.a[p, c])
            b = X if bad else int(g.b[p, c])
            writes.append((addr & 1, addr >> 1, c, a))
            addr2 = (addr + 1) & 0x1FF
            writes.append((addr2 & 1, addr2 >> 1, c, b))
        await self._fill_run(writes)

    # ------------------------------------------------------------- probing
    def handle(self, lane, name):
        key = (lane, name)
        if key not in self._handles:
            inst = getattr(self.dut, f"u_lane{lane}")
            self._handles[key] = getattr(inst, name)
        return self._handles[key]

    @staticmethod
    def _decode(value, bits, signed):
        try:
            n = int(value)
        except (TypeError, ValueError):
            return None
        n &= (1 << bits) - 1
        if signed and (n >> (bits - 1)):
            n -= 1 << bits
        return n

    def _flat_array(self, port):
        if self._flat_cycle != self.cycle:
            self._flat_cycle = self.cycle
            self._flat = {}
        if port not in self._flat:
            self._flat[port] = getattr(self.dut, port).value
        return self._flat[port]

    def read(self, probe):
        kind = probe[0]
        if kind == "lane":
            _, lane, name = probe
            bits, signed = self.SPEC[name]
            return self._decode(self.handle(lane, name).value, bits, signed)
        if kind in ("ring_a", "ring_b"):
            port = "ref_a_flat" if kind == "ring_a" else "ref_b_flat"
            lane = probe[1]
            # Slice first: the flat vector can legitimately contain 'X' in
            # another lane while this one is clean.
            part = self._flat_array(port)[16 * lane + 15:16 * lane]
            return self._decode(part, 16, True)
        if kind == "steer":
            return self._decode(self.dut.steer_tx.value, 18, True)
        if kind == "tree_y":
            return self._decode(self.dut.pix_acc.value, 32, True)
        if kind == "tree_valid":
            return self._decode(self.dut.pix_valid.value, 1, False)
        raise AssertionError(f"unknown probe {probe!r}")

    # ---------------------------------------------------------- scoreboard
    def expect(self, at, probe, value, tag=""):
        self.pending[at].append((probe, value, tag))

    def _check_cycle(self):
        events = self.pending.pop(self.cycle, None)
        if not events:
            return
        for probe, expected, tag in events:
            got = self.read(probe)
            self.checked += 1
            if expected is X:
                if got is not None:
                    self.failures.append((self.cycle, tag, "X", got))
            elif got != expected:
                self.failures.append((self.cycle, tag, expected, got))

    def report(self, phase, limit=30):
        if self.pending:
            stale = sorted(self.pending)
            raise AssertionError(
                f"{phase}: {len(stale)} expectation cycle(s) were never "
                f"checked (first {stale[0]}, current {self.cycle})")
        if not self.failures:
            return
        by_signal = defaultdict(int)
        for _, tag, _, _ in self.failures:
            by_signal[tag.split(":")[-1]] += 1
        lines = [f"{phase}: {len(self.failures)} of {self.checked} checks "
                 f"failed"]
        for tag, count in by_signal.items():
            lines.append(f"  {tag}: {count}")
        for cycle, tag, expected, got in self.failures[:limit]:
            lines.append(f"  cycle {cycle} {tag}: expected {expected!r}, "
                         f"got {got!r}")
        raise AssertionError("\n".join(lines))

    def clear(self):
        self.failures.clear()
        self.checked = 0


def packed(values, bits):
    out = 0
    for i, v in enumerate(values):
        out |= (int(v) & ((1 << bits) - 1)) << (bits * i)
    return out


def group_inputs(g: Golden, p: int, k: int, tx_sel=0):
    x_e = [int(g.xe[CH_PER_LANE * lane + k]) for lane in range(LANES)]
    tx = [int(g.tx[p, CH_PER_LANE * lane + k]) for lane in range(LANES)]
    return dict(
        xp_q6=int(g.x[p]) & 0xFFFF,
        z2_q12=int(g.z[p] * g.z[p]) & MASK33,
        inv_z=int(g.inv_z[p]),
        two_fnum=TWO_FNUM,
        ch_in=k,
        x_e_flat=packed(x_e, 16),
        tx_flat=packed(tx, 18),
        tx_sel=tx_sel,
        ref_force=0,
    )


def schedule_group(b: Bench, g: Golden, p: int, start: int, full=True,
                   ring_x=False):
    """Schedule every stage of one 8-channel group launched at ``start``.

    ``ring_x`` marks the inactive ring pairs as X at the input instead of the
    golden data; the raw a/b register values are then checked by the caller,
    so the golden-data expectations are skipped for those contributions.
    """
    for k in range(CH_PER_LANE):
        for lane in range(LANES):
            c = CH_PER_LANE * lane + k
            tag = f"p{p}c{c}"
            inside = bool(g.inside[p, c])
            if full:
                b.expect(start + k + 1, ("lane", lane, "dx_0"),
                         int(g.x[p] - g.xe[c]), tag + ":dx_0")
                # The index is combinational from u_1, not from dx_0: one
                # register behind dx_0, two behind the port.
                b.expect(start + k + 2, ("lane", lane, "inside_0"),
                         1 if inside else 0, tag + ":inside_0")
                b.expect(start + k + 2, ("lane", lane, "ndx_0"),
                         int(g.ndx0[p, c]), tag + ":ndx_0")
                # ndx_0 -> ndx_1 -> LUT read -> apod_1: four clocks after dx_0,
                # five after the port.
                b.expect(start + k + 5, ("lane", lane, "apod_1"),
                         int(g.apod_at_nf[p, c]), tag + ":apod_1")
                b.expect(start + k + 20, ("lane", lane, "sqrt_y"),
                         int(g.r[p, c]), tag + ":sqrt_y")
                b.expect(start + k + 22, ("lane", lane, "tap_21"),
                         int(g.ring_addr[p, c]), tag + ":tap_21")
                b.expect(start + k + 22, ("lane", lane, "frac_21"),
                         int(g.frac[p, c]), tag + ":frac_21")
                if not (ring_x and not inside):
                    b.expect(start + k + 23, ("ring_a", lane),
                             int(g.a[p, c]), tag + ":rd_a")
                    b.expect(start + k + 23, ("ring_b", lane),
                             int(g.b[p, c]), tag + ":rd_b")
                b.expect(start + k + 24, ("lane", lane, "a_g"),
                         int(g.a[p, c]) if inside else 0, tag + ":a_g")
                b.expect(start + k + 24, ("lane", lane, "b_g"),
                         int(g.b[p, c]) if inside else 0, tag + ":b_g")
                b.expect(start + k + 26, ("lane", lane, "apod_d"),
                         int(g.apod_at_nf[p, c]), tag + ":apod_d")
                b.expect(start + k + 26, ("lane", lane, "rf_i_23"),
                         int(g.v_q3[p, c]) if inside else 0, tag + ":rf_i_23")
            b.expect(start + k + PIPE_LAT, ("lane", lane, "acc_24"),
                     int(g.contrib_rtl[p, c]), tag + ":acc_24")
            b.expect(start + k + PIPE_LAT, ("lane", lane, "acc_valid"),
                     1, tag + ":acc_valid")
    b.expect(start + 7 + PIPE_LAT + TREE_LAT, ("tree_y",),
             int(g.acc_rtl[p]), f"p{p}:pix_acc")
    b.expect(start + 7 + PIPE_LAT + TREE_LAT, ("tree_valid",),
             1, f"p{p}:pix_valid")


async def start_bench(dut):
    # Start low: a rising edge at t=0 would clock the DUT before the
    # combinational fan-out has settled and spray numeric_std metavalue
    # warnings over the log.
    Clock(dut.clk, CLK_PERIOD_NS, unit="ns").start(start_high=False)
    b = Bench(dut)
    b.init_inputs()
    await b.reset()
    return b


async def run_pixel(b: Bench, g: Golden, p: int, full=True):
    await b.load_ring_pixel(g, p)
    await b.pad_to_group()
    start = b.cycle
    schedule_group(b, g, p, start, full=full)
    for k in range(CH_PER_LANE):
        await b.step(**group_inputs(g, p, k))
    while b.cycle <= start + 7 + PIPE_LAT + TREE_LAT:
        await b.step()
    b.report(f"pixel {p}")


def sat(v, w=18):
    hi = (1 << (w - 1)) - 1
    lo = -(1 << (w - 1))
    return hi if v > hi else lo if v < lo else v


# --------------------------------------------------------------------- tests
@cocotb.test()
async def test_tx_steer_and_four_clock_lead(dut):
    """tx_steer is exact and lands four clocks after xp/z.

    xp/z presented at cycle t is the transmit leg of the pixel whose ch=0..7
    group is launched at t+4. A random stream, including negative steering, is
    checked cycle by cycle.
    """
    b = await start_bench(dut)
    rng = np.random.default_rng(20261118)
    seq = []
    for i in range(64):
        z = int(rng.integers(1, 40000))
        xp = int(rng.integers(-24000, 24000))
        xc = int(rng.integers(-500, 500))
        cos = int(rng.integers(-(1 << 21), 1 << 21))
        sin = int(rng.integers(-(1 << 21), 1 << 21))
        if i % 8 == 0:                     # exact broadside codes
            cos, sin = 1 << 21, 0
        seq.append((z, xp, xc, cos, sin))
    for i, (z, xp, xc, cos, sin) in enumerate(seq):
        expected = sat(((z * cos + (xp - xc) * sin) + (1 << 20)) >> 21)
        # Applied at this cycle; tx_steer's two multiplier registers, the
        # adder and the saturating output register put the result at +4.
        b.expect(b.cycle + 4, ("steer",), expected, f"steer i{i}")
        await b.step(steer_z=z, steer_xp=xp & 0xFFFF, steer_xc=xc & 0xFFFF,
                     cos_q21=cos & 0xFFFFFF, sin_q21=sin & 0xFFFFFF)
    await b.idle(5)
    b.report("tx_steer")


@cocotb.test()
async def test_steer_lead_feeds_the_array(dut):
    """The four-clock xp/z lead is the array contract, not just tx_steer's.

    Pixel 3's xp/z is presented at cycle T; the ch=0..7 group is launched at
    T+4 with ``tx_sel`` selecting the shared tx_steer output. If the lead were
    wrong the lane would pair the pixel's geometry with the previous (or next)
    transmit leg and every tap/frac/rf_i below would fail.
    """
    b = await start_bench(dut)
    g = Golden(vector_file())
    await b.load_lut(g.row_apod[3])
    await b.load_ring_pixel(g, 3)
    await b.pad_to_group()
    # Start must be a multiple of 8 for the tree's ch_last phase; start = T+4.
    while b.cycle % 8 != 4:
        await b.step()
    t0 = b.cycle
    await b.step(steer_z=int(g.z[3]), steer_xp=int(g.x[3]) & 0xFFFF,
                 steer_xc=0, cos_q21=1 << 21, sin_q21=0, tx_sel=1)
    await b.idle(3)
    start = b.cycle
    assert start == t0 + 4
    schedule_group(b, g, 3, start, full=True)
    for k in range(CH_PER_LANE):
        await b.step(**group_inputs(g, 3, k, tx_sel=1))
    while b.cycle <= start + 7 + PIPE_LAT + TREE_LAT:
        await b.step()
    b.report("tx_steer lead into the array")


@cocotb.test()
async def test_golden_pixels_real_geometry(dut):
    """Pixels 0..5 through the real broadside geometry, every stage."""
    b = await start_bench(dut)
    g = Golden(vector_file())
    # Every exported row repeats the same 64-entry window, so one shadow load
    # serves all six pixels (the fixture's gain saturates at 32767).
    await b.load_lut(g.row_apod[0])
    for p in range(6):
        await run_pixel(b, g, p, full=True)


@cocotb.test()
async def test_ring_wrap_and_poisoned_even0(dut):
    """The two boundary pixels plus the (j + 1) mod 256 wrap at tap 511."""
    b = await start_bench(dut)
    g = Golden(vector_file())

    # Pixel 6: every channel at rel = 510, frac = 63; the second address wraps
    # to even[0], which the fixture poisons with -32768 and the mux must not
    # select for an even tap.
    await b.load_lut(g.row_apod[6])
    await b.load_ring_pixel(g, 6)
    for c in range(CHANNELS):
        await b._fill_run([(0, 0, c, -32768)])
    await b.pad_to_group()
    start = b.cycle
    schedule_group(b, g, 6, start, full=True)
    for k in range(CH_PER_LANE):
        await b.step(**group_inputs(g, 6, k))
    while b.cycle <= start + 7 + PIPE_LAT + TREE_LAT:
        await b.step()
    b.report("pixel 6")

    # Direct ring addressing, one channel per lane per clock: rel = 510 must
    # present odd[255] / even[255], and the poisoned even[0] must stay unused.
    await b.step(ref_force=1)
    for k in range(CH_PER_LANE):
        taps = [int(g.rel[6, CH_PER_LANE * lane + k]) for lane in range(LANES)]
        for lane in range(LANES):
            c = CH_PER_LANE * lane + k
            b.expect(b.cycle + 1, ("ring_a", lane), int(g.a[6, c]),
                     f"p6c{c}:rd_a")
            b.expect(b.cycle + 1, ("ring_b", lane), int(g.b[6, c]),
                     f"p6c{c}:rd_b")
        await b.step(ref_force=1, ref_tap_flat=packed(taps, 9),
                     ref_ch_flat=packed([k] * LANES, 3))
    await b.idle(2)
    b.report("ring rel=510")

    # Forced tap 511: the odd tap adds one to the even row address, so even[0]
    # is the wrapped partner. a = odd[255], b = even[0] = -32768.
    await b.step(ref_force=1, ref_tap_flat=packed([511] * LANES, 9),
                 ref_ch_flat=packed([0] * LANES, 3))
    b.expect(b.cycle, ("ring_a", 0), int(g.ring_odd[255, 0]), "wrap:odd255")
    b.expect(b.cycle, ("ring_b", 0), -32768, "wrap:even0")
    await b.step()
    await b.step(ref_force=0)
    b.report("ring wrap 511")

    # Pixel 7: rel sweep 0..3, 254..256, 509, 510, per-channel fractions.
    await b.load_lut(g.row_apod[7])
    await b.load_ring_pixel(g, 7)
    await b.pad_to_group()
    start = b.cycle
    schedule_group(b, g, 7, start, full=True)
    for k in range(CH_PER_LANE):
        await b.step(**group_inputs(g, 7, k))
    while b.cycle <= start + 7 + PIPE_LAT + TREE_LAT:
        await b.step()
    b.report("pixel 7")

    # Provenance of the two documented reciprocal effects: the exact-divide
    # index is at most one step above the fabric's, and the only aperture-flag
    # differences are contributions whose exact index is 64 and whose
    # reciprocal index is 63 (the |dx|*2F# = z boundary).
    assert np.abs(g.index_delta).max() <= 1
    assert int((g.index_delta != 0).sum()) == 21
    assert int(g.inside_delta.sum()) == 2
    for p, c in np.argwhere(g.inside_delta):
        assert g.idx_raw[p, c] == 64 and g.nf[p, c] == 63

    # The golden contribution is the exact-index form; the fabric one is the
    # reciprocal form. The two may differ only where those two provenances
    # disagree, and every pixel without such a case must match the file.
    explained = (g.index_delta != 0) | g.inside_delta
    assert np.array_equal(g.contrib_rtl != g.contrib_golden, explained)
    clean = ~np.any(explained.reshape(N_PIX, CHANNELS), axis=1)
    assert clean[0] and clean.sum() == 1
    for p in np.flatnonzero(clean):
        assert np.array_equal(g.contrib_rtl[p], g.contrib_golden[p])
        assert g.acc_rtl[p] == g.acc_golden[p]
    assert int((g.acc_rtl != g.acc_golden).sum()) == 7


@cocotb.test()
async def test_x_ring_entries_are_gated_before_the_multiplier(dut):
    """Plan 3.2: an 'X' at an inactive tap never reaches the accumulator.

    Pixel 0 has 122 of 128 contributions outside the aperture. Their ring
    pairs are written as 'X'; the active pairs keep real data. The lane must
    zero a_g/b_g, rf_i and acc for the inactive ones with no 'X' anywhere in
    the accumulator path.
    """
    b = await start_bench(dut)
    g = Golden(vector_file())
    await b.load_lut(g.row_apod[0])
    await b.load_ring_pixel(g, 0, x_outside=True)
    await b.pad_to_group()
    start = b.cycle
    schedule_group(b, g, 0, start, full=True, ring_x=True)
    for k in range(CH_PER_LANE):
        for lane in range(LANES):
            c = CH_PER_LANE * lane + k
            if g.inside[0, c]:
                continue
            b.expect(start + k + 23, ("ring_a", lane), X, f"p0c{c}:rd_a")
            b.expect(start + k + 23, ("ring_b", lane), X, f"p0c{c}:rd_b")
    for k in range(CH_PER_LANE):
        await b.step(**group_inputs(g, 0, k))
    while b.cycle <= start + 7 + PIPE_LAT + TREE_LAT:
        await b.step()
    b.report("pixel 0 X gating")
    assert int((~g.inside[0]).sum()) == 122

    # Scrub the 'X' pairs. The delay lines have no reset, so the cycles that
    # follow a reset still read stale metadata (valid is low, but the
    # multipliers run); leaving X in the ring would spray numeric_std
    # metavalue assertions over the next test's log.
    scrub = []
    for k in range(CH_PER_LANE):
        for lane in range(LANES):
            c = CH_PER_LANE * lane + k
            if g.inside[0, c]:
                continue
            addr = int(g.ring_addr[0, c]) & 0x1FF
            scrub.append((addr & 1, addr >> 1, c, 0))
            addr2 = (addr + 1) & 0x1FF
            scrub.append((addr2 & 1, addr2 >> 1, c, 0))
    await b._fill_run(scrub)


async def run_timeline(b: Bench, g: Golden, groups, label):
    """Drive a list of ``(start_cycle, pixel)`` groups and scoreboard them all.

    The groups are scheduled before their beats are driven, so a check for an
    early pixel is evaluated while a later one is on the input ports. That is
    the real streaming condition: the 28-clock lane latency and the 5-clock
    tree latency are both in flight at once.
    """
    assert groups, "empty timeline"
    for start, p in groups:
        while b.cycle < start:
            await b.step()
        assert b.cycle == start
        schedule_group(b, g, p, start, full=False)
        for k in range(CH_PER_LANE):
            await b.step(**group_inputs(g, p, k))
    last = groups[-1][0] + 7 + PIPE_LAT + TREE_LAT
    while b.cycle <= last:
        await b.step()
    b.report(label)


@cocotb.test()
async def test_back_to_back_streaming_and_bubbles(dut):
    """Pixels 6 and 7 share a row window: stream them with and without gaps."""
    b = await start_bench(dut)
    g = Golden(vector_file())
    # Both boundary pixels index the same window-relative ring arrays, so one
    # union load serves both (overlapping addresses carry the same sample).
    await b.load_lut(g.row_apod[6])
    await b.load_ring_pixel(g, 6)
    await b.load_ring_pixel(g, 7)
    await b.pad_to_group()
    base = b.cycle

    # Six pixels, no gap: one 8-channel group after another.
    groups = [(base + 8 * n, p) for n, p in enumerate([6, 7, 6, 7, 7, 6])]
    await run_timeline(b, g, groups, "back-to-back")

    # Same stream with one whole contribution group (8 clocks) of bubbles
    # between pixels: the lane latency is fixed, so the acc of each real pixel
    # must still land at start + 28 and the tree must still pulse per pixel.
    base = b.cycle
    while base % 8:
        base += 1
    gaps = []
    cursor = base
    for p in [7, 6, 7]:
        gaps.append((cursor, p))
        cursor += 16                      # 8 real + 8 bubble clocks
    await run_timeline(b, g, gaps, "bubbles")


@cocotb.test()
async def test_mid_stream_synchronous_reset(dut):
    """A synchronous reset in the middle of a group cannot corrupt the next."""
    b = await start_bench(dut)
    g = Golden(vector_file())
    await b.load_lut(g.row_apod[6])
    await b.load_ring_pixel(g, 6)
    await b.load_ring_pixel(g, 7)
    await b.pad_to_group()

    for k in range(4):
        await b.step(**group_inputs(g, 6, k))
    await b.reset(cycles=2)
    await b.idle(4)

    await b.pad_to_group()
    start = b.cycle
    schedule_group(b, g, 7, start, full=True)
    for k in range(CH_PER_LANE):
        await b.step(**group_inputs(g, 7, k))
    while b.cycle <= start + 7 + PIPE_LAT + TREE_LAT:
        await b.step()
    b.report("post-reset pixel 7")


@cocotb.test()
async def test_acc_valid_latency_after_reset(dut):
    """The first contribution after reset is valid exactly C_PIPE_LAT later."""
    b = await start_bench(dut)
    g = Golden(vector_file())
    await b.load_lut(g.row_apod[3])
    await b.load_ring_pixel(g, 3)

    # Release the reset and launch channel 0 in the same cycle: that is the
    # boundary the valid chain is defined at.
    for _ in range(2):
        await b.step(rst_n=0)
    start = b.cycle
    await b.step(rst_n=1, **group_inputs(g, 3, 0))
    for k in range(1, CH_PER_LANE):
        await b.step(**group_inputs(g, 3, k))

    rises = []
    got_late = []
    first_acc = None
    for _ in range(48):
        await b.step()
        c = b.cycle - 1
        val = b._decode(b.handle(0, "acc_valid").value, 1, False)
        if val == 1:
            rises.append(c)
            if c == start + PIPE_LAT:
                first_acc = b._decode(b.handle(0, "acc_24").value, 32, True)
        elif c >= start + PIPE_LAT:
            got_late.append(c)
    b.report("acc_valid")
    assert rises, "acc_valid never rose"
    assert rises[0] == start + PIPE_LAT, (
        f"first acc_valid at {rises[0]}, expected {start + PIPE_LAT}")
    assert not got_late, f"acc_valid dropped after warm-up at {got_late[:5]}"
    assert len(rises) == 48 - PIPE_LAT + 8, (
        f"acc_valid has gaps: {len(rises)} high cycles")
    assert first_acc == int(g.contrib_rtl[3, 0]), (
        f"first acc_24 {first_acc} != {int(g.contrib_rtl[3, 0])}")


@cocotb.test()
async def test_lut_shadow_is_per_lane(dut):
    """Each lane reads its own shadow LUT: distinct values, same index."""
    b = await start_bench(dut)
    for lane in range(LANES):
        await b.step(lut_we=1, lut_lane=lane, lut_addr=0,
                     lut_data=0x1000 + lane)
    await b.step(lut_we=0)
    # dx = 0 with z = 4000 gives inside = 1 and index 0 in every lane; the
    # ring address is 4000 >> 6 = 62 with frac 32 everywhere. Define that pair
    # so the (unused) interpolator never sees a leftover 'X' from the gating
    # test: the accumulator is not the subject here, a clean log is.
    writes = []
    for c in range(CHANNELS):
        writes.append((0, 31, c, 0))      # absolute sample 62 (even)
        writes.append((1, 31, c, 0))      # absolute sample 63 (odd)
    await b._fill_run(writes)
    await b.pad_to_group()
    start = b.cycle
    for k in range(CH_PER_LANE):
        b.expect(start + k + 2, ("lane", 0, "ndx_0"), 0, "lut:ndx")
        for lane in range(LANES):
            b.expect(start + k + 5, ("lane", lane, "apod_1"),
                     0x1000 + lane, f"lut lane{lane}")
        await b.step(xp_q6=0, z2_q12=4000 * 4000, inv_z=(1 << 22) // 4000,
                     two_fnum=TWO_FNUM, ch_in=k, x_e_flat=0, tx_flat=0,
                     tx_sel=0, ref_force=0)
    while b.cycle <= start + 7 + 5:
        await b.step()
    b.report("lut per-lane")
