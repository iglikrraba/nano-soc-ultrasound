"""cocotb tests for ``rtl/dsp/sqrt_pipe.vhd``.

Five tests, in the order a failure should be read:

1. latency is ``ROOT_BITS + 1`` and a directed edge table is exact;
2. all 4,366 ``isqrt.npz`` vectors, one per clock, through both
   ``ROUND_TO_NEAREST`` settings: 0 LSB mismatch at ``y_floor`` and at ``y``;
3. the same vectors with ``valid_in`` bubbles: same order, same numbers, and
   the output valid stream is the input stream delayed by exactly ``LAG``;
4. a random valid pattern across a synchronous reset, against a
   cycle-accurate Python model — a bubble or a reset cannot shift the stream;
5. the 37 -> 18 envelope instance over ``I² + Q² <= 2³⁵``, rounded, against
   ``math.isqrt``, back-to-back and with bubbles.

The oracle is ``math.isqrt`` (CPython, independent of ``host/ref_fixed.py``);
the vector file is the contract the fabric is judged against, and is also
re-derived here so a stale file cannot pass silently. Every drain loop is
bounded by the pipeline depth, so a broken ``valid_out`` fails instead of
hanging.

Vector lookup order: ``$ISQRT_VECTORS``, then ``sim/sqrt_pipe/vectors``
(written by the Makefile), then ``host/out/vectors`` (the shared generator
output).
"""

from __future__ import annotations

import math
import os
import random
from pathlib import Path

import cocotb
import numpy as np
from cocotb.clock import Clock
from cocotb.triggers import RisingEdge, Timer

CLK_PERIOD_NS = 10                  # 100 MHz fabric clock

DAS_RADICAND_BITS = 33              # dx² + z² in UQ20.12
DAS_ROOT_BITS = 17                  # Q10.6 samples
DAS_LATENCY = DAS_ROOT_BITS + 1     # 17 recurrence stages + the rounding register
DAS_LAG = DAS_LATENCY - 1           # input cycle -> output cycle

ENV_RADICAND_BITS = 37              # I² + Q²
ENV_ROOT_BITS = 18                  # ENV_SQRT_STAGES in host/ref_fixed.py
ENV_LATENCY = ENV_ROOT_BITS + 1
ENV_LAG = ENV_LATENCY - 1
# |I|,|Q| <= 2¹⁷ (the 18-bit signed env_pre port) gives I² + Q² <= 2³⁵, and
# round(sqrt(2³⁵)) = 185,364 < 2¹⁸, so 18 stages cover the envelope exactly.
ENV_MAX_RADICAND = 1 << 35

EXPECTED_VECTORS = 4366


# --------------------------------------------------------------------- oracle
def floor_and_round(x: int) -> tuple[int, int]:
    """``(floor(sqrt(x)), nearest(sqrt(x)))`` — the module's two outputs."""
    r = math.isqrt(x)
    return r, r + int(x - r * r > r)


def round_only(x: int) -> int:
    return floor_and_round(x)[1]


# -------------------------------------------------------------------- vectors
def vector_file() -> Path:
    override = os.environ.get("ISQRT_VECTORS")
    if override:
        path = Path(override)
        assert path.is_file(), f"ISQRT_VECTORS={path} does not exist"
        return path
    here = Path(__file__).resolve().parent
    for candidate in (here / "vectors" / "isqrt.npz",
                      here.parents[1] / "host" / "out" / "vectors" / "isqrt.npz"):
        if candidate.is_file():
            return candidate
    raise AssertionError(
        f"isqrt vectors not found; run `make -C {here}` (regenerates "
        "sim/sqrt_pipe/vectors) or set ISQRT_VECTORS")


def load_vectors() -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """The committed contract, re-derived against ``math.isqrt``."""
    with np.load(vector_file()) as z:
        xs = z["x"].astype(np.int64)
        want_floor = z["y_floor"].astype(np.int64)
        want_round = z["y"].astype(np.int64)
    assert xs.size == EXPECTED_VECTORS, f"expected {EXPECTED_VECTORS}, got {xs.size}"
    floor = np.fromiter((math.isqrt(int(v)) for v in xs), np.int64, xs.size)
    near = floor + ((xs - floor * floor) > floor)
    if not np.array_equal(floor, want_floor):
        i = int(np.nonzero(floor != want_floor)[0][0])
        raise AssertionError(
            f"isqrt.npz y_floor disagrees with math.isqrt at {i}: "
            f"x={int(xs[i])} file {int(want_floor[i])} oracle {int(floor[i])}")
    if not np.array_equal(near, want_round):
        i = int(np.nonzero(near != want_round)[0][0])
        raise AssertionError(
            f"isqrt.npz y disagrees with math.isqrt at {i}: "
            f"x={int(xs[i])} file {int(want_round[i])} oracle {int(near[i])}")
    return xs, want_floor, want_round


# -------------------------------------------------------------------- stimulus
async def start(dut) -> None:
    cocotb.start_soon(Clock(dut.clk, CLK_PERIOD_NS, unit="ns").start())
    dut.rst_n.value = 0
    dut.das_valid_in.value = 0
    dut.das_x.value = 0
    dut.env_valid_in.value = 0
    dut.env_x.value = 0
    for _ in range(3):
        await RisingEdge(dut.clk)
    dut.rst_n.value = 1
    await RisingEdge(dut.clk)
    await Timer(1, unit="ns")


async def cycle(dut) -> None:
    await RisingEdge(dut.clk)
    await Timer(1, unit="ns")            # let the registers settle after the edge


def sample_das(dut) -> tuple[int, int, int, int, int, int]:
    """``(valid, floor, y, trunc_valid, trunc_floor, trunc_y)`` for one cycle."""
    return (int(dut.das_valid_out.value),
            int(dut.das_y_floor.value),
            int(dut.das_y.value),
            int(dut.trunc_valid_out.value),
            int(dut.trunc_y_floor.value),
            int(dut.trunc_y.value))


def sample_env(dut) -> tuple[int, int, int]:
    return (int(dut.env_valid_out.value),
            int(dut.env_y_floor.value),
            int(dut.env_y.value))


async def drive_das(dut, values, valids) -> list[tuple[int, int, int, int, int, int]]:
    """Drive the shared DAS stream, sampling both generic instances every clock."""
    assert len(values) == len(valids)
    samples = []
    for x, v in zip(values, valids):
        dut.das_valid_in.value = int(v)
        dut.das_x.value = int(x)
        await cycle(dut)
        samples.append(sample_das(dut))
    dut.das_valid_in.value = 0
    for _ in range(DAS_LATENCY):
        await cycle(dut)
        samples.append(sample_das(dut))
    return samples


async def drive_env(dut, values, valids) -> list[tuple[int, int, int]]:
    assert len(values) == len(valids)
    samples = []
    for x, v in zip(values, valids):
        dut.env_valid_in.value = int(v)
        dut.env_x.value = int(x)
        await cycle(dut)
        samples.append(sample_env(dut))
    dut.env_valid_in.value = 0
    for _ in range(ENV_LATENCY):
        await cycle(dut)
        samples.append(sample_env(dut))
    return samples


def split_das(samples):
    """Per-cycle cross-checks, then the two output streams in order."""
    round_out: list[tuple[int, int]] = []
    trunc_out: list[tuple[int, int]] = []
    for t, (valid, floor, near, tvalid, tfloor, tnear) in enumerate(samples):
        assert valid == tvalid, f"cycle {t}: DAS/trunc valid_out differ"
        if valid:
            assert tfloor == floor, (
                f"cycle {t}: truncating y_floor {tfloor} != rounded y_floor {floor}")
            assert tnear == tfloor, (
                f"cycle {t}: ROUND_TO_NEAREST=false y {tnear} != y_floor {tfloor}")
            round_out.append((floor, near))
            trunc_out.append((tfloor, tnear))
    return round_out, trunc_out


def first_mismatch(got, want_floor, want_round) -> None:
    """Raise with the first wrong vector, or return if all 0-LSB."""
    assert len(got) == len(want_floor), f"{len(got)} results for {len(want_floor)} inputs"
    for i, (floor, near) in enumerate(got):
        if floor != int(want_floor[i]) or near != int(want_round[i]):
            raise AssertionError(
                f"vector {i}: got floor={floor} y={near}, "
                f"want floor={int(want_floor[i])} y={int(want_round[i])}")


# ----------------------------------------------------------------------- tests
@cocotb.test()
async def latency_and_directed_edges(dut) -> None:
    """The result appears after exactly ROOT_BITS + 1 clocks, and edges are exact."""
    await start(dut)

    # A single input: valid_out must stay low for LATENCY-1 cycles, then rise.
    x = 123456789
    dut.das_valid_in.value = 1
    dut.das_x.value = x
    for k in range(1, DAS_LATENCY):
        await cycle(dut)
        assert int(dut.das_valid_out.value) == 0, f"valid_out asserted after {k} cycles"
        assert int(dut.trunc_valid_out.value) == 0
        assert int(dut.env_valid_out.value) == 0, "undriven envelope instance is valid"
    await cycle(dut)
    assert int(dut.das_valid_out.value) == 1, "valid_out missing at the stated latency"
    assert int(dut.trunc_valid_out.value) == 1
    assert int(dut.das_y_floor.value) == math.isqrt(x)
    assert int(dut.das_y.value) == round_only(x)
    assert int(dut.trunc_y_floor.value) == math.isqrt(x)
    assert int(dut.trunc_y.value) == math.isqrt(x)

    # Drain the single vector, then a directed edge table on a clean stream.
    dut.das_valid_in.value = 0
    for _ in range(DAS_LATENCY):
        await cycle(dut)

    cases = [0, 1, 2, 3, 4, 8, 9, 15, 16, 17, 24, 25, 35, 36,
             (1 << 33) - 1, (1 << 33) - 2, 1 << 32, (1 << 32) + 1,
             1234567890, 0x1FFFFFFFF]
    samples = await drive_das(dut, cases, [1] * len(cases))
    round_out, trunc_out = split_das(samples)
    want = [floor_and_round(v) for v in cases]
    first_mismatch(round_out, [w[0] for w in want], [w[1] for w in want])
    first_mismatch(trunc_out, [w[0] for w in want], [w[0] for w in want])


@cocotb.test()
async def rounding_saturates_at_the_top_edge(dut) -> None:
    """``x = 2^(2N) - 1`` rounds to ``2^N``: the root must clamp, not wrap to 0.

    floor(sqrt(2^(2N)-1)) = 2^N - 1, so the remainder is larger than the root
    and the nearest integer is 2^N, one bit past the port. Adding 1 to an
    all-ones root wraps to zero. The envelope instance is the one whose port is
    wide enough for this input: 37 bits, so 2^36 - 1 fills the 2*ROOT_BITS
    recurrence field and leaves the contract bit above it zero. (The DAS port
    is 33 bits, one short of 2^34, so its top edge is not reachable.)
    """
    await start(dut)

    env_x = (1 << (2 * ENV_ROOT_BITS)) - 1
    samples = await drive_env(dut, [env_x], [1])
    env_out = [s for s in samples if s[0]]
    assert len(env_out) == 1, f"{len(env_out)} envelope results for one input"
    _, env_floor, env_near = env_out[0]
    assert env_floor == (1 << ENV_ROOT_BITS) - 1, (
        f"envelope floor wrapped: {env_floor}")
    assert env_near == (1 << ENV_ROOT_BITS) - 1, (
        f"envelope rounded root wrapped to {env_near}, want saturation at "
        f"{(1 << ENV_ROOT_BITS) - 1}")


@cocotb.test()
async def all_vectors_back_to_back(dut) -> None:
    """Every exported vector, one per clock, through both rounding modes."""
    xs, want_floor, want_round = load_vectors()
    await start(dut)
    samples = await drive_das(dut, xs, np.ones(xs.size, np.int8))
    round_out, trunc_out = split_das(samples)
    first_mismatch(round_out, want_floor, want_round)
    first_mismatch(trunc_out, want_floor, want_floor)


@cocotb.test()
async def bubbles_keep_the_stream_aligned(dut) -> None:
    """All vectors again with valid_in gaps: same order, same numbers, no shift."""
    xs, want_floor, want_round = load_vectors()
    rng = random.Random(0xB0BB1E)

    valids: list[int] = []
    while len(valids) < xs.size:
        valids.extend([1] * rng.randint(1, 4))
        valids.extend([0] * rng.randint(1, 3))
    valids = valids[:xs.size]
    valids[2000:2040] = [0] * 40                   # one long stall mid-frame

    # Garbage on the idle cycles: an invalid input must not leak into the stream.
    driven = [int(xs[i]) if valids[i] else rng.randrange(1 << DAS_RADICAND_BITS)
              for i in range(xs.size)]

    await start(dut)
    samples = await drive_das(dut, driven, valids)
    round_out, trunc_out = split_das(samples)

    in_cycles = [t for t, v in enumerate(valids) if v]
    out_cycles = [t for t, s in enumerate(samples) if s[0]]
    assert out_cycles == [t + DAS_LAG for t in in_cycles], (
        "valid_out is not valid_in delayed by ROOT_BITS clocks")

    keep_floor = want_floor[np.asarray(in_cycles, np.int64)]
    keep_round = want_round[np.asarray(in_cycles, np.int64)]
    first_mismatch(round_out, keep_floor, keep_round)
    first_mismatch(trunc_out, keep_floor, keep_floor)


@cocotb.test()
async def bubbles_and_reset_do_not_corrupt_the_stream(dut) -> None:
    """Random valid pattern with a mid-stream synchronous reset, vs a model."""
    rng = random.Random(0x5EED)
    await start(dut)

    reset_at, reset_len = 120, 2            # rst_n low for cycles 120 and 121
    hist: list[tuple[int, int]] = []
    resets: list[int] = []
    for t in range(400):
        rst = 0 if reset_at <= t < reset_at + reset_len else 1
        valid = 1 if (t < 30 or rng.random() < 0.55) else 0
        if not rst:
            valid = 0
        x = rng.randrange(0, 1 << DAS_RADICAND_BITS)

        dut.rst_n.value = rst
        dut.das_valid_in.value = valid
        dut.das_x.value = x
        hist.append((valid, x))
        if not rst:
            resets.append(t)
        await cycle(dut)

        if t >= DAS_LAG:
            src = t - DAS_LAG
            src_valid, src_x = hist[src]
            # An input sampled at cycle s is discarded by a reset at cycle r with
            # s < r <= s + LAG: the whole pipe is cleared at that edge.
            killed = any(src < r <= src + DAS_LAG for r in resets)
            want = bool(src_valid) and not killed
            assert int(dut.das_valid_out.value) == int(want), (
                f"cycle {t}: valid_out {int(dut.das_valid_out.value)}, model {int(want)}")
            assert int(dut.trunc_valid_out.value) == int(want), f"cycle {t}: trunc valid"
            if want:
                floor, near = floor_and_round(src_x)
                assert int(dut.das_y_floor.value) == floor, f"cycle {t}: y_floor"
                assert int(dut.das_y.value) == near, f"cycle {t}: y"
                assert int(dut.trunc_y_floor.value) == floor, f"cycle {t}: trunc y_floor"
                assert int(dut.trunc_y.value) == floor, f"cycle {t}: trunc y"
        if t == reset_at + 1:
            assert int(dut.das_valid_out.value) == 0
            assert int(dut.das_y.value) == 0 and int(dut.das_y_floor.value) == 0, (
                "synchronous reset did not clear the result registers")
            assert int(dut.trunc_y.value) == 0 and int(dut.trunc_y_floor.value) == 0


@cocotb.test()
async def envelope_37_to_18_matches_isqrt(dut) -> None:
    """The 37-bit / 18-bit envelope instance over its real radicand range."""
    rng = random.Random(0xE7)
    edges = [0, 1, 2, 3, 4, 8, 9, 15, 16, 17, 24, 25, 35, 36,
             1 << 34, (1 << 34) + 1, (1 << 34) - 1,
             ENV_MAX_RADICAND - 1, ENV_MAX_RADICAND]
    squares = [k * k for k in (1, 2, 3, 4, 5, 255, 256, 257, 1 << 16,
                               (1 << 17) - 1, 1 << 17, (1 << 18) - 1)]
    ties = [k * k + k for k in (1, 7, 255, 4096, 65535, 131071)]
    random_xs = [rng.randrange(0, ENV_MAX_RADICAND + 1) for _ in range(4096)]
    xs = edges + squares + ties + random_xs

    await start(dut)
    samples = await drive_env(dut, xs, [1] * len(xs))
    out = [(s[1], s[2]) for s in samples if s[0]]
    want = [floor_and_round(v) for v in xs]
    first_mismatch(out, [w[0] for w in want], [w[1] for w in want])

    # Latency check on the envelope instance itself, with bubbles on the way in.
    pattern = [1 if (i % 5) < 3 else 0 for i in range(len(xs))]
    samples = await drive_env(dut, xs, pattern)
    out = [(s[1], s[2]) for s in samples if s[0]]
    in_cycles = [t for t, v in enumerate(pattern) if v]
    out_cycles = [t for t, s in enumerate(samples) if s[0]]
    assert out_cycles == [t + ENV_LAG for t in in_cycles], (
        "envelope valid_out is not valid_in delayed by ROOT_BITS clocks")
    keep = np.asarray(in_cycles, np.int64)
    first_mismatch(out, [want[i][0] for i in keep], [want[i][1] for i in keep])
