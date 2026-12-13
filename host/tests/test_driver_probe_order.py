# SPDX-License-Identifier: GPL-2.0-only
"""Static guard for the platform probe's register-access order.

`us_bf_probe()` must map the CSR window before it touches any CSR register.
The ADR-0004 revision read `US_CSR_FRAME_SEQ` while `bf->csr` was still NULL,
which turned `modprobe` into a wedged task on the board (journal 2026-12-09).
The driver cannot be unit-tested on the host, so this is the cheap check that
the ordering cannot regress unnoticed.
"""

import re
from pathlib import Path

import pytest

DRIVER = Path(__file__).resolve().parents[2] / "sw/hps/driver/us_beamformer.c"


def _probe_body() -> str:
    src = DRIVER.read_text()
    start = src.index("static int us_bf_probe(")
    end = src.index("\nstatic ", start + 1)
    return src[start:end]


def test_probe_maps_csr_before_first_register_access():
    body = _probe_body()
    map_at = body.index("bf->csr =")

    first_access = min(
        pos for pos in (body.find("us_bf_rd("), body.find("us_bf_wr(")) if pos >= 0
    )

    assert map_at < first_access, (
        "us_bf_probe() touches a CSR register before bf->csr is mapped; "
        "the first access is at byte %d, the mapping at %d"
        % (first_access, map_at)
    )


def test_arm_path_uses_shared_decision_helper():
    """The torn-bank rules live in one testable helper.

    The regression this guards: comparing ``last_arm_seq`` with the fabric's
    ``seq`` made a later ingest frame with the same bank parity look like a
    retry, so it returned 0 while the fabric was still reading that bank.
    """
    src = DRIVER.read_text()
    assert '#include "us_arm_decision.h"' in src

    start = src.index("case US_IOCTL_ARM:")
    end = src.index("case US_IOCTL_START:", start)
    body = src[start:end]

    assert "us_arm_decide(" in body
    assert "(bf->last_arm_seq & 0xFFFFu) == (seq & 0xFFFFu)" not in body
    assert "(bf->last_arm_seq & 0xFFFFu) == seq" not in body


def test_stop_and_start_wait_for_idle_outside_the_spinlock():
    """STOP leaves the in-flight frame running; START's pulse needs IDLE.

    A bounded wait outside bf->lock is the only place the FRAME_DONE IRQ can
    run and wake the ioctl. Spinning under spin_lock_irqsave would deadlock.
    """
    src = DRIVER.read_text()

    helper_at = src.index("static int us_bf_wait_idle(")
    helper_end = src.index("\nstatic ", helper_at + 1)
    helper = src[helper_at:helper_end]
    assert "US_STATUS_IDLE" in helper
    assert "wait_event_interruptible_timeout(" in helper
    assert "US_IDLE_TIMEOUT_MS" in helper
    assert "spin_lock" not in helper

    start = src.index("case US_IOCTL_START:")
    end = src.index("default:", start)
    body = src[start:end]

    start_wait = body.index("us_bf_wait_idle(")
    stop_wait = body.index("us_bf_wait_idle(", start_wait + 1)
    first_lock = body.index("spin_lock_irqsave")
    first_unlock = body.index("spin_unlock_irqrestore")

    assert start_wait < first_lock, "START must wait before taking bf->lock"
    assert stop_wait > first_unlock, "STOP must wait after releasing bf->lock"


def test_wait_frame_uses_the_locked_cached_sequence():
    """WAIT_FRAME cannot race the free-running CSR against its snapshot.

    Reading US_CSR_FRAME_SEQ in the wait condition and bf->frame afterwards
    can miss the very completion the caller waited for (and a STOP cannot
    end the sleep). The condition must read the cached descriptor under
    bf->lock and include bf->stopping.
    """
    src = DRIVER.read_text()

    helper_at = src.index("static bool us_bf_frame_moved(")
    helper_end = src.index("\nstatic ", helper_at + 1)
    helper = src[helper_at:helper_end]
    assert "bf->frame.frame_seq" in helper
    assert "bf->stopping" in helper
    assert "spin_lock_irqsave(&bf->lock" in helper

    start = src.index("case US_IOCTL_WAIT_FRAME:")
    end = src.index("case US_IOCTL_SET_DROPS:", start)
    body = src[start:end]
    assert "us_bf_frame_moved(bf, want.frame_seq)" in body
    assert "us_bf_rd(bf, US_CSR_FRAME_SEQ) != want.frame_seq" not in body


def test_single_open_and_release_drains_before_returning():
    """A second opener must not share the engine, and release must idle it."""
    src = DRIVER.read_text()

    start = src.index("static int us_bf_open(")
    end = src.index("\nstatic ", start + 1)
    body = src[start:end]
    assert "test_and_set_bit" in body
    assert "-EBUSY" in body

    start = src.index("static int us_bf_release(")
    end = src.index("\nstatic ", start + 1)
    body = src[start:end]
    assert "us_bf_wait_idle(bf)" in body
    assert "stopping = false" in body
    assert "clear_bit" in body
    assert "log_ref_override = false" in body


def test_n_pw_is_written_and_read_under_the_spinlock():
    src = DRIVER.read_text()

    assert "static u32 us_bf_get_n_pw(" in src
    assert "static void us_bf_set_n_pw(" in src
    assert "bf->n_pw = val" not in src
    assert "info.n_pw = bf->n_pw" not in src
    assert "sysfs_emit(buf, \"%u\\n\", bf->n_pw)" not in src

    start = src.index("case US_IOCTL_SET_NPW:")
    end = src.index("case US_IOCTL_SET_ANGLES:", start)
    assert "us_bf_set_n_pw(bf, val)" in src[start:end]


def test_explicit_log_reference_survives_every_arm():
    """0 means auto-track; non-zero is an override the ARM loop preserves."""
    src = DRIVER.read_text()

    start = src.index("static void us_bf_arm_frame(")
    end = src.index("\nstatic ", start + 1)
    body = src[start:end]
    assert "auto_peak && !bf->log_ref_override" in body

    start = src.index("case US_IOCTL_SET_LOG_REF:")
    end = src.index("case US_IOCTL_ARM:", start)
    body = src[start:end]
    assert "bf->log_ref_override = (val != 0u)" in body


def test_release_clears_arm_state_and_leaves_control_safe():
    """A new open must not inherit a queued ARM or the START token."""
    src = DRIVER.read_text()
    start = src.index("static int us_bf_release(")
    end = src.index("\nstatic ", start + 1)
    body = src[start:end]

    assert "arm_pending = false" in body
    assert "start_retry_armed = false" in body
    assert "have_last_arm = false" in body
    assert "stopping = true" in body
    assert "US_CSR_CONTROL, 0u" in body
    # Core 1 owns bit 0 of IRQ_ENABLE; release must leave the whole register
    # alone rather than mask the tracker's level line.
    assert "US_CSR_IRQ_ENABLE" not in body


# ---------------------------------------------------------------------------
# IRQ_ENABLE is set/clear, not read-modify-write (ADR-0003 A5)
# ---------------------------------------------------------------------------
# Core 1 and Core 0 own different bits of the same register.  With a plain RW
# register the two owners had to read-modify-write, and a read that raced the
# other side's set silently dropped that bit: Core 0's "set bits 1-2" could
# clear Core 1's boot-time bit 0, which kills the tracker's GIC 72 line for the
# rest of the boot.  The fabric now gives each bit a write-1-to-set and a
# write-1-to-clear path; these checks keep both sides from drifting back.

CORE1_MAIN = Path(__file__).resolve().parents[2] / "sw/core1/core1_main.c"
CSR_MAP = Path(__file__).resolve().parents[2] / "sw/include/us_csr_map.h"


def _call_args(src: str, name: str) -> list[str]:
    """Every argument list text of ``name(...)`` in ``src``."""
    out = []
    for match in re.finditer(rf"\b{re.escape(name)}\s*\(", src):
        depth = 1
        i = match.end()
        while depth and i < len(src):
            if src[i] == "(":
                depth += 1
            elif src[i] == ")":
                depth -= 1
            i += 1
        out.append(src[match.end():i - 1])
    return out


def _split_top_level(args: str) -> list[str]:
    """Split a call's argument text on its top-level commas."""
    parts, depth, cur = [], 0, []
    for ch in args:
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append("".join(cur))
    return parts


@pytest.mark.parametrize(
    "path,read_fn,write_fn",
    [
        (DRIVER, "us_bf_rd", "us_bf_wr"),
        (CORE1_MAIN, "us_csr_read", "us_csr_write"),
    ],
)
def test_irq_enable_is_never_read_modify_written(path, read_fn, write_fn):
    src = path.read_text()
    offenders = []
    for args in _call_args(src, write_fn):
        parts = _split_top_level(args)
        if len(parts) < 3 or parts[1].strip() != "US_CSR_IRQ_ENABLE":
            continue
        value = ",".join(parts[2:])
        if re.search(rf"\b{re.escape(read_fn)}\s*\(", value):
            offenders.append(" ".join(value.split()))
    assert not offenders, (
        f"{path.name} writes IRQ_ENABLE from a read of IRQ_ENABLE (a "
        f"read-modify-write, which can lose the other core's bit): "
        f"{offenders}"
    )


def test_irq_enable_uses_the_set_and_clear_paths():
    core1 = CORE1_MAIN.read_text()
    driver = DRIVER.read_text()

    assert (
        "us_csr_irq_enable_set(CORE1_CSR_BASE, US_IRQ_FRAME_DONE_CORE1)" in core1
    ), "Core 1 must set its bit 0 with the W1S helper, not a store of a read"

    assert "US_CSR_IRQ_ENABLE_CLR" in driver, (
        "the driver must clear its bits through the W1C twin"
    )
    for args in _call_args(driver, "us_bf_wr"):
        parts = _split_top_level(args)
        if len(parts) >= 2 and parts[1].strip() == "US_CSR_IRQ_ENABLE":
            value = ",".join(parts[2:])
            assert "~" not in value, (
                "IRQ_ENABLE is write-1-to-set; a masked store is an RMW in "
                "disguise: " + " ".join(value.split())
            )


def test_probe_accepts_the_current_csr_major():
    """The version gate compares majors, so a 2.x fabric probes.

    The minor moved to 1 with the A1-A5 amendment (0x020100). The driver
    refuses a different major because the offsets it compiled against would not
    describe the fabric, but a minor bump is additive by definition and must
    not need a driver rebuild.
    """
    body = _probe_body()
    assert "version >> 16" in body
    assert "US_CSR_VERSION_VALUE >> 16" in body
    assert "version !=" not in body and "version ==" not in body

    match = re.search(r"#define\s+US_CSR_VERSION_VALUE\s+0x([0-9A-Fa-f]+)u",
                      CSR_MAP.read_text())
    assert match, "US_CSR_VERSION_VALUE is not a plain hex #define"
    major = int(match.group(1), 16) >> 16
    assert major == 2, f"fabric version major {major} != 2"


def test_soft_reset_preserves_core1_irq_enable():
    """An emergency reset must not unplug Core 1's frame-done line.

    The drained ``SOFT_RESET`` zeroes the whole mask in fabric (ADR-0003 A5),
    so a driver that re-writes a constant loses whatever Core 1 had armed.
    The driver samples ``IRQ_ENABLE`` *before* the pulse and re-arms it with
    W1S: Core 0's own gates always, Core 1's bit only if Core 1 had it set -
    never an unconditional enable, and never a store that clears Core 1's bit.
    """
    src = DRIVER.read_text()
    start = src.index("static int us_bf_soft_reset(")
    end = src.index("\nstatic ", start + 1)
    body = src[start:end]

    read_at = body.index("us_bf_rd(bf, US_CSR_IRQ_ENABLE)")
    pulse_at = body.index("US_CTRL_SOFT_RESET")
    assert read_at < pulse_at, (
        "us_bf_soft_reset() must sample IRQ_ENABLE before pulsing SOFT_RESET;"
        " the reset zeroes the mask, so a later read has nothing to restore"
    )
    assert re.search(r"saved_en\s*&\s*US_IRQ_FRAME_DONE_CORE1", body), (
        "Core 1's bit must be restored from the saved mask, not forced on: "
        "an unconditional enable overrides a mask Core 1 chose"
    )
    assert "US_IRQ_FRAME_DONE_CORE0" in body

    writes = [
        ",".join(_split_top_level(args)[2:])
        for args in _call_args(body, "us_bf_wr")
        if len(_split_top_level(args)) >= 2
        and _split_top_level(args)[1].strip() == "US_CSR_IRQ_ENABLE"
    ]
    assert writes, "us_bf_soft_reset() no longer re-arms IRQ_ENABLE"
    for value in writes:
        assert "~" not in value, (
            "IRQ_ENABLE is write-1-to-set; a masked store is an RMW in "
            "disguise: " + " ".join(value.split())
        )
