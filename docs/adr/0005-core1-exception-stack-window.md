# 0005 — Core 1 exception stack window: five banked slices in OCRAM

- **Status:** accepted
- **Date:** 2026-12-09
- **Deciders:** Core 1 firmware owner; SoC integration owner
- **Affects:** sw/core1 (linker script, boot trampoline, tests), docs/architecture/memory-map.md, docs

## Context

Core 1 is released by U-Boot at OCRAM base `0xFFFF0000` and runs with the MMU
and caches off until `core1_mmu_init()`. The Cortex-A9 has a **banked `SP` per
exception mode** (SVC, IRQ, FIQ, Abort, Undef), and U-Boot leaves every one of
them at its reset value. The trampoline's GO wait, the MMU enable and the first
C code all run before any C-level stack setup, so an IRQ, FIQ, prefetch abort,
data abort or undefined instruction taken in that window would push onto
whatever the reset value points at — anywhere in the 4 GiB map — and can
corrupt the image, the GO word or the immutable release stub.

OCRAM is 64 KiB at `0xFFFF0000`–`0xFFFFFFFF` (TRM 12 p.13-4, Table 13-1; the
same range is the `sram@ffff0000` node in `socfpga.dtsi`). The Linux loader owns
`0xFFFF0000`–`0xFFFFFBFF`; `0xFFFFFCC0` is `CORE1_GO_WORD`; the 192 B above
`__stack_top = 0xFFFFFC00` are a guard to that word; `0xFFFFFE00`–`0xFFFFFFFF`
is the separate release stub. The image region is `0xFC00` bytes and its top
4 KiB are the only space that can hold stacks without moving the GO/release
path.

The sizing constraints are all static:

- no heap and no dynamic stack allocation (`configSUPPORT_DYNAMIC_ALLOCATION = 0`,
  `heap_4.c` is deliberately not built);
- the worst SVC call chain, measured with `-fstack-usage` at `-O2`,
  `core1_main -> wall_tracker_init -> wall_tracker_configure -> wt_validate_roi`,
  is **264 B**, and the tick ISR path adds about 200 B;
- the ARM_CA9 port pushes only ~16 B in IRQ mode (entry pair + `SRSDB`) before it
  switches to SVC, but an abort/undefined terminal must not take a second fault;
- the stacks must stay valid across the MMU enable, so they must be inside the
  identity-mapped OCRAM section and below the GO word.

A single stack pointer is therefore not enough: the reset values are not a
contract, and the fault terminals need a stack that is known good before any C
code has run. The stack window must also be checked by the linker, because on a
64 KiB part a runtime overflow is already a corrupted system.

## Decision

Fix **five full-descending banked stacks** in `0xFFFFEC00`–`0xFFFFFC00`, export
their tops from `sw/core1/core1_ocram.ld`, and point every mode's `SP` at its
slice in `boot_trampoline.S` **before** the GO handshake.

| Mode | Slice | Initial `SP` (top) | Size | Use |
| --- | --- | --- | --- | --- |
| UND | `0xFFFFEC00`–`0xFFFFEDFF` | `0xFFFFEE00` | 512 B | undefined-instruction terminal |
| ABT | `0xFFFFEE00`–`0xFFFFEFFF` | `0xFFFFF000` | 512 B | prefetch/data abort terminal |
| FIQ | `0xFFFFF000`–`0xFFFFF1FF` | `0xFFFFF200` | 512 B | FIQ (banked, handler parks) |
| IRQ | `0xFFFFF200`–`0xFFFFF3FF` | `0xFFFFF400` | 512 B | FreeRTOS tick/IRQ entry |
| SVC | `0xFFFFF400`–`0xFFFFFBFF` | `0xFFFFFC00` | 2 KiB | boot + kernel/task stack |

The trampoline masks IRQ/FIQ, switches to SVC, sets `SP = __svc_stack_top`, then
visits IRQ, FIQ, Abort and Undef in turn setting each banked `SP`, and returns to
SVC with `0xD3` without touching `r0`–`r12`. The vector table is at
`0xFFFF0400` and is published through `VBAR`; its entries branch to the
FreeRTOS SVC/IRQ handlers or to the parking fault terminals.

The linker script is the single source of the geometry:

- `__stack_bottom = 0xFFFFEC00`, `__stack_top = 0xFFFFFC00`;
- `__und_stack_top`, `__abt_stack_top`, `__fiq_stack_top`, `__irq_stack_top`,
  `__svc_stack_top` are the exported slice tops;
- `ASSERT(__bss_end <= __stack_bottom)` keeps the image out of the window;
- `ASSERT(__stack_top < 0xFFFFFCC0)` keeps the window below the GO word;
- `ASSERT(__stack_bottom == 0xFFFFEC00)`, `ASSERT(__svc_stack_top == __stack_top)`
  and `ASSERT(__irq_stack_top + 0x800 == __stack_top)` pin the slices so a
  resize cannot silently leave a gap or overlap;
- `ASSERT(__image_end <= 0xFFFFFC00)` still allows the full loader window while
  the operational limit remains `__stack_bottom`.

The stacks are **not** output sections: nothing is linked into them, and the
image's loadable data ends at `__bss_end` below `0xFFFFEC00`.

## Consequences

- Every exception mode has a deterministic, in-OCRAM stack from the first
  instruction after reset, including a fault taken while the MMU table is being
  installed. No mode can run on a reset value.
- The window is fixed at 4 KiB. Growing the image or the SVC chain beyond
  `__stack_bottom` is a link failure, not a runtime corruption; changing the
  window size or moving the GO word needs a new ADR.
- There is no guard page or MPU region: an overflow in one slice corrupts the
  adjacent slice first and cannot reach the GO word or the stub because the
  linker pins the window. A guard page would need an unmapped page and a fault
  handler; that is out of scope while the MMU is a static identity map.
- FIQ is banked but unused: its handler parks with interrupts masked, and the
  slice exists so a stray FIQ cannot fall through to a reset pointer.
- The initial `SP` values and slice tops are ABI. `core1_loader` zeroes the
  whole `0xFC00` loader window before publishing GO — the stack slices included
  — so the stacks start from defined OCRAM contents; nothing may write the
  window after GO, and a debugger that does so destroys the running stacks.
- A deeper call chain or a new ISR must be re-measured with `-fstack-usage`
  before it lands; the 512 B slices are 30x the IRQ entry pushes, and SVC is
  about 4x the 264 B boot chain plus the ~200 B tick frames.

## Rejected options

| Option | Why not |
| --- | --- |
| Leave the banked SPs at their reset values | U-Boot makes no promise about them; a fault before the trampoline pushes into arbitrary memory, and the abort/undef terminals have no valid stack at all |
| One 4 KiB SVC stack, switch SP in the vector entry | The vector itself must run on a stack before it can switch; an abort or undefined instruction must never take a second fault |
| Put the stacks in DDR3 | The MMU/caches are off at entry and DDR3 is not identity-mapped yet; Core 1's DDR view is non-cacheable and the stacks must survive the MMU enable |
| Guard page / MPU region | The MMU is a static section/page map and there is no fault handler that could recover; the linker asserts already catch the realistic failure (image growth) |
| Dynamic stack allocation | `configSUPPORT_DYNAMIC_ALLOCATION = 0`; 64 KiB of OCRAM has no room for a heap and the sizes must be link-time constants |

## Evidence

- `sw/core1/core1_ocram.ld`: `__stack_bottom`/`__stack_top` and the five
  `*_stack_top` symbols; the six stack/image `ASSERT`s; the measured `264 B`
  chain is recorded in the stack-window comment.
- `sw/core1/boot_trampoline.S`: lines 58–85 mask I/F, set the SVC SP, bank
  IRQ/FIQ/Abort/Undef, and return to SVC; the parking fault terminals are
  lines 129–141.
- `sw/core1/README.md` and `docs/architecture/memory-map.md` carry the same
  slice table; the README records the 512-word task stack in `.bss`, which is
  separate from these mode stacks.
- `uv run pytest host/tests/test_docs.py` and `make -C sw/core1/test` are the
  reproducible checks for the documentation and the host-side support code.

## Amendment 1 — 2026-12-10: Core 1 is released exactly once at boot

`core1_loader` is a complete release: it zeroes the `0xFC00` loader window,
copies the image, stores the GO word and executes `SEV`, which wakes the CPU1
parked in the release stub that `boot.cmd` pointed it at. The rootfs unit used
to chain `c1_peek --release` after it. That tool **resets** CPU1 (`rstmgr.mpumodrst[1]`
pulse) so it can recover a wedged core, so the boot path was starting CPU1 and
then resetting it again while it executed `core1_main`.

A reset that lands inside the tick handler leaves PPI 29 acknowledged
(`GICC_IAR` read, which moves the ID to ACTIVE) but never EOId. A
level-sensitive interrupt that is ACTIVE is not presented again until it is
deactivated, so the RTOS tick never fires, the tracking task blocks on its
200 ms timeout forever, and Core 1 shows the exact signature of a dead tracker
while looking otherwise healthy: `USBF` and `USTK` published, image CRC
matching, `halt_reason 0`, but `frames_tracked`/`use_lines` 0, ROI `0..0`, and
the fabric's `IRQ_STATUS[0]` left set because nothing acks it.

This amendment is why the `mpumodrst` read-modify-write in `boot.cmd` matters:
preserving bits 2-4 across a warm reboot also preserves that wedge, because the
GIC and both private timers (the `scuper` domain) are no longer reset between
boots. The symptom therefore looks like an image regression and is not one — the
pre-ADR-0005 image `0x8d91556a` fails identically when started by the old boot
chain.

Measured on the deployed bitstream, same boot, same images: double release = dead
tracker every time; single release = `frames_tracked` advancing, `frames_missed`
0, `scan_us` ~1.21 ms, `use_lines` 1.

Evidence: the ExecStartPre comment and the corrected chain in
`boot/mk_rootfs.sh`; `soc-build/boot/us-beamformer.service`. `c1_peek --release`
remains the documented manual recovery for a hung CPU1 (`/root/c1_peek
--release`), never part of boot.

Rejected: teaching `core1_bin` to heal itself by deactivating a stale ACTIVE
ID. `GICC_EOIR` must only be written for an ID that was acknowledged; writing
an ID that is not active is UNPREDICTABLE, and a silicon test of exactly that
guard made things worse — every interrupt stopped, not just the tick. The reset
must not happen in the first place.
