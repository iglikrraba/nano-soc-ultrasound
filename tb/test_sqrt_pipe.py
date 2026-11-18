"""cocotb tests for ``sqrt_pipe``: exact, one result per clock, zero-DSP rounding.

Four tests, in the order a failure should be read:

1. latency is ``ROOT_BITS + 1`` and a directed edge table is exact;
2. all 4,366 ``host/out/vectors/isqrt.npz`` vectors, back-to-back, checking the
   truncating root *before* the rounding stage and the rounded root after it;
3. a random valid/bubble pattern across a synchronous reset, against a Python
   model of the same pipeline (so a bubble cannot shift the stream);
4. the 37-bit / 19-bit instance, which is the envelope ``sqrt`` reuse claim.

The oracle is ``math.isqrt`` (CPython, independent of ``host/ref_fixed.py``);
the vector file is the contract the fabric is judged against. Every drain loop is
bounded by the pipeline depth, so a broken ``valid_out`` fails instead of hanging.
"""

from __future__ import annotations

import math
import random
from pathlib import Path

import cocotb
import numpy as np
from cocotb.clock import Clock
from cocotb.triggers import RisingEdge, Timer

CLK_PERIOD_NS = 10          # 100 MHz fabric clock

RADICAND_BITS = 33          # dx² + z² in UQ20.12
ROOT_BITS = 17              # Q10.6 samples
LATENCY = ROOT_BITS + 1     # 17 recurrence stages + the rounding register, in clocks
# An input driven in cycle t is captured at the next edge and observed in cycle
# t + LAG: the capture edge is the first of the LATENCY registered edges.
LAG = LATENCY - 1

ENV_RADICAND_BITS = 37      # I² + Q²
ENV_ROOT_BITS = 19
ENV_LATENCY = ENV_ROOT_BITS + 1

VECTORS = (Path(__file__).resolve().parents[1]
           / "host" / "out" / "vectors" / "isqrt.npz")


def rounded(x: int) -> tuple[int, int]:
    """``(floor(sqrt(x)), nearest(sqrt(x)))`` — the module's two outputs."""
    floor = math.isqrt(x)
    return floor, floor + int(x - floor * floor > floor)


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
    await Timer(1, unit="ns")      # let the registers settle after the edge


async def stream(dut, values, *, width: int, which: str = "das",
                 latency: int = LATENCY) -> list[tuple[int, int]]:
    """Drive ``values`` one per clock through one instance and collect its results.

    ``which`` selects the harness instance (``das`` or ``env``). The drain is
    bounded by ``latency`` cycles: at most ``latency - 1`` results can still be in
    flight, so a missing ``valid_out`` is an assertion failure, not a hang.
    """
    valid_in = getattr(dut, f"{which}_valid_in")
    x_in = getattr(dut, f"{which}_x")
    valid_out = getattr(dut, f"{which}_valid_out")
    y_floor = getattr(dut, f"{which}_y_floor")
    y = getattr(dut, f"{which}_y")
    assert width == len(x_in.value), f"{which}_x is {len(x_in.value)} bits, not {width}"

    got: list[tuple[int, int]] = []

    def take() -> None:
        got.append((int(y_floor.value), int(y.value)))

    for v in values:
        valid_in.value = 1
        x_in.value = int(v)
        await cycle(dut)
        if int(valid_out.value):
            take()
    valid_in.value = 0
    for _ in range(latency):
        await cycle(dut)
        if int(valid_out.value):
            take()
    return got


@cocotb.test()
async def latency_and_directed_edges(dut) -> None:
    """The result appears after exactly ROOT_BITS + 1 clocks, and edges are exact."""
    await start(dut)

    # First vector: valid_out must stay low for LATENCY-1 cycles, then rise.
    x = 123456789
    dut.das_valid_in.value = 1
    dut.das_x.value = x
    for k in range(1, LATENCY):
        await cycle(dut)
        assert int(dut.das_valid_out.value) == 0, f"valid_out asserted after {k} cycles"
    await cycle(dut)
    assert int(dut.das_valid_out.value) == 1, "valid_out missing at the stated latency"
    assert int(dut.das_y_floor.value) == math.isqrt(x)
    assert int(dut.das_y.value) == rounded(x)[1]

    # Drain the repeated first vector, then test ties and squares on a clean stream.
    dut.das_valid_in.value = 0
    for _ in range(LATENCY):
        await cycle(dut)

    cases = [0, 1, 2, 3, 4, 8, 9, 15, 16, 17, 24, 25, 35, 36,
             (1 << 33) - 1, (1 << 33) - 2, 1 << 32, (1 << 32) + 1]
    got = await stream(dut, cases, width=RADICAND_BITS)
    assert len(got) == len(cases), f"{len(got)} results for {len(cases)} inputs"
    for v, g in zip(cases, got):
        assert g == rounded(v), f"x={v}: got {g}, want {rounded(v)}"


@cocotb.test()
async def all_4366_vectors_back_to_back(dut) -> None:
    """Every exported vector, one per clock, checked before and after rounding."""
    assert VECTORS.exists(), (
        f"missing {VECTORS}; run: uv run python -m host.ref_fixed --vectors")
    with np.load(VECTORS) as z:
        xs = z["x"]
        assert xs.size == 4366, f"expected 4,366 vectors, got {xs.size}"
        want_floor = z["y_floor"].astype(np.int64)
        want_round = z["y"].astype(np.int64)

    await start(dut)
    got = await stream(dut, xs, width=RADICAND_BITS)
    assert len(got) == int(xs.size), f"{len(got)} results for {xs.size} vectors"
    out = np.asarray(got, np.int64)
    bad = np.nonzero((out[:, 0] != want_floor) | (out[:, 1] != want_round))[0]
    if bad.size:
        i = int(bad[0])
        raise AssertionError(
            f"{bad.size} of {xs.size} vectors wrong; first at index {i}: "
            f"x={int(xs[i])} floor {out[i, 0]}/{want_floor[i]} "
            f"round {out[i, 1]}/{want_round[i]}")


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
        x = rng.randrange(0, 1 << RADICAND_BITS)

        dut.rst_n.value = rst
        dut.das_valid_in.value = valid
        dut.das_x.value = x
        hist.append((valid, x))
        if not rst:
            resets.append(t)
        await cycle(dut)

        if t >= LAG:
            src = t - LAG
            src_valid, src_x = hist[src]
            # An input sampled at cycle s is discarded by a reset at cycle r with
            # s < r <= s + LAG: the whole pipe is cleared at that edge.
            killed = any(src < r <= src + LAG for r in resets)
            want = bool(src_valid) and not killed
            got = int(dut.das_valid_out.value)
            assert got == int(want), f"cycle {t}: valid_out {got}, model {int(want)}"
            if want:
                floor, near = rounded(src_x)
                assert int(dut.das_y_floor.value) == floor, f"cycle {t}: y_floor"
                assert int(dut.das_y.value) == near, f"cycle {t}: y"
        if t == reset_at + 1:
            assert int(dut.das_valid_out.value) == 0
            assert int(dut.das_y.value) == 0 and int(dut.das_y_floor.value) == 0, (
                "synchronous reset did not clear the result registers")


@cocotb.test()
async def envelope_width_instance_is_generic(dut) -> None:
    """The 37 → 19 instance (the envelope sqrt) works with the same entity."""
    rng = random.Random(0xE7)
    xs = [0, 1, 2, 3, 4, 15, 16, 1 << 36, (1 << 37) - 1, (1 << 37) - 2]
    xs += [rng.randrange(0, 1 << ENV_RADICAND_BITS) for _ in range(512)]

    await start(dut)
    got = await stream(dut, xs, width=ENV_RADICAND_BITS, which="env",
                       latency=ENV_LATENCY)
    assert len(got) == len(xs), f"{len(got)} results for {len(xs)} inputs"
    for v, g in zip(xs, got):
        assert g == rounded(v), f"x={v}: got {g}, want {rounded(v)}"
    # sqrt(2**37 - 1) = 370,727.99...: a 19-bit port holding an 18.5-bit result.
    assert got[xs.index((1 << 37) - 1)] == (370727, 370728)
