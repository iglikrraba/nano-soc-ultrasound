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
