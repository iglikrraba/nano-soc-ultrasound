# sw/core1 — FreeRTOS on the second Cortex-A9

64 KiB of OCRAM, a 20 MHz-ish view of DDR3 through a non-cacheable mapping, one
shared interrupt, and no allocator. Everything in this directory is sized by the
linker script, not by hope.

## OCRAM map

```
0xFFFF0000  .text.boot   _start: WFE/GO handshake          (link script pins it)
0xFFFF0400  .vectors     VBAR, 32-byte aligned
0xFFFF0800  .text .rodata .data .bss   (the 512-word tracker task stack is in .bss)
   ...     image ends below __stack_bottom
0xFFFFEC00  __stack_bottom  4 KiB stack window starts here
0xFFFFEC00  UND stack       512 B, top 0xFFFFEE00
0xFFFFEE00  ABT stack       512 B, top 0xFFFFF000
0xFFFFF000  FIQ stack       512 B, top 0xFFFFF200
0xFFFFF200  IRQ stack       512 B, top 0xFFFFF400
0xFFFFF400  SVC stack       2 KiB, top 0xFFFFFC00 (boot + kernel stack)
0xFFFFFC00  __stack_top     192 B guard gap to the GO word
0xFFFFFCC0  __go_word       4 B, Core 0 writes, CPU1 consumes
0xFFFFFCC4  end of the permitted window
0xFFFFFE00  release stub    U-Boot-owned, immutable (boot_stub.S)
```

*The image must end at or below `__stack_bottom`* and the linker `ASSERT`s that
at least 4 KiB is left for the stacks. An overrun fails the link instead of
corrupting the heap at run time — on a 64 KiB part that is the only budget check
worth having.

The 4 KiB window is sliced five ways because every ARM exception mode has its own
banked `SP` and U-Boot leaves all of them at reset values. `boot_trampoline.S`
sets `SVC`, `IRQ`, `FIQ`, `Abort` and `Undef` before the GO handshake, so a
prefetch/data abort taken while the MMU comes up runs on a real stack instead of
whatever the register happened to hold. The IRQ slice only ever takes the 16 B
of entry pushes the ARM_CA9 port writes (`LR`, `SPSR`, then `SRSDB` on a context
switch) before it switches to SVC; SVC carries the boot chain (`core1_main` →
`wall_tracker_init` → … is 264 B by `-fstack-usage`) and the kernel-side
interrupt frames. The tracked task's own stack is a separate 512-word array in
`.bss`, gated once after the first frame against `uxTaskGetStackHighWaterMark()`
with a 64-word floor.

`boot_stub.S` is a separate 512-byte image (`make` also emits
`build/core1_stub.bin`) placed by U-Boot at `0xFFFFFE00`. It waits in `WFE` for
`CORE1_GO_MAGIC`, then does `ICIALLU; BPIALL; DSB; ISB` and branches to
`0xFFFF0000`. The Linux loader (`sw/hps/app/core1_loader.cpp`) owns only
`0xFFFF0000-0xFFFFFBFF`, so a broken image cannot overwrite the release path.
The stub does not consume the token; `_start` does, so a U-Boot that parks CPU1
directly at `0xFFFF0000` still works. Linux never writes `cpu1startaddr`
(CONTRIBUTING.md #9).

## Interrupts

| Source | GIC | Owner | Notes |
| --- | --- | --- | --- |
| `f2h_irq0[0]` | 72 (SPI 40) | Core 1 | level, W1C, priority `0xC0` |
| `f2h_irq0[1]` | 73 (SPI 41) | Core 0 | level, W1C, driver-owned |
| A9 private timer | PPI 29 | Core 1 | tick, priority `0xF0` |

`core1_gic.c` only writes registers that are banked per CPU interface or
single-ID write-1-to-set. It never writes `ICDDCR`, never read-modify-writes a
shared `ICFGR` word, and refuses to boot if SPI 40 is edge-configured instead of
silently "fixing" it behind Core 0's back.

The IRQ endpoint is `vApplicationIRQHandler(u32 icciar)`, which the FreeRTOS
ARM_CA9 port calls after it has read `ICCIAR` and before it writes `ICCEOIR`. The
handler acks the W1C source, executes a `DSB` so that Device write is globally
observed before the port's `ICCEOIR` Device write, and returns; it never touches
ack/EOI itself.

## MMU

`mmu_core1.c` builds a 16 KiB L1 table in non-cacheable reserved DDR3 plus one
1 KiB L2 table for the top megabyte, because OCRAM (`0xFFFF0000`) and the GIC
(`0xFFFEC100`) share a 1 MiB section and need different attributes:

| Range | Attributes | Why |
| --- | --- | --- |
| `0x00000000-0x3FFFFFFF` | Normal, non-cacheable (TEX=001), S=1, XN | fabric writes these pools; no coherency exists |
| `0x40000000-0xFEFFFFFF` | fault | holes in the HPS map stay holes |
| `0xFF000000-0xFFEFFFFF` | Device (TEX=000, C=0, B=1), XN | GIC, timers, peripherals: ordering matters |
| `0xFFF00000-0xFFFEFFFF` | Device, 4 KiB pages | GIC and the CSR window at page granularity |
| `0xFFFF0000-0xFFFFFFFF` | Normal, Outer-NC / Inner-WBWA (TEX=100, C=0, B=1), S=0, X | code, vectors, ISRs, stacks |

The D-cache is **on** (`SCTLR.C`), and only the OCRAM pages are cacheable: the
Outer-Non-Cacheable half means the shared PL310 L2 never allocates a line, and
`S=0` together with `ACTLR.SMP=0` keeps the page in Core 1's private L1 instead
of having the A9 treat it as shared and therefore uncached. DDR3 is mapped
shareable (`S=1`); with `ACTLR.SMP=0` the A9 makes every shareable Normal page
Non-Cacheable, which is exactly what lets the fabric-written pools and the
telemetry block be `S=1` without cache maintenance on either core. Core 1 is not
part of Linux's coherency domain, so it must never take part in SMP maintenance
broadcasts. Enabling the D-cache for OCRAM is safe because every set/way is
invalidated from CCSIDR before `SCTLR.C` is set; anything still dirty at that
point would otherwise evict into shared DDR3.

## Building

```sh
make FREERTOS_KERNEL=/media/igli/externaldrive/soc-sources/FreeRTOS-Kernel
```

Requires `gcc-arm-none-eabi` (installed: `arm-none-eabi-gcc`). `make` builds
`build/core1.elf`, `build/core1.bin` and the immutable release stub
`build/core1_stub.bin` (68 B, linked at `0xFFFFFE00`; the recipe fails if it
grows past 512 B).

## What runs today

```sh
make -C test
```

builds `core1_gic.c` and `mmu_core1.c` against a fake register file and
caller-supplied memory. Those two files are the ones whose bugs would be silent
(a stolen interrupt, a cacheable shared buffer), so they get the test coverage
that does not need a board.
