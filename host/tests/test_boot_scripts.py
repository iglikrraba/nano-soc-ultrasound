"""Guard the on-board installer against rewriting OCRAM under a live CPU1.

``install_on_board.sh`` is written by ``boot/mk_rootfs.sh`` and run on a board
that is already streaming. Clearing ``/run/us-core1.loaded`` makes the unit's
``ExecStartPre`` re-run ``core1_loader`` on the next service restart; that
mem sets the OCRAM window and releases CPU1 again while Core 1 is executing,
which is the double release that kills the tick (ADR-0005 A1). A new
``core1.bin`` may only take effect at reboot, where ``/run`` (tmpfs) clears
the marker for us.

The script is extracted from the heredoc rather than duplicated here: the
heredoc is the single source of truth for the image and the installer.
"""

from __future__ import annotations

import os
import re
import stat
import subprocess
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
MK_ROOTFS = REPO / "boot" / "mk_rootfs.sh"

REQUIRED_BUNDLE = (
    "us_beamformer.ko",
    "us_daemon",
    "core1.bin",
    "core1_loader",
    "c1_peek",
    "us-beamformer.service",
    "99-us-beamformer.conf",
    "interfaces-us-beamformer",
)


def _installer_text() -> str:
    text = MK_ROOTFS.read_text(encoding="utf-8")
    match = re.search(
        r"cat > \"\$out/install_on_board\.sh\" <<'INSTALL'\n(.*?)\nINSTALL\n",
        text,
        re.DOTALL,
    )
    assert match, "mk_rootfs.sh has no install_on_board.sh heredoc"
    return match.group(1)


def _strip_comments(script: str) -> str:
    return "\n".join(line for line in script.splitlines()
                     if not line.lstrip().startswith("#"))


def _make_stubs(bin_dir: Path, trace: Path) -> None:
    """Record every ``rm`` and make every privileged side effect a no-op."""
    bin_dir.mkdir(parents=True, exist_ok=True)

    def stub(name: str, body: str) -> None:
        path = bin_dir / name
        path.write_text("#!/bin/sh\n" + body, encoding="utf-8")
        path.chmod(path.stat().st_mode | stat.S_IXUSR)

    # Fail loudly if the installer tries to remove the cold-boot marker: with
    # `set -eu` that aborts the run (and the trace assertion below names it).
    stub("rm", f'echo "rm $*" >> "{trace}"\n'
                'for a in "$@"; do\n'
                '  case "$a" in\n'
                '    */us-core1.loaded) echo "refusing to remove $a" >&2; exit 1;;\n'
                '  esac\n'
                'done\n'
                'exit 0\n')
    stub("id", "echo 0\n")
    stub("uname", "echo test-kernel\n")
    # A prior install may have left the module loaded. The installer stops the
    # service and unloads it; neither must touch the host running this test.
    stub("lsmod", "exit 0\n")
    stub("rmmod", "exit 0\n")
    for name in ("install", "depmod", "systemctl", "sysctl", "sed", "mkdir",
                 "ifquery", "ifup", "head"):
        stub(name, "exit 0\n")
    # `grep -qs interfaces.d /etc/network/interfaces`: pretend the source
    # line is already there, so the script never redirects into /etc.
    stub("grep", "exit 0\n")


def test_installer_parses_with_sh() -> None:
    script = _installer_text()
    proc = subprocess.run(["sh", "-n", "-c", script], capture_output=True,
                          text=True)
    assert proc.returncode == 0, proc.stderr


def test_installer_never_reloads_core1_on_a_running_board() -> None:
    body = _strip_comments(_installer_text())
    assert re.search(r"(?m)^\s*(?:/usr/local/bin/)?core1_loader\b", body) is None, (
        "install_on_board.sh runs core1_loader; a live CPU1 may only be "
        "released once per boot (ADR-0005 A1)")
    assert re.search(r"\brm\b[^\n]*us-core1\.loaded", body) is None, (
        "install_on_board.sh clears /run/us-core1.loaded, which re-runs "
        "core1_loader on restart")
    assert "reboot" in _installer_text().lower(), (
        "install_on_board.sh must tell the operator that a new core1.bin "
        "takes effect at reboot")


def test_installer_reloads_the_module_it_just_replaced() -> None:
    """The .ko on disk is new; a loaded module is still the old code."""
    body = _strip_comments(_installer_text())
    stop = body.index("systemctl stop us-beamformer.service")
    rmmod = body.index("rmmod us_beamformer")
    restart = body.index("systemctl restart us-beamformer.service")
    assert stop < rmmod < restart, (
        "install_on_board.sh must stop the daemon and unload the old module "
        "before restarting the service")
    assert "lsmod" in body, (
        "unload only when the module is actually loaded, so a first install "
        "does not fail")


def test_build_boot_stack_builds_c1_peek() -> None:
    """c1_peek is fingerprinted to core1.bin; the same build must produce it."""
    text = (REPO / "boot" / "build_boot_stack.sh").read_text(encoding="utf-8")
    assert "build_c1_peek()" in text
    assert re.search(r"build_c1_peek\b", text.split("for stage in", 1)[1])
    assert re.search(
        r'cp "[^"]*c1_peek" "\$BOOT_OUT/"', text), (
            "the built c1_peek must land in $BOOT_OUT beside core1.bin")


def test_marker_is_preserved_under_stubs(tmp_path: Path) -> None:
    """Run the whole installer with stubbed privileged commands.

    The marker must still be present when the script exits; the only way it
    can disappear is an explicit ``rm`` (or the service reloading OCRAM),
    and the stub refuses exactly that.
    """
    bundle = tmp_path / "bundle"
    bundle.mkdir()
    for name in REQUIRED_BUNDLE:
        (bundle / name).write_text("stub\n", encoding="utf-8")
    script = bundle / "install_on_board.sh"
    script.write_text(_installer_text(), encoding="utf-8")
    script.chmod(0o755)

    marker = tmp_path / "run" / "us-core1.loaded"
    marker.parent.mkdir()
    marker.write_text("loaded\n", encoding="utf-8")

    bin_dir = tmp_path / "bin"
    trace = tmp_path / "rm.trace"
    _make_stubs(bin_dir, trace)

    env = dict(os.environ)
    env["PATH"] = f"{bin_dir}:{env.get('PATH', '')}"
    proc = subprocess.run(["sh", str(script)], cwd=bundle, env=env,
                          capture_output=True, text=True)

    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert marker.read_text(encoding="utf-8") == "loaded\n"
    trace_text = trace.read_text(encoding="utf-8") if trace.exists() else ""
    assert "us-core1.loaded" not in trace_text, trace_text
