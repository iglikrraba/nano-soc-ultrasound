"""Guard the project docs against the drift that already happened once.

README.md spent most of the project claiming "Phase 0 ... there is no RTL beyond
the simulation smoke test" while the fabric was already bit-exact on live
silicon.  That is the failure this test prevents: it does not try to prove the
docs are *complete* (a human job), only that the two cheap invariants still hold.

* README's Status section points at ``docs/PROJECT_STATE.md`` and does not
  resurrect the known-stale Phase 0 claims.
* ``PROJECT_STATE.md`` stays inside the line budget AGENTS.md sets (~40 lines)
  and still carries an ``Updated:`` stamp.
* Every ADR has a status line drawn from the accepted vocabulary.

All checks are textual and deterministic; no board, no dataset, no network.
"""

from __future__ import annotations

import re
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parents[2]
README = REPO / "README.md"
PROJECT_STATE = REPO / "docs" / "PROJECT_STATE.md"
ADR_DIR = REPO / "docs" / "adr"

#: Phrases that were true at some point and are now a lie.  Add to this list
#: whenever a status claim goes stale, so the regression cannot come back.
STALE_PHRASES = (
    "no RTL beyond",
    "no Quartus project",
    "no HPS boot flow",
    "Phase 0. The toolchain",
)


def _read(path: Path) -> str:
    assert path.is_file(), f"missing {path.relative_to(REPO)}"
    return path.read_text(encoding="utf-8")


def _section(text: str, heading: str) -> str:
    """Return the body of a level-2 markdown section (up to the next ``## ``)."""
    match = re.search(
        rf"^##\s+{re.escape(heading)}\s*$(.*?)(?=^##\s+|\Z)",
        text,
        re.MULTILINE | re.DOTALL,
    )
    assert match, f"README.md has no '## {heading}' section"
    return match.group(1)


def test_readme_status_is_current() -> None:
    status = _section(_read(README), "Status")
    lowered = status.lower()
    for phrase in STALE_PHRASES:
        assert phrase.lower() not in lowered, (
            f"README Status still claims {phrase!r}; update it against "
            "docs/PROJECT_STATE.md"
        )
    assert "docs/project_state.md" in lowered, (
        "README Status must name docs/PROJECT_STATE.md as the authority"
    )


def test_project_state_stays_inside_its_budget() -> None:
    text = _read(PROJECT_STATE)
    lines = text.count("\n") + (not text.endswith("\n"))
    # AGENTS.md says "~40 lines"; 45 leaves room for one new block without
    # letting the file become a second architecture document.
    assert lines <= 45, (
        f"docs/PROJECT_STATE.md is {lines} lines; keep it under ~40 "
        "(details belong in ADRs)"
    )
    assert re.search(r"^\*\*Updated:\*\*\s+\d{4}-\d{2}-\d{2}", text, re.MULTILINE), (
        "docs/PROJECT_STATE.md needs a '**Updated:** YYYY-MM-DD' stamp"
    )


def test_agents_dsp_invariant_has_the_measured_breakdown() -> None:
    """The 79-DSP claim must be the fit proof, not block arithmetic."""
    agents = _read(REPO / "AGENTS.md")
    section = agents[agents.index("RF DAS is 16 parallel lanes"):
                     agents.index("RF ring is 128 M10K")]
    for part in ("`64` lane", "`2` row", "`2` steer", "`8` Hilbert",
                 "`1` envelope", "`2` `cpcw_sequencer",
                 "= **79 of 84 DSP blocks**"):
        assert part in section, (part, section)
    assert re.search(r"nano_soc_us\.fit\.rpt:\d+-\d+", section), (
        "AGENTS.md must cite the fit report lines that hold the DSP proof"
    )
    assert "12,019 ALMs" in section and "103.69 MHz" in section


def test_datapath_and_quartus_readme_carry_the_current_fit() -> None:
    """The cited fit.summary/.sta.summary hold the merged A1-A5 build, so the
    tables must quote 12,019 ALM / Fmax 103.69 MHz, not the pre-merge Path A
    numbers (11,897 ALM / 103.56 MHz)."""
    datapath = _read(REPO / "docs" / "architecture" / "cpcw-datapath.md")
    assert "79 of 84" in datapath
    assert "12,019" in datapath and "103.69 MHz" in datapath
    assert "+0.356" in datapath
    assert "fit.rpt:8232-8332" in datapath

    quartus = _read(REPO / "quartus" / "README.md")
    assert "79 of 84" in quartus
    assert "12,019" in quartus and "103.69 MHz" in quartus
    assert "+0.356" in quartus


def test_readme_status_uses_the_current_fit_numbers() -> None:
    status = _section(_read(README), "Status")
    assert "12,019" in status and "79-84 DSP" in status
    assert "WNS +0.356 ns" in status
    assert "11,926" not in status


def test_readme_status_does_not_reopen_a_signed_off_gate() -> None:
    """A1-A5 and the ADR-0004 arm gate were signed off live on 2026-12-13, so
    'remaining work: deploy core1.bin / sign off the arm gate' is a lie."""
    status = _section(_read(README), "Status").lower()
    assert "remaining work" not in status
    assert "a1–a5 signed off in silicon" in status
    assert "0x2d817b93" in status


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
        "the A1-A5 .rbf is 2,001,200 B, sha256 85e3e97f…")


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
    """The line range AGENTS.md pins for the DSP proof in the fit report.

    The range moves whenever the fitter is re-run, so AGENTS.md is the single
    source of truth and this test proves the citation still points at the
    table rather than keeping a second copy of a number that rots.
    """
    match = re.search(r"nano_soc_us\.fit\.rpt:(\d+)-(\d+)",
                      _read(REPO / "AGENTS.md"))
    assert match, "AGENTS.md must cite nano_soc_us.fit.rpt:LINE-LINE"
    lo, hi = int(match.group(1)), int(match.group(2))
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
