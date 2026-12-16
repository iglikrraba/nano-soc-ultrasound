"""Guard the boot unit against the double-release that killed Core 1 once.

``core1_loader`` already releases CPU1: it zeroes the loader window, copies the
image, stores the GO word and SEVs. ``c1_peek --release`` is a *different*
thing: it re-installs the page-0 trampoline and pulses ``rstmgr.mpumodrst[1]``
to recover a wedged CPU1. Chaining it after ``core1_loader`` on a cold boot
resets the core in the middle of ``core1_main``; when the reset lands inside the
tick handler it leaves PPI 29 acknowledged-but-not-EOId, the GIC never presents
it again, and Core 1 boots, publishes USBF/USTK and never ticks (ADR-0005 A1,
measured on the deployed bitstream: double release = dead tracker every time).

These checks are textual and deterministic. They read the ``us-beamformer.service``
heredoc out of ``boot/mk_rootfs.sh`` -- the single source of truth for both the
image and the on-board installer -- plus ``boot/README.md``, which is the
runbook an operator follows when neither is used.
"""

from __future__ import annotations

import re
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
MK_ROOTFS = REPO / "boot" / "mk_rootfs.sh"
README = REPO / "boot" / "README.md"


def _read(path: Path) -> str:
    assert path.is_file(), f"missing {path.relative_to(REPO)}"
    return path.read_text(encoding="utf-8")


def _service_unit() -> str:
    """The ``us-beamformer.service`` heredoc exactly as ``mk_rootfs.sh`` writes it."""
    text = _read(MK_ROOTFS)
    match = re.search(
        r"cat > \"\$out/us-beamformer\.service\" <<'UNIT'\n(.*?)\nUNIT\n",
        text,
        re.DOTALL,
    )
    assert match, "mk_rootfs.sh has no us-beamformer.service heredoc"
    return match.group(1)


def test_unit_never_chains_c1_peek_release_after_core1_loader() -> None:
    """One release per cold boot: ``core1_loader`` alone, never ``&& c1_peek``."""
    unit = _service_unit()
    for line in unit.splitlines():
        stripped = line.strip()
        if stripped.startswith("#") or not stripped.startswith("Exec"):
            continue
        assert "c1_peek" not in stripped, (
            "us-beamformer.service calls c1_peek; --release is manual "
            f"hung-core recovery only (ADR-0005 A1): {stripped}")
    loaders = [line for line in unit.splitlines()
               if "core1_loader" in line and not line.strip().startswith("#")]
    assert len(loaders) == 1, f"expected one core1_loader call, got {loaders}"
    assert "--release" not in loaders[0]


def test_unit_releases_core1_on_cold_boot_only() -> None:
    """``/run`` is the tmpfs marker, so a ``systemctl restart`` leaves CPU1 alone."""
    unit = _service_unit()
    assert "/run/us-core1.loaded" in unit
    assert "core1_loader /boot/core1.bin" in unit


def test_readme_documents_release_as_manual_recovery_only() -> None:
    """The runbook must not show ``core1_loader`` chained into ``--release``."""
    text = _read(README)
    chain = re.compile(r"core1_loader[^\n]*(?:&&|;)[^\n]*c1_peek[^\n]*--release")
    assert not chain.search(text), (
        "boot/README.md chains c1_peek --release after core1_loader; that "
        "double release wedges the Core 1 tick (ADR-0005 A1)")
    assert "core1_loader" in text, "boot/README.md lost the Core 1 load step"
