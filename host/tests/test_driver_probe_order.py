# SPDX-License-Identifier: GPL-2.0-only
"""Static guard for the platform probe's register-access order.

`us_bf_probe()` must map the CSR window before it touches any CSR register.
The ADR-0004 revision read `US_CSR_FRAME_SEQ` while `bf->csr` was still NULL,
which turned `modprobe` into a wedged task on the board (journal 2026-12-09).
The driver cannot be unit-tested on the host, so this is the cheap check that
the ordering cannot regress unnoticed.
"""

from pathlib import Path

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
