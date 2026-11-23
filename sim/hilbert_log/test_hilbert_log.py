"""cocotb tests for the post-DAS chain: linebuf -> Hilbert -> envelope -> log2.

Reading order when a test fails:

1. ``linebuf_banks_and_centre_bypass``   the 16-bank circular buffer and the
   ``x[n+7]`` bypass register on their own;
2. ``fir_tap_map_and_centre``            one non-zero window sample at a time:
   every tap lands on the right bank and ``I`` is exactly ``din(7)``;
3. ``fir_matches_the_golden_vectors``    all 8 x 64 ``i_q4``/``q_q4`` vectors,
   back to back, and again with ``valid_in`` bubbles;
4. ``envelope_matches_the_golden_vectors``   ``i18``/``q18``/``env_mag`` with the
   golden ``GAIN_SHIFT``, the symmetric clamp, and valid_in bubbles;
5. ``log_law_matches_host``              the 410/205 Q16 law in both dB modes;
6. ``golden_code_is_bit_exact``          the full ``hilbert_log.npz`` frame, 0 LSB;
7. ``chain_stream_8x64``                  the four stages wired together, with
   top/bottom zero padding, bubbles and a mid-stream synchronous reset;
8. ``chain_stream_32x256``                every column, two bank wraps, both
   pads, through the whole chain;
9. ``chain_stream_768x256``               the literal 256 x 768 frame, opt-in
   with ``HILBERT_LOG_SLOW=1`` (about six minutes under GHDL+VPI).

The oracle is ``host/ref_fixed.py`` (the specification of record), imported from
the main checkout when this sim runs in a linked worktree. The golden file is
re-derived on load, so a stale ``hilbert_log.npz`` cannot pass silently.

Vector lookup order: ``$HILBERT_LOG_VECTORS``, ``sim/hilbert_log/vectors``,
``<checkout>/host/out/vectors``, then the main checkout behind
``git rev-parse --git-common-dir`` (a linked worktree has no ``host/out``).
"""

from __future__ import annotations

import os
import random
import subprocess
import sys
from pathlib import Path

import cocotb
import numpy as np
from cocotb.clock import Clock
from cocotb.triggers import RisingEdge, Timer

CLK_PERIOD_NS = 10                  # 100 MHz fabric clock

# Measured and directed-checked in this harness (see das_lane's 28-clock map for
# the same style of contract):
FIR_LAG = 5                         # din -> i_out/q_out/q_valid
ENV_LAG = 20                        # i_in -> mag/mag_valid (pow + sqrt 18)
LOG_LAG = 5                         # mag -> pixel/pix_valid
CHAIN_LAG = FIR_LAG + ENV_LAG + LOG_LAG

ENV_CLAMP_MIN = -(1 << 17)          # C_ENV_IN_BITS = 18
ENV_CLAMP_MAX = (1 << 17) - 1
ENV_MAG_MAX = (1 << 18) - 1

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]


# --------------------------------------------------------------------- oracle
def main_checkout_root() -> Path:
    """The checkout that owns this one's ``.git`` (main repo in a worktree)."""
    try:
        out = subprocess.check_output(
            ["git", "-C", str(REPO), "rev-parse", "--path-format=absolute",
             "--git-common-dir"],
            text=True, stderr=subprocess.DEVNULL).strip()
        cand = Path(out).parent
        if (cand / "host" / "ref_fixed.py").is_file():
            return cand
    except (OSError, subprocess.CalledProcessError):
        pass
    return REPO


def host_model():
    """``host.ref_fixed`` from the checkout the golden file was generated in."""
    root = main_checkout_root()
    if str(root) not in sys.path:
        sys.path.insert(0, str(root))
    import host.ref_fixed as rf      # noqa: PLC0415 - path is set above
    return rf


def vector_file() -> Path:
    override = os.environ.get("HILBERT_LOG_VECTORS")
    candidates = []
    if override:
        candidates.append(Path(override))
    candidates += [
        HERE / "vectors" / "hilbert_log.npz",
        REPO / "host" / "out" / "vectors" / "hilbert_log.npz",
        main_checkout_root() / "host" / "out" / "vectors" / "hilbert_log.npz",
    ]
    for cand in candidates:
        if cand.is_file():
            return cand
    raise AssertionError(
        "hilbert_log.npz not found; looked at "
        + ", ".join(str(c) for c in candidates)
        + ". Generate it with `uv run python -m host.ref_fixed --vectors`.")


def load_npz() -> dict[str, np.ndarray]:
    """The golden frame, re-derived against ``host/ref_fixed.py``."""
    rf = host_model()
    with np.load(vector_file()) as z:
        d = {k: z[k] for k in z.files}

    for key in ("x_q4", "i_q4", "q_q4", "i18", "q18", "env_mag", "code",
                "env_shift", "peak_mag", "taps_q15", "log2_lut_q12"):
        assert key in d, f"hilbert_log.npz is missing {key!r}"

    x = d["x_q4"].astype(np.int64)
    shift = int(d["env_shift"][0])
    peak = int(d["peak_mag"][0])

    if not np.array_equal(d["i_q4"].astype(np.int64), x):
        raise AssertionError("hilbert_log.npz i_q4 is not the compounded image")
    if not np.array_equal(d["taps_q15"].astype(np.int64),
                          rf.hilbert_taps_q15().astype(np.int64)):
        raise AssertionError("hilbert_log.npz taps_q15 disagrees with ref_fixed")
    if not np.array_equal(d["log2_lut_q12"].astype(np.int64),
                          rf.log2_lut_q12().astype(np.int64)):
        raise AssertionError("hilbert_log.npz log2_lut_q12 disagrees with ref_fixed")

    q = rf.hilbert_fir_q15(x)
    if not np.array_equal(q, d["q_q4"].astype(np.int64)):
        i = int(np.argmax(q.ravel() != d["q_q4"].astype(np.int64).ravel()))
        raise AssertionError(
            f"hilbert_log.npz q_q4 disagrees with ref_fixed at {i}: "
            f"file {int(d['q_q4'].ravel()[i])} host {int(q.ravel()[i])}")

    # The envelope has no env_pre port, so i18/q18 are verified as the fixture's
    # pre-sqrt values: they must be exactly the host's clipped right shift.
    i18 = np.clip(x >> shift, ENV_CLAMP_MIN, ENV_CLAMP_MAX)
    q18 = np.clip(q >> shift, ENV_CLAMP_MIN, ENV_CLAMP_MAX)
    for key, want in (("i18", i18), ("q18", q18)):
        if not np.array_equal(want, d[key].astype(np.int64)):
            i = int(np.argmax(want.ravel() != d[key].astype(np.int64).ravel()))
            raise AssertionError(
                f"hilbert_log.npz {key} disagrees with ref_fixed at {i}: "
                f"file {int(d[key].ravel()[i])} host {int(want.ravel()[i])}")

    mag, code, host_shift, host_peak = rf.envelope_u8(x, q, gain_shift=shift)
    if host_shift != shift or host_peak != peak:
        raise AssertionError(
            f"hilbert_log.npz shift/peak {shift}/{peak}, host {host_shift}/{host_peak}")
    if not np.array_equal(np.asarray(mag, np.int64),
                          d["env_mag"].astype(np.int64)):
        i = int(np.argmax(np.asarray(mag, np.int64).ravel()
                          != d["env_mag"].astype(np.int64).ravel()))
        raise AssertionError(
            f"hilbert_log.npz env_mag disagrees with ref_fixed at {i}: "
            f"file {int(d['env_mag'].ravel()[i])} host {int(mag.ravel()[i])}")
    if not np.array_equal(np.asarray(code, np.int64), d["code"].astype(np.int64)):
        i = int(np.argmax(np.asarray(code, np.int64).ravel()
                          != d["code"].astype(np.int64).ravel()))
        raise AssertionError(
            f"hilbert_log.npz code disagrees with ref_fixed at {i}: "
            f"file {int(d['code'].ravel()[i])} host {int(code.ravel()[i])}")
    return d


# ------------------------------------------------------------------- helpers
def sgn(value, bits: int = 32) -> int:
    """Two's-complement interpretation of a std_logic_vector read as unsigned."""
    v = int(value) & ((1 << bits) - 1)
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def pack_arr(values) -> int:
    """Pack 16 signed(31 downto 0) bank samples into the 512-bit din bus."""
    word = 0
    for i, v in enumerate(values):
        word |= (int(v) & 0xFFFFFFFF) << (32 * i)
    return word


def unpack_arr(word) -> list[int]:
    word = int(word)
    return [sgn((word >> (32 * i)) & 0xFFFFFFFF) for i in range(16)]


def fir_windows(x: np.ndarray) -> np.ndarray:
    """``(axial, lateral, 16)`` windows: din(j) = x[lateral, axial+7-j].

    ``hilbert_log.npz`` stores the image as ``(nx, nz)`` = (lateral, axial), and
    ``hilbert_fir_q15`` runs along ``nz`` (axis 1). The fabric streams depth rows
    (axial) and lateral columns, so the harness transposes the window into
    stream order. The FIR is centred: output row n needs n-7 .. n+7, zero padded.
    """
    lat, ax = x.shape
    win = np.zeros((ax, lat, 16), np.int64)
    for j in range(15):
        off = 7 - j                      # din(j) = x[lateral, n + off]
        src = np.zeros((lat, ax), np.int64)
        if off >= 0:
            src[:, : ax - off] = x[:, off:]
        else:
            src[:, -off:] = x[:, : ax + off]
        win[:, :, j] = src.T
    return win


async def start(dut) -> None:
    cocotb.start_soon(Clock(dut.clk, CLK_PERIOD_NS, unit="ns").start())
    dut.rst_n.value = 0
    for name in ("wr_en", "wr_row", "wr_col", "wr_data", "rd_col", "rot_row",
                 "chain_valid", "gain_shift", "ref_peak", "ref16", "debug_x2",
                 "d_din", "d_fir_valid_in", "d_env_i", "d_env_q",
                 "d_env_valid_in", "d_mag", "d_log_valid_in", "compat_mag",
                 "compat_valid_in"):
        getattr(dut, name).value = 0
    for _ in range(3):
        await RisingEdge(dut.clk)
    dut.rst_n.value = 1
    await RisingEdge(dut.clk)
    await Timer(1, unit="ns")


async def cycle(dut) -> None:
    await RisingEdge(dut.clk)
    await Timer(1, unit="ns")


def stream_cycles(samples, in_valids, lag: int) -> list[int]:
    """Assert ``valid_out`` is ``valid_in`` delayed by ``lag`` and return the
    cycles where a result is valid."""
    in_cycles = [i for i, v in enumerate(in_valids) if v]
    out_cycles = [i for i, s in enumerate(samples) if s[0]]
    if out_cycles != [i + lag for i in in_cycles]:
        first = next((k for k, (a, b) in enumerate(zip(out_cycles, in_cycles))
                      if a != b + lag), None)
        offs = {a - b for a, b in zip(out_cycles, in_cycles)}
        raise AssertionError(
            f"valid map is not input+{lag}: {len(out_cycles)} results for "
            f"{len(in_cycles)} inputs, first break at index {first}; "
            f"constant offsets seen: {sorted(offs)[:4]}, "
            f"first in {in_cycles[:3]}, out {out_cycles[:3]}")
    return out_cycles


def expect_equal(got, want, what: str) -> None:
    if len(got) != len(want):
        raise AssertionError(f"{what}: {len(got)} results for {len(want)} vectors")
    for i, (g, w) in enumerate(zip(got, want)):
        if g != w:
            raise AssertionError(f"{what} vector {i}: got {g}, want {w}")


def clamp_signed(v: int, bits: int) -> int:
    lo, hi = -(1 << (bits - 1)), (1 << (bits - 1)) - 1
    return max(lo, min(hi, v))


def round_shift(v: int, s: int) -> int:
    """``shift_right(v + 2**(s-1), s)``, ties toward +infinity."""
    return (v + (1 << (s - 1))) >> s


# --------------------------------------------------------------- line buffer
@cocotb.test()
async def linebuf_banks_and_centre_bypass(dut) -> None:
    """16 banks at ``row mod 16``, a registered read, and the x[n+7] bypass."""
    await start(dut)
    rng = random.Random(0x11B0)

    vals = [rng.randrange(-(1 << 31), 1 << 31) for _ in range(16)]
    for r, v in enumerate(vals):
        dut.wr_en.value = 1
        dut.wr_row.value = r
        dut.wr_col.value = 5
        dut.wr_data.value = v & 0xFFFFFFFF
        dut.rd_col.value = 5
        await cycle(dut)
        assert sgn(dut.bypass.value) == v, (
            f"bypass after writing row {r} is {sgn(dut.bypass.value)}, want {v}")

    dut.wr_en.value = 0
    dut.rd_col.value = 5
    await cycle(dut)
    banks = unpack_arr(dut.rd_flat.value)
    assert banks == vals, "bank b does not hold row b after 16 rows"

    # Bank = row mod 16, and only that bank changes.
    new = -(1 << 31) + 17
    dut.wr_en.value = 1
    dut.wr_row.value = 4                    # row 20 mod 16
    dut.wr_col.value = 5
    dut.wr_data.value = new & 0xFFFFFFFF
    await cycle(dut)
    dut.wr_en.value = 0
    dut.rd_col.value = 5
    await cycle(dut)
    want = list(vals)
    want[4] = new
    assert unpack_arr(dut.rd_flat.value) == want, (
        "writing row 20 did not land in bank 4 only")


# ------------------------------------------------------------------- Hilbert
@cocotb.test()
async def fir_tap_map_and_centre(dut) -> None:
    """Every non-zero tap on its own bank, and I = din(7) exactly.

    One window sample at a time is the sharpest alignment test: the pair
    differences are zero for every other tap, so q isolates h[j]. It also proves
    din(15) is unused (the 16th bank is headroom, not a tap).
    """
    await start(dut)
    rf = host_model()
    taps = [int(t) for t in rf.hilbert_taps_q15()]

    samples = [1, -1, 12345, -12345, (1 << 31) - 1, -(1 << 31)]
    windows, want = [], []
    for j in range(16):
        for s in samples:
            w = [0] * 16
            w[j] = s
            windows.append(w)
            i = s if j == 7 else 0
            acc = taps[j] * s if j < 15 else 0
            q = clamp_signed(round_shift(acc, 15), 32)
            want.append((i, q))

    samples = await drive_fir(dut, windows, [1] * len(windows))
    stream_cycles(samples, [1] * len(windows), FIR_LAG)
    got = [(s[1], s[2]) for s in samples if s[0]]
    expect_equal(got, want, "tap isolation")


async def drive_fir(dut, windows, valids):
    assert len(windows) == len(valids)
    out = []
    for w, v in zip(windows, valids):
        dut.d_din.value = pack_arr(w)
        dut.d_fir_valid_in.value = int(v)
        await cycle(dut)
        out.append((int(dut.d_fir_valid.value),
                    sgn(dut.d_fir_i.value), sgn(dut.d_fir_q.value)))
    dut.d_fir_valid_in.value = 0
    for _ in range(FIR_LAG):
        await cycle(dut)
        out.append((int(dut.d_fir_valid.value),
                    sgn(dut.d_fir_i.value), sgn(dut.d_fir_q.value)))
    return out


@cocotb.test()
async def fir_matches_the_golden_vectors(dut) -> None:
    """All 8 x 64 i_q4/q_q4 vectors, one window per clock, 0 LSB."""
    d = load_npz()
    x = d["i_q4"].astype(np.int64)
    windows = fir_windows(x).reshape(-1, 16)
    want = list(zip(x.T.ravel().tolist(),
                    d["q_q4"].astype(np.int64).T.ravel().tolist()))

    await start(dut)
    samples = await drive_fir(dut, windows, [1] * len(windows))
    stream_cycles(samples, [1] * len(windows), FIR_LAG)
    got = [(s[1], s[2]) for s in samples if s[0]]
    expect_equal(got, want, "Hilbert")


@cocotb.test()
async def fir_bubbles_keep_the_stream_aligned(dut) -> None:
    """The same windows with valid_in gaps and garbage on the idle cycles."""
    d = load_npz()
    x = d["i_q4"].astype(np.int64)
    windows = fir_windows(x).reshape(-1, 16)
    want = list(zip(x.T.ravel().tolist(),
                    d["q_q4"].astype(np.int64).T.ravel().tolist()))

    rng = random.Random(0xB0BB1E)
    valids: list[int] = []
    while len(valids) < len(windows):
        valids.extend([1] * rng.randint(1, 5))
        valids.extend([0] * rng.randint(1, 3))
    valids = valids[: len(windows)]
    valids[300:340] = [0] * 40                       # one long stall mid-frame

    driven = [w if valids[i] else [rng.randrange(-(1 << 31), 1 << 31)
                                   for _ in range(16)]
              for i, w in enumerate(windows)]

    await start(dut)
    samples = await drive_fir(dut, driven, valids)
    out_cycles = stream_cycles(samples, valids, FIR_LAG)
    keep = [i for i, v in enumerate(valids) if v]
    got = [(s[1], s[2]) for s in samples if s[0]]
    expect_equal(got, [want[i] for i in keep], "Hilbert with bubbles")
    assert out_cycles, "no output at all"


# ------------------------------------------------------------------ envelope
async def drive_env(dut, i_vals, q_vals, valids):
    assert len(i_vals) == len(q_vals) == len(valids)
    out = []
    for i, q, v in zip(i_vals, q_vals, valids):
        dut.d_env_i.value = int(i) & 0xFFFFFFFF
        dut.d_env_q.value = int(q) & 0xFFFFFFFF
        dut.d_env_valid_in.value = int(v)
        await cycle(dut)
        out.append((int(dut.d_env_valid.value), int(dut.d_env_mag.value)))
    dut.d_env_valid_in.value = 0
    for _ in range(ENV_LAG):
        await cycle(dut)
        out.append((int(dut.d_env_valid.value), int(dut.d_env_mag.value)))
    return out


@cocotb.test()
async def envelope_matches_the_golden_vectors(dut) -> None:
    """i18/q18/env_mag with the golden GAIN_SHIFT, one sample per clock."""
    d = load_npz()
    shift = int(d["env_shift"][0])
    i_vals = d["i_q4"].astype(np.int64).ravel().tolist()
    q_vals = d["q_q4"].astype(np.int64).ravel().tolist()
    want = d["env_mag"].astype(np.int64).ravel().tolist()

    await start(dut)
    dut.gain_shift.value = shift
    samples = await drive_env(dut, i_vals, q_vals, [1] * len(i_vals))
    stream_cycles(samples, [1] * len(i_vals), ENV_LAG)
    got = [s[1] for s in samples if s[0]]
    expect_equal(got, want, "envelope")


@cocotb.test()
async def envelope_bubbles_keep_the_stream_aligned(dut) -> None:
    """The golden i/q with valid_in gaps and garbage on the idle cycles."""
    d = load_npz()
    shift = int(d["env_shift"][0])
    i_vals = d["i_q4"].astype(np.int64).ravel().tolist()
    q_vals = d["q_q4"].astype(np.int64).ravel().tolist()
    want = d["env_mag"].astype(np.int64).ravel().tolist()

    rng = random.Random(0xE7B0BB1E)
    valids: list[int] = []
    while len(valids) < len(i_vals):
        valids.extend([1] * rng.randint(1, 5))
        valids.extend([0] * rng.randint(1, 3))
    valids = valids[: len(i_vals)]
    valids[200:230] = [0] * 30

    driven_i = [i_vals[i] if valids[i] else
                rng.randrange(-(1 << 31), 1 << 31) for i in range(len(i_vals))]
    driven_q = [q_vals[i] if valids[i] else
                rng.randrange(-(1 << 31), 1 << 31) for i in range(len(q_vals))]

    await start(dut)
    dut.gain_shift.value = shift
    samples = await drive_env(dut, driven_i, driven_q, valids)
    stream_cycles(samples, valids, ENV_LAG)
    keep = [i for i, v in enumerate(valids) if v]
    got = [s[1] for s in samples if s[0]]
    expect_equal(got, [want[i] for i in keep], "envelope with bubbles")


@cocotb.test()
async def envelope_gain_shift_clamps_instead_of_wrapping(dut) -> None:
    """GAIN_SHIFT is a right shift, and the 18-bit input clamps symmetrically.

    The clamp is the safety property: a mis-programmed gain must clip, never
    wrap a bright sample dark. The cases below include values that the
    pre-fix ``shift_left`` implementation sent straight to +full scale.
    """
    await start(dut)
    rf = host_model()

    cases = [
        # (i_q4, q_q4, gain_shift)
        (0, 0, 0),
        (ENV_CLAMP_MAX, 0, 0),                   # exactly +rail
        (ENV_CLAMP_MAX + 1, 0, 0),               # one past the rail
        (ENV_CLAMP_MIN, 0, 0),                   # exactly -rail
        (ENV_CLAMP_MIN - 1, 0, 0),               # one past the rail
        (1 << 20, 0, 0),                         # would clip to +131071
        (-(1 << 20), 0, 0),                      # would clip to -131072
        ((1 << 20), -(1 << 20), 0),              # both rails: sqrt(2)*2^17
        (4096, 0, 5),                            # 128 after >>5
        (4097, 0, 5),                            # 128 after >>5 (floor)
        (-4096, 0, 5),                           # -128
        (-4097, 0, 5),                           # -129
        ((1 << 31) - 1, 0, 31),                  # 0
        (-(1 << 31), 0, 31),                     # -1
        ((1 << 31) - 1, -((1 << 31) - 1), 12),   # large but in range
        (9_000_000, -230_000, 7),                # the golden frame's peak scale
    ]

    i_vals = [c[0] for c in cases]
    q_vals = [c[1] for c in cases]
    for _, _, s in cases:
        assert 0 <= s <= 31

    # Host mag, one gain shift at a time (envelope_u8 takes a scalar shift).
    want = []
    for i, q, s in cases:
        mag, _, _, _ = rf.envelope_u8(np.array([[i]]), np.array([[q]]),
                                      gain_shift=s)
        want.append(int(mag[0, 0]))

    got = []
    for i, q, s in cases:
        dut.gain_shift.value = s
        out = await drive_env(dut, [i], [q], [1])
        out = [o for o in out if o[0]]
        assert len(out) == 1, f"envelope produced {len(out)} results for {i},{q},{s}"
        got.append(out[0][1])

    expect_equal(got, want, "envelope clamp")


# ---------------------------------------------------------------------- log2
def log_codes(rf, mags, peak: int | None, db_per_lsb: float):
    """The host law, with an explicit peak (or None for the in-frame peak)."""
    return rf.log_compress_u8(np.asarray(mags, np.int64), peak=peak,
                              db_per_lsb=db_per_lsb).astype(np.int64)


async def drive_log(dut, mags, valids):
    out = []
    for m, v in zip(mags, valids):
        dut.d_mag.value = int(m) & 0x3FFFF
        dut.d_log_valid_in.value = int(v)
        await cycle(dut)
        out.append((int(dut.d_log_valid.value), int(dut.d_code.value)))
    dut.d_log_valid_in.value = 0
    for _ in range(LOG_LAG):
        await cycle(dut)
        out.append((int(dut.d_log_valid.value), int(dut.d_code.value)))
    return out


def log_ref_peak_for(peak: int) -> int:
    """UQ4.12 of log2(peak): what the 16-bit CSR comment says LOG_REF_PEAK is."""
    rf = host_model()
    return int(rf.log2_q12(np.array([peak]))[0])


async def drive_compat(dut, mags, valids):
    """The default-generic instance: 16-bit UQ4.12 reference."""
    out = []
    for m, vv in zip(mags, valids):
        dut.compat_mag.value = int(m) & 0x3FFFF
        dut.compat_valid_in.value = int(vv)
        await cycle(dut)
        out.append((int(dut.compat_valid.value), int(dut.compat_code.value)))
    dut.compat_valid_in.value = 0
    for _ in range(LOG_LAG):
        await cycle(dut)
        out.append((int(dut.compat_valid.value), int(dut.compat_code.value)))
    return out


@cocotb.test()
async def log_law_matches_host(dut) -> None:
    """The 410/205 Q16 slope and the +255 offset, both dB modes, 0 LSB.

    A reference of 32,000 keeps ``log2(ref)`` inside the 16-bit UQ4.12 port, so
    this test isolates the law from the reference-width bug proven by
    ``sixteen_bit_reference_cannot_reach_the_frame_peak``.
    """
    rf = host_model()
    peak = 32_000

    rng = random.Random(0x10C0DE)
    edges = [0, 1, 2, 3, 4, 7, 8, 15, 16, 17, 31, 32, 329, 1023, 1024, 1025,
             32767, 32768, 65535, 65536, 131071, 131072, ENV_MAG_MAX]
    random_mags = [rng.randrange(0, ENV_MAG_MAX + 1) for _ in range(4096)]
    mags = edges + random_mags

    await start(dut)
    dut.ref_peak.value = peak
    for debug, db in ((0, 0.235), (1, 0.47)):
        dut.debug_x2.value = debug
        want = log_codes(rf, mags, peak, db).tolist()
        samples = await drive_log(dut, mags, [1] * len(mags))
        stream_cycles(samples, [1] * len(mags), LOG_LAG)
        got = [s[1] for s in samples if s[0]]
        expect_equal(got, want, f"log law ({db} dB/LSB)")


@cocotb.test()
async def log_bubbles_keep_the_stream_aligned(dut) -> None:
    """Garbage magnitudes on idle cycles must not leak into the stream."""
    rf = host_model()
    peak = 32_000
    rng = random.Random(0xB0B1E5)
    mags = [rng.randrange(0, ENV_MAG_MAX + 1) for _ in range(2048)]
    valids = [1 if rng.random() < 0.6 else 0 for _ in mags]
    driven = [mags[i] if valids[i] else rng.randrange(0, ENV_MAG_MAX + 1)
              for i in range(len(mags))]

    await start(dut)
    dut.ref_peak.value = peak
    samples = await drive_log(dut, driven, valids)
    stream_cycles(samples, valids, LOG_LAG)
    keep = [i for i, v in enumerate(valids) if v]
    want = log_codes(rf, [mags[i] for i in keep], peak, 0.235).tolist()
    got = [s[1] for s in samples if s[0]]
    expect_equal(got, want, "log with bubbles")


@cocotb.test()
async def golden_code_is_bit_exact(dut) -> None:
    """The golden frame's uint8 codes, 0 LSB, both dB modes.

    ``log2_lut`` runs with ``C_REF_BITS => 18, C_REF_IS_RAW => true`` and is
    driven by the frame's raw ``peak_mag`` (70,313), which is exactly what
    ADR-0003 §6 says ``FRAME_PEAK_ENV -> LOG_REF_PEAK`` carries. Both values
    need 17 bits, so this is the test that fails on the 16-bit default and
    passes as soon as the reference has room.
    """
    d = load_npz()
    rf = host_model()
    peak = int(d["peak_mag"][0])
    mags = d["env_mag"].astype(np.int64).ravel().tolist()
    want = d["code"].astype(np.int64).ravel().tolist()

    await start(dut)
    dut.ref_peak.value = peak
    dut.debug_x2.value = 0
    samples = await drive_log(dut, mags, [1] * len(mags))
    stream_cycles(samples, [1] * len(mags), LOG_LAG)
    got = [s[1] for s in samples if s[0]]
    expect_equal(got, want, "golden code")

    want47 = log_codes(rf, mags, peak, 0.47).tolist()
    dut.debug_x2.value = 1
    samples = await drive_log(dut, mags, [1] * len(mags))
    stream_cycles(samples, [1] * len(mags), LOG_LAG)
    got = [s[1] for s in samples if s[0]]
    expect_equal(got, want47, "golden code, 0.47 dB/LSB")


@cocotb.test()
async def sixteen_bit_reference_cannot_reach_the_frame_peak(dut) -> None:
    """The 16-bit reference port is one bit short for this frame, provably.

    ``peak_mag = 70,313`` needs 17 bits (2**16 - 1 = 65,535) and
    ``log2(peak) = 65,951`` needs 17 as well, so a 16-bit UQ4.12 reference can
    never reproduce the golden codes. The default-generic instance is driven
    with the truncated value and the mismatch is asserted: when cpcw_csr and
    cpcw_top are widened to ``C_REF_BITS => 18, C_REF_IS_RAW => true`` this
    test should be deleted, not made to pass.
    """
    d = load_npz()
    peak = int(d["peak_mag"][0])
    ref = log_ref_peak_for(peak)
    mags = d["env_mag"].astype(np.int64).ravel().tolist()
    want = d["code"].astype(np.int64).ravel().tolist()

    assert peak > 0xFFFF, f"peak {peak} fits 16 bits; the fixture no longer proves the bug"
    assert ref > 0xFFFF, f"log2(peak) {ref} fits 16 bits; the fixture no longer proves the bug"

    await start(dut)
    dut.ref16.value = ref & 0xFFFF
    dut.debug_x2.value = 0
    samples = await drive_compat(dut, mags, [1] * len(mags))
    stream_cycles(samples, [1] * len(mags), LOG_LAG)
    got = [s[1] for s in samples if s[0]]
    bad = [(i, g, w) for i, (g, w) in enumerate(zip(got, want)) if g != w]
    assert bad, (
        "a 16-bit reference reproduced the golden frame; the fixture no longer "
        "exercises the width bug")
    i, g, w = bad[0]
    dut._log.info(
        "16-bit UQ4.12 ref %d (log2(peak)=%d truncated): %d/%d codes wrong, "
        "first at %d: got %d want %d", ref & 0xFFFF, ref, len(bad), len(want),
        i, g, w)


# ---------------------------------------------------------------- full chain
# Measured in chain_stream_8x64 and asserted there. A window consumed at cycle
# s produces fir_valid at s+FIR_CHAIN, mag at s+ENV_CHAIN and pixel at
# s+CHAIN_LAG. Each hop adds one clock over the per-stage LAG because the next
# stage samples the previous stage's registered output on the following edge.
FIR_CHAIN = FIR_LAG
ENV_CHAIN = FIR_LAG + 1 + ENV_LAG
CHAIN_PIX = FIR_LAG + 1 + ENV_LAG + 1 + LOG_LAG


async def flush_linebuf(dut, lat: int) -> None:
    """Clear the 16 x lat slab this simulation reuses between tests.

    ``hilbert_linebuf`` has no reset port: the M10K powers up zero in silicon,
    but one cocotb simulation runs every test on the same instance, so a test
    that wrote the buffer would leak its bottom rows into the next test's top
    padding. Writing zeros to all 16 banks reproduces power-up without changing
    the RTL interface.
    """
    dut.rst_n.value = 1
    dut.chain_valid.value = 0
    for r in range(16):
        for c in range(lat):
            dut.wr_en.value = 1
            dut.wr_row.value = r
            dut.wr_col.value = c
            dut.wr_data.value = 0
            dut.rd_col.value = c
            dut.rot_row.value = 0
            await cycle(dut)
    dut.wr_en.value = 0


async def run_chain(dut, image, *, reset_at=(), gap_at=()):
    """Stream ``image`` (lateral, axial) through the real four-stage chain.

    Writes are one pixel per clock in depth-major order: axial row n, lateral
    column c. The 7-row top pad is implicit (the line buffer starts zero) and
    the function writes 7 zero rows after the image so the bottom rows are not
    truncated windows. The chain consumes the window for row n at the clock
    after writing it, i.e. output row n-7. Windows with n < 7 are not consumed
    (there is no output row).

    Returns a dict of the four streams plus the consume cycle of every window
    that was actually presented, so a reset or a bubble can be modelled as a
    dropped window rather than a shift.
    """
    lat, ax = image.shape
    pad = 7
    writes = [(n, c, int(image[c, n]) if n < ax else 0)
              for n in range(ax + pad) for c in range(lat)]

    fir, env, pix = [], [], []
    fir_cycles, env_cycles, pix_cycles, consume_cycles = [], [], [], []
    reset_at = set(reset_at)
    gap_at = set(gap_at)

    await flush_linebuf(dut, lat)

    prev = None
    t = 0

    async def one_cycle(wr_en, n, c, val, valid, rot, rst):
        nonlocal t
        dut.wr_en.value = int(wr_en)
        dut.wr_row.value = n % 16
        dut.wr_col.value = c
        dut.wr_data.value = val & 0xFFFFFFFF
        dut.rd_col.value = c
        dut.rot_row.value = rot % 16
        dut.chain_valid.value = int(valid)
        dut.rst_n.value = int(rst)
        await cycle(dut)
        if int(dut.fir_valid.value):
            fir.append((sgn(dut.fir_i.value), sgn(dut.fir_q.value)))
            fir_cycles.append(t)
        if int(dut.env_valid.value):
            env.append(int(dut.env_mag.value))
            env_cycles.append(t)
        if int(dut.pix_valid.value):
            pix.append(int(dut.pix_code.value))
            pix_cycles.append(t)
        t += 1

    for n, c, val in writes:
        # The window presented this cycle belongs to the previous write.
        if prev is None:
            valid = False
            rot = 0
        else:
            ok = prev[0] >= pad and t not in reset_at and t not in gap_at
            valid = ok
            rot = prev[0]
            if valid:
                consume_cycles.append(t)
        await one_cycle(True, n, c, val, valid, rot, t not in reset_at)
        prev = (n, c)

    # Consume the last write's window, then drain every pipeline.
    if prev is not None:
        valid = prev[0] >= pad and t not in reset_at and t not in gap_at
        if valid:
            consume_cycles.append(t)
        await one_cycle(False, prev[0], prev[1], 0, valid, prev[0],
                        t not in reset_at)
    for _ in range(CHAIN_PIX + 2):
        await one_cycle(False, 0, 0, 0, False, 0, True)

    return {
        "fir": fir, "env": env, "pix": pix,
        "fir_cycles": fir_cycles, "env_cycles": env_cycles,
        "pix_cycles": pix_cycles, "consume_cycles": consume_cycles,
    }


def killed_by_reset(consume_cycle: int, reset_at, depth: int) -> bool:
    """A reset low in cycle r clears every stage at the edge ending r."""
    return any(consume_cycle <= r <= consume_cycle + depth for r in reset_at)


def expected_streams(d):
    """Expected i/q/mag/code in chain stream order (axial-major)."""
    return {
        "i": d["i_q4"].astype(np.int64).T.ravel().tolist(),
        "q": d["q_q4"].astype(np.int64).T.ravel().tolist(),
        "mag": d["env_mag"].astype(np.int64).T.ravel().tolist(),
        "code": d["code"].astype(np.int64).T.ravel().tolist(),
    }


@cocotb.test()
async def chain_stream_8x64(dut) -> None:
    """The four stages wired together over the golden 8 x 64 slice.

    Every boundary is checked in stream order: I/Q, envelope magnitude and the
    uint8 code, with the 7-row top pad (implicit zeros) and a 7-row zero pad
    written at the bottom so the last real row is not a truncated window.
    """
    d = load_npz()
    shift = int(d["env_shift"][0])
    lat, ax = d["i_q4"].shape                   # (lateral, axial) = (8, 64)
    image = np.zeros((lat, ax), np.int64)

    await start(dut)
    dut.gain_shift.value = shift
    dut.debug_x2.value = 0
    dut.ref_peak.value = int(d["peak_mag"][0])

    # Bottom pad: 7 zero rows are already part of run_chain, so the image here
    # is the real slice only and the writes cover ax+7 rows.
    image[:, :] = d["i_q4"].astype(np.int64)
    res = await run_chain(dut, image)
    exp = expected_streams(d)

    offs = {c - k for c, k in zip(res["fir_cycles"], res["consume_cycles"])}
    assert offs == {FIR_CHAIN}, f"FIR chain offset {sorted(offs)} != {FIR_CHAIN}"
    offs = {c - k for c, k in zip(res["env_cycles"], res["fir_cycles"])}
    assert offs == {ENV_CHAIN - FIR_CHAIN}, (
        f"envelope chain offset {sorted(offs)} != {ENV_CHAIN - FIR_CHAIN}")
    offs = {c - k for c, k in zip(res["pix_cycles"], res["env_cycles"])}
    assert offs == {CHAIN_PIX - ENV_CHAIN}, (
        f"log chain offset {sorted(offs)} != {CHAIN_PIX - ENV_CHAIN}")

    assert len(res["pix"]) == lat * ax == 512, len(res["pix"])
    expect_equal([i for i, _ in res["fir"]], exp["i"], "chain I")
    expect_equal([q for _, q in res["fir"]], exp["q"], "chain Q")
    expect_equal(res["env"], exp["mag"], "chain env_mag")
    expect_equal(res["pix"], exp["code"], "chain code")


@cocotb.test()
async def chain_bubbles_drop_windows_not_shift_them(dut) -> None:
    """valid_in = 0 between windows: each bubble drops one pixel, in order."""
    d = load_npz()
    shift = int(d["env_shift"][0])
    lat, ax = d["i_q4"].shape
    image = d["i_q4"].astype(np.int64).copy()

    rng = random.Random(0xB0BB1E)
    n_writes = (ax + 7) * lat
    gaps = set()
    for i in range(20, n_writes):
        if rng.random() < 0.25:
            gaps.add(i)
    assert gaps

    await start(dut)
    dut.gain_shift.value = shift
    dut.debug_x2.value = 0
    dut.ref_peak.value = int(d["peak_mag"][0])
    res = await run_chain(dut, image, gap_at=gaps)
    exp = expected_streams(d)

    # The consume cycle of output row n-7, column c is the write cycle + 1;
    # run_chain already dropped the windows whose chain_valid was 0.
    kept = [k for k in range(lat * ax)
            if ((k // lat + 7) * lat + (k % lat) + 1) not in gaps]
    assert len(kept) == len(res["pix"]), (
        f"{len(res['pix'])} pixels for {len(kept)} surviving windows")
    expect_equal(res["pix"], [exp["code"][k] for k in kept], "chain bubbles")
    expect_equal([i for i, _ in res["fir"]], [exp["i"][k] for k in kept],
                 "chain bubbles I")


@cocotb.test()
async def chain_mid_stream_reset_clears_in_flight_only(dut) -> None:
    """A synchronous reset drops the 30-odd windows in flight, not the stream."""
    d = load_npz()
    shift = int(d["env_shift"][0])
    lat, ax = d["i_q4"].shape
    image = d["i_q4"].astype(np.int64).copy()

    # Reset two cycles in the middle of the frame, while writes continue.
    n_writes = (ax + 7) * lat
    reset_at = {n_writes // 2, n_writes // 2 + 1}

    await start(dut)
    dut.gain_shift.value = shift
    dut.debug_x2.value = 0
    dut.ref_peak.value = int(d["peak_mag"][0])
    res = await run_chain(dut, image, reset_at=reset_at)
    exp = expected_streams(d)

    killed = {s for s in res["consume_cycles"]
              if killed_by_reset(s, reset_at, CHAIN_PIX)}
    # consume_cycles holds only the windows that were presented; the pixel
    # index of window s is s - first_consume, and killed windows produce no
    # pixel even though they were presented.
    survivors = [s for s in res["consume_cycles"] if s not in killed]
    first_consume = 7 * lat + 1
    kept = [s - first_consume for s in survivors]
    assert len(res["pix"]) == len(survivors), (
        f"{len(res['pix'])} pixels for {len(survivors)} surviving windows")

    # The surviving windows are still the golden ones, in order. Each stage
    # has its own kill depth: a window can leave the envelope before a later
    # log-stage reset kills the pixel.
    expect_equal(res["pix"], [exp["code"][k] for k in kept], "chain reset")

    env_survivors = [s for s in res["consume_cycles"]
                     if not killed_by_reset(s, reset_at, ENV_CHAIN)]
    env_kept = [s - first_consume for s in env_survivors]
    assert len(res["env"]) == len(env_survivors), (
        f"{len(res['env'])} mags for {len(env_survivors)} envelope survivors")
    expect_equal(res["env"], [exp["mag"][k] for k in env_kept],
                 "chain reset env")

    # No pixel may appear inside the reset + pipeline depth window.
    lo, hi = min(reset_at), max(reset_at) + CHAIN_PIX
    assert not [c for c in res["pix_cycles"] if lo <= c <= hi], (
        "a pixel was produced while the pipeline was clearing")
    assert len(killed) >= len(reset_at), (
        "the reset killed fewer windows than there were reset cycles")


async def run_chain_fullframe(dut, image):
    """Stream a full (lateral, axial) frame and check the uint8 stream.

    Same protocol as ``run_chain``, written as a tight loop: 768 x 256 is
    196,608 pixels and the per-cycle Python matters. The full frame checks the
    uint8 stream (its geometry: 256 columns, 16-bank wrap, both pads); the
    per-pixel I/Q/mag parity is the 8 x 64 chain test and the stage vectors.
    """
    lat, ax = image.shape
    await flush_linebuf(dut, lat)
    dut.rst_n.value = 1
    dut.wr_en.value = 1
    dut.chain_valid.value = 0

    t = 0
    pix, pix_cycles = [], []
    prev = None
    n_rows = ax + 7
    for n in range(n_rows):
        row = n % 16
        for c in range(lat):
            val = int(image[c, n]) if n < ax else 0
            dut.wr_row.value = row
            dut.wr_col.value = c
            dut.wr_data.value = val & 0xFFFFFFFF
            dut.rd_col.value = c
            if prev is None:
                dut.rot_row.value = 0
            else:
                dut.rot_row.value = prev[0] % 16
                if prev[0] == 7 and prev[1] == 0:
                    dut.chain_valid.value = 1
            await cycle(dut)
            if int(dut.pix_valid.value):
                pix.append(int(dut.pix_code.value))
                pix_cycles.append(t)
            t += 1
            prev = (n, c)

    # Last write's window, then drain the pipeline.
    dut.wr_en.value = 0
    dut.chain_valid.value = 1
    dut.rot_row.value = prev[0] % 16
    dut.rd_col.value = prev[1]
    await cycle(dut)
    if int(dut.pix_valid.value):
        pix.append(int(dut.pix_code.value))
        pix_cycles.append(t)
    t += 1
    dut.chain_valid.value = 0
    for _ in range(CHAIN_PIX + 2):
        await cycle(dut)
        if int(dut.pix_valid.value):
            pix.append(int(dut.pix_code.value))
            pix_cycles.append(t)
        t += 1
    return {"pix": pix, "pix_cycles": pix_cycles}


def synthetic_frame(lat: int, ax: int) -> np.ndarray:
    """A 0.22 cycles/sample axial carrier under a Gaussian depth envelope.

    The lateral phase term means no row is a copy of another, so the line
    buffer rotation and every one of the 256 columns are exercised. The peak is
    9e6 in Q28.4, which derives GAIN_SHIFT = 7, the same as the golden frame.
    """
    n = np.arange(ax)[:, None].astype(np.float64)
    c = np.arange(lat)[None, :].astype(np.float64)
    depth = np.exp(-((n - ax / 2.0) / (ax / 4.5)) ** 2)
    phase = 0.4 * np.cos(2 * np.pi * c / lat)
    return np.round(9.0e6 * depth
                    * np.cos(2 * np.pi * 0.22 * n + phase)).astype(np.int64).T


async def _run_full_frame_test(dut, lat: int, ax: int) -> None:
    rf = host_model()
    image = synthetic_frame(lat, ax)
    q = rf.hilbert_fir_q15(image)
    _, code, shift, peak = rf.envelope_u8(image, q)
    assert image.shape == (lat, ax)
    assert peak <= ENV_MAG_MAX, f"frame peak {peak} exceeds the 18-bit envelope port"

    await start(dut)
    dut.gain_shift.value = shift
    dut.debug_x2.value = 0
    dut.ref_peak.value = peak
    res = await run_chain_fullframe(dut, image)

    want_code = np.asarray(code, np.int64).T.ravel().tolist()
    assert len(res["pix"]) == lat * ax, (
        f"{len(res['pix'])} pixels for a {lat} x {ax} frame")
    offset = res["pix_cycles"][0]
    assert [p - offset for p in res["pix_cycles"]] == list(range(len(res["pix"]))), (
        "pixel stream is not one pixel per clock")
    expect_equal(res["pix"], want_code, f"{lat}x{ax} code")


@cocotb.test()
async def chain_stream_32x256(dut) -> None:
    """All 256 columns, two bank wraps, both pads: the default full-width test.

    8,192 pixels, about 15 s under GHDL+VPI. The literal 256 x 768 frame is
    ``chain_stream_768x256``, opt-in because it is 24x this one.
    """
    await _run_full_frame_test(dut, 256, 32)


@cocotb.test(skip=os.environ.get("HILBERT_LOG_SLOW") != "1")
async def chain_stream_768x256(dut) -> None:
    """A complete 256 x 768 frame, byte-exact, opt-in.

    196,608 pixels at one per clock is ~200k cycles; GHDL+VPI runs the probe-rich
    harness at roughly 1.5 ms/cycle, so this test alone took 337 s. It is the
    same check as ``chain_stream_32x256`` with the full depth, kept behind

        HILBERT_LOG_SLOW=1 make -C sim/hilbert_log

    so the default regression stays under a minute. The 16-bank wrap is periodic
    with period 16, which 32 rows already covers; the full frame is the
    end-to-end record, not new geometry.
    """
    await _run_full_frame_test(dut, 256, 768)
