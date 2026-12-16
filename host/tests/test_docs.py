"""Repository documentation and hygiene guards.

These checks are textual and deterministic: no board, no dataset, no network.
They enforce the current engineering facts (fit numbers, Core 1 image identity,
locked pacing, gallery images) and keep retired tooling or planning labels out
of the human-facing documentation.
"""

from __future__ import annotations

import re
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parents[2]
README = REPO / "README.md"
CONTRIBUTING = REPO / "CONTRIBUTING.md"
CHANGELOG = REPO / "docs" / "CHANGELOG.md"
BENCH_LOG = REPO / "docs" / "BENCH_LOG.md"
ADR_DIR = REPO / "docs" / "adr"
DATAPATH = REPO / "docs" / "architecture" / "cpcw-datapath.md"
QUARTUS_README = REPO / "quartus" / "README.md"
IMAGES = REPO / "docs" / "images"

GALLERY = (
    "carotid_bmode_live.png",
    "fpga_vs_ref_parity.png",
    "compounding_npw1_vs_npw5.png",
    "carotid_lumen_tracking.png",
)

#: Retired tooling names and internal planning labels that must not return to
#: the human-facing documentation. Frozen RTL/sim comments and the vendor
#: datasheet corpus are out of scope.
FORBIDDEN_PHRASES = (
    "opencode",
    "agents.md",
    "injected into every session",
    "deciders: project owner + agent",
    "phase 0",
    "phase 1",
    "phase 2",
    "phase 3",
    "phase 4",
    "track 1",
    "milestone a",
    "milestone b",
    "milestone c",
    "milestone d",
    "path a",
    "/tmp/opencode",
    "prove the bug",
    "docs/journal",
    "docs/plans",
    "docs/reviews",
    "project_state.md",
)


def _read(path: Path) -> str:
    assert path.is_file(), f"missing {path.relative_to(REPO)}"
    return path.read_text(encoding="utf-8")


def _doc_files() -> list[Path]:
    files = [
        README,
        CONTRIBUTING,
        CHANGELOG,
        BENCH_LOG,
        REPO / "boot" / "README.md",
        REPO / "host" / "README.md",
        QUARTUS_README,
        REPO / "sw" / "README.md",
        REPO / "sw" / "core1" / "README.md",
        REPO / "docs" / "datasheets" / "README.md",
    ]
    files += sorted(ADR_DIR.glob("*.md"))
    files += sorted((REPO / "docs" / "architecture").glob("*.md"))
    files += sorted((REPO / "docs" / "board").glob("*.md"))
    return files


def test_required_docs_exist() -> None:
    for path in (CONTRIBUTING, CHANGELOG, BENCH_LOG, IMAGES):
        assert path.exists(), f"missing {path.relative_to(REPO)}"


def test_retired_tooling_files_are_gone() -> None:
    for rel in ("AGENTS.md", "opencode.jsonc", "docs/PROJECT_STATE.md"):
        assert not (REPO / rel).exists(), f"{rel} should have been removed"
    ignore = _read(REPO / ".gitignore")
    assert ".opencode" not in ignore
    assert "session-*.md" not in ignore


def test_docs_carry_no_retired_tooling_or_planning_labels() -> None:
    for path in _doc_files():
        text = _read(path).lower()
        for phrase in FORBIDDEN_PHRASES:
            if phrase == "path a":
                hit = re.search(r"\bpath a\b", text)
            else:
                hit = phrase in text
            assert not hit, (
                f"{path.relative_to(REPO)} contains retired label {phrase!r}")


def test_readme_references_gallery_images() -> None:
    readme = _read(README)
    for name in GALLERY:
        assert f"docs/images/{name}" in readme, f"README.md does not embed {name}"
        path = IMAGES / name
        assert path.is_file(), f"missing {path.relative_to(REPO)}"
        size = path.stat().st_size
        assert 64 * 1024 <= size <= 700 * 1024, (
            f"{name} is {size} bytes; keep gallery PNGs lightweight")


def test_readme_reports_current_results_and_architecture() -> None:
    readme = _read(README)
    for needle in (
        "12,019", "79/84", "+0.356", "103.69 MHz",
        "0 LSB", "Pearson 1.000000", "55.56 / 18.52 / 10.53",
        "1.26\u20131.32 ms",
        "US_IOCTL_ARM", "BVALID", "```mermaid",
    ):
        assert needle in readme, f"README.md is missing {needle!r}"


def test_license_matches_gpl2_only_spdx_headers() -> None:
    license_text = _read(REPO / "LICENSE")
    assert "GNU GENERAL PUBLIC LICENSE" in license_text
    assert "Version 2, June 1991" in license_text
    assert "GPL-2.0-only" in _read(README)


def test_datapath_and_quartus_readme_carry_the_current_fit() -> None:
    datapath = _read(DATAPATH)
    assert "79 of 84" in datapath
    assert "12,019" in datapath and "103.69 MHz" in datapath
    assert "+0.356" in datapath
    assert "fit.rpt:8232-8332" in datapath

    quartus = _read(QUARTUS_README)
    assert "79 of 84" in quartus
    assert "12,019" in quartus and "103.69 MHz" in quartus
    assert "+0.356" in quartus


def test_boot_readme_core1_crc_is_the_deployed_image() -> None:
    boot = _read(REPO / "boot" / "README.md")
    assert "0x2d817b93" in boot
    assert "0x7e617996" not in boot, (
        "boot/README.md still names the pre-A1-A5 Core 1 image crc; the "
        "deployed/signed-off image is 0x2d817b93")
    assert "1f978504" in boot, "c1_peek fingerprint must follow core1.bin"
    assert "arm_gate_signoff_audit.json" in boot, (
        "the sign-off writes host/out/arm_gate_signoff_audit.json")
    assert "2,001,200" in boot and "85e3e97f" in boot, (
        "the A1-A5 .rbf is 2,001,200 B, sha256 85e3e97f...")


def test_boot_readme_does_not_call_the_arm_gate_signoff_open() -> None:
    boot = _read(REPO / "boot" / "README.md")
    assert "release gate that is still open" not in boot


def test_host_readme_paces_at_the_locked_slot() -> None:
    text = _read(REPO / "host" / "README.md")
    assert "55.56 / 18.52 / 10.53" in text, (
        "host/README.md must state the locked 18/18/19 ms angle slot")
    assert "63.6/21.2/12.7" not in text, (
        "the sign-off no longer scores against the DAS compute floor")


def test_adr_0004_records_the_default_arm_gate() -> None:
    adr = _read(ADR_DIR / "0004-core0-arm-gate.md")
    assert "arm_gate=1" in adr
    assert "2026-12-10" in adr
    assert "defaults to **1**" in adr


def test_boot_docs_name_the_real_c1_peek_builder() -> None:
    boot = _read(REPO / "boot" / "README.md")
    assert "build_boot_stack.sh c1_peek" in boot
    assert "rmmod" in boot


def test_log_ref_zero_means_auto_not_a_constant() -> None:
    proto = _read(REPO / "sw" / "include" / "us_display_proto.h")
    uapi = _read(REPO / "sw" / "include" / "us_beamformer_uapi.h")
    assert "auto-track" in proto
    assert "automatic FRAME_PEAK_ENV" in uapi


FIT = REPO / "quartus" / "output_files" / "nano_soc_us.fit.rpt"


def _dsp_proof_lines() -> tuple[int, int]:
    """The fit-report line range cited by the datapath document.

    The range moves whenever the fitter is re-run, so the datapath document is
    the single source of truth and this test proves the citation still points
    at the DSP-by-entity table rather than keeping a second copy of a number
    that rots.
    """
    ranges = set(re.findall(r"nano_soc_us\.fit\.rpt:(\d+)-(\d+)", _read(DATAPATH)))
    assert len(ranges) == 1, f"expected one fit.rpt line range, found {ranges}"
    lo, hi = (int(v) for v in ranges.pop())
    assert lo < hi, (lo, hi)
    return lo, hi


@pytest.mark.skipif(not FIT.is_file(), reason="Quartus fit report not present")
def test_cited_fit_report_lines_are_the_79_dsp_proof() -> None:
    lines = FIT.read_text(encoding="utf-8", errors="replace").splitlines()
    lo, hi = _dsp_proof_lines()
    blob = "\n".join(lines[lo - 1:hi])
    assert re.search(r"Total number of DSP blocks\s*;\s*79\b", blob)
    for entity in ("cpcw_sequencer:u_seq|Mult0~mac",
                   "cpcw_sequencer:u_seq|Mult1~8",
                   "tx_steer:u_steer", "hilbert_fir:u_fir",
                   "envelope:u_env", "das_array:u_array|Mult0~8"):
        assert entity in blob, entity


@pytest.mark.parametrize("path", sorted(ADR_DIR.glob("[0-9][0-9][0-9][0-9]-*.md")))
def test_adr_has_a_status(path: Path) -> None:
    text = _read(path)
    match = re.search(r"^-\s+\*\*Status:\*\*\s*(.+)$", text, re.MULTILINE)
    assert match, f"{path.name} has no '- **Status:**' line"
    status = match.group(1).strip().lower()
    assert status.split()[0] in {"proposed", "accepted", "superseded", "rejected"}, (
        f"{path.name} has an unrecognised status {match.group(1)!r}"
    )
