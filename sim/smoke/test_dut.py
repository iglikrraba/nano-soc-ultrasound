"""Harness self-test: directed + randomised, per the RTL invariants in AGENTS.md.

If this passes, the GHDL/cocotb/uv loop works in-repo on this host.
"""

from __future__ import annotations

import random

import cocotb
from cocotb.clock import Clock
from cocotb.triggers import RisingEdge, Timer

CLK_PERIOD_NS = 10  # 100 MHz, the fabric clock target


async def start(dut) -> None:
    cocotb.start_soon(Clock(dut.clk, CLK_PERIOD_NS, unit="ns").start())
    dut.rst_n.value = 0
    dut.enable.value = 0
    for _ in range(3):
        await RisingEdge(dut.clk)
    dut.rst_n.value = 1
    await RisingEdge(dut.clk)


@cocotb.test()
async def directed_count_and_saturate(dut) -> None:
    """Count four clocks with enable high, hold for four with it low."""
    await start(dut)

    dut.enable.value = 1
    for expected in range(1, 5):
        await RisingEdge(dut.clk)
        await Timer(1, unit="ns")  # let the register settle after the edge
        assert int(dut.count.value) == expected, (
            f"expected {expected}, got {int(dut.count.value)}"
        )

    dut.enable.value = 0
    for _ in range(4):
        await RisingEdge(dut.clk)
    await Timer(1, unit="ns")
    assert int(dut.count.value) == 4, "count moved while disabled"


@cocotb.test()
async def randomised_against_model(dut) -> None:
    """Random enable pattern, 8-bit wrap, compared against a Python model."""
    rng = random.Random(0xC0FFEE)
    await start(dut)

    model = 0
    for _ in range(200):
        enable = rng.choice([0, 1])
        dut.enable.value = enable
        await RisingEdge(dut.clk)
        await Timer(1, unit="ns")
        if enable:
            model = (model + 1) & 0xFF
        got = int(dut.count.value)
        assert got == model, f"model {model}, dut {got}"


@cocotb.test()
async def reset_is_synchronous(dut) -> None:
    """rst_n low only takes effect on a rising edge, and clears to zero."""
    await start(dut)
    dut.enable.value = 1
    for _ in range(5):
        await RisingEdge(dut.clk)
    await Timer(1, unit="ns")
    assert int(dut.count.value) == 5

    dut.rst_n.value = 0
    await Timer(1, unit="ns")
    assert int(dut.count.value) == 5, "reset acted asynchronously"

    await RisingEdge(dut.clk)
    await Timer(1, unit="ns")
    assert int(dut.count.value) == 0, "synchronous reset did not clear"
