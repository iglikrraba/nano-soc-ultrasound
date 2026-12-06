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


@pytest.mark.parametrize("path", sorted(ADR_DIR.glob("[0-9][0-9][0-9][0-9]-*.md")))
def test_adr_has_a_status(path: Path) -> None:
    text = _read(path)
    match = re.search(r"^-\s+\*\*Status:\*\*\s*(.+)$", text, re.MULTILINE)
    assert match, f"{path.name} has no '- **Status:**' line"
    status = match.group(1).strip().lower()
    assert status.split()[0] in {"proposed", "accepted", "superseded", "rejected"}, (
        f"{path.name} has an unrecognised status {match.group(1)!r}"
    )
