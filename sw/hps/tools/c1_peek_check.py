#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Host smoke test for c1_peek.

Builds a sparse 4 GiB image of the CPU1 physical map, populates the shared
block with a live v2 telemetry record, runs c1_peek against it via
C1_PEEK_MEM and checks the verdict. This is what catches a dump function that
forgets to fill struct probe (the verdict then claims a contradiction even
though 'USBF'/'USTK' are present).

    python3 sw/hps/tools/c1_peek_check.py sw/hps/tools/c1_peek_host
"""
import os
import struct
import subprocess
import sys
import tempfile

BASE = 0x3F585000          # CORE1_SHARED_BLOCK_ADDR
TEL = BASE + 0x40          # US_TRACKER_SHARED_OFFSET
CTRL = BASE + 0x400        # US_TRACKER_CTRL_OFFSET


def populate(path, tel_magic=True, halt_reason=0):
    with open(path, "wb") as f:
        f.truncate(0x100000000)

    def wr(off, data):
        with open(path, "r+b") as f:
            f.seek(off)
            f.write(data)

    wr(BASE + 0x00, struct.pack("<I", 0x55534246))      # 'USBF'
    wr(BASE + 0x04, struct.pack("<I", 1))               # n_pw
    wr(BASE + 0x1C, struct.pack("<I", halt_reason))
    wr(TEL + 0x00, struct.pack("<I", 0x5553544B if tel_magic else 0))
    wr(TEL + 0x04, struct.pack("<HH", 2, 2456))         # version 2, seq
    wr(TEL + 0x08, struct.pack("<I", 3359))             # frame_seq
    wr(TEL + 0x0C, struct.pack("<II", 1228, 0))         # tracked, missed
    wr(TEL + 0x44, struct.pack("<I", 47000))            # scan_us
    wr(TEL + 0x60, struct.pack("<IIIIII", 47000, 17200, 1000, 1100, 4880, 0))
    wr(TEL + 0x74, struct.pack("<HHHH", 112, 143, 320, 620))
    wr(TEL + 0x7C, struct.pack("<BBH", 2, 7, 1))
    wr(CTRL + 0x00, struct.pack("<I", 0x55535443))      # 'USTC'
    wr(CTRL + 0x04, struct.pack("<HH", 1, 0))
    wr(CTRL + 0x08, struct.pack("<III", 7, 7, 0))


def run(binary, path, args=()):
    env = dict(os.environ, C1_PEEK_MEM=path)
    return subprocess.run([binary, *args], env=env, capture_output=True,
                          text=True).stdout


def main(argv):
    binary = argv[1] if len(argv) > 1 else "./c1_peek_host"
    failures = 0
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "mem.bin")

        populate(path)
        out = run(binary, path)
        verdict = out.split("7. verdict")[-1] if "7. verdict" in out else out
        if "Core 1 is ALIVE" not in out or "CONTRADICTION" in out:
            print("FAIL live block:", verdict.strip())
            failures += 1
        else:
            print("PASS live block: verdict reads a populated 'USTK' block")

        # The ROI/use_lines fields live at 2-byte offsets inside Device memory,
        # so they must be split out of the aligned words 0x74/0x78/0x7C. An
        # unaligned rd32() faults on ARM; a wrong split prints wrong numbers.
        want = {
            "x 112..143": "roi x0..x1",
            "z 320..620": "roi z0..z1",
            "xstep 2": "roi xstep",
            "smooth 7": "roi smooth",
        }
        for text, what in want.items():
            if text not in out:
                print(f"FAIL roi decode: {what} missing {text!r}")
                failures += 1
            else:
                print(f"PASS roi decode: {what} = {text}")
        if "use_lines" not in out or "= 1 (32-byte line reads)" not in out:
            line = next((ln for ln in out.splitlines() if "use_lines" in ln), "")
            print(f"FAIL roi decode: use_lines not 1 ({line.strip()!r})")
            failures += 1
        else:
            print("PASS roi decode: use_lines = 1")

        # A halted core that still has 'USTK' must not read as alive.
        populate(path, halt_reason=2)
        out = run(binary, path)
        if "HALTED" not in out or "Core 1 is ALIVE" in out:
            print("FAIL halted block:", out.split("7. verdict")[-1].strip())
            failures += 1
        else:
            print("PASS halted block: halt_reason wins over the magic")

        # --release must not trust DDR3[0x0]: after a long uptime Linux leaves
        # something else there (observed DDR3[4] = 0x00000004), and CPU1's
        # reset vector is DDR3 0x0 once the BootROM is out of the low map. The
        # 8-byte trampoline is reinstalled and read back before the reset pulse.
        populate(path)
        with open(path, "r+b") as f:
            f.seek(0)
            f.write(struct.pack("<II", 0xE92D500F, 0x00000004))   # junk
        out = run(binary, path, ["--release"])
        with open(path, "rb") as f:
            f.seek(0)
            words = struct.unpack("<II", f.read(8))
        if "reinstalling" not in out:
            print("FAIL release: no trampoline reinstall reported")
            failures += 1
        elif words != (0xE51FF004, 0xFFFFFE00):
            print(f"FAIL release: DDR3[0..7] = {words[0]:08x} {words[1]:08x}, "
                  "want e51ff004 fffffe00")
            failures += 1
        else:
            print("PASS release: page-0 trampoline reinstalled and verified")
        # Second run: already intact, so it must say so and not rewrite blindly.
        out = run(binary, path, ["--release"])
        if "(intact)" not in out:
            print("FAIL release: intact trampoline not detected")
            failures += 1
        else:
            print("PASS release: intact trampoline reused")

        # No telemetry at all, no halt: the pre-boot verdict.
        populate(path, tel_magic=False)
        out = run(binary, path)
        if "tracker magic is missing" not in out:
            print("FAIL blank tracker:", out.split("7. verdict")[-1].strip())
            failures += 1
        else:
            print("PASS blank tracker: reports the missing tracker, not a "
                  "contradiction")

    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
