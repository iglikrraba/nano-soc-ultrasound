# sw/core1 — FreeRTOS on the second Cortex-A9

64 KiB of OCRAM, a 20 MHz-ish view of DDR3 through a non-cacheable mapping, one
shared interrupt, and no allocator. Everything in this directory is sized by the
linker script, not by hope.

## OCRAM map

```
0xFFFF0000  .text.boot   _start: WFE/GO handshake          (link script pins it)
0xFFFF0400  .vectors     VBAR, 32-byte aligned
0xFFFF0800  .text .rodata .data .bss
   ...      stack        grows down from __stack_top
0xFFFFFC00  __stack_top
0xFFFFFCC0  __go_word    4 B, Core 0 writes, CPU1 consumes
0xFFFFFCFF  end of the permitted window
0xFFFFFD00  guard        768 B, deliberately outside the image
```

*The image must end before `__go_word`* and the linker `ASSERT`s that at least
4 KiB is left for the stack. An overrun fails the link instead of corrupting the
heap at run time — on a 64 KiB part that is the only budget check worth having.

The GO-word handshake replaces U-Boot's parking loop rather than depending on
it: a release that arrives before Core 0 has finished programming the DDR pools
leaves CPU1 in `WFE`, which is the same state U-Boot left it in. Linux never
writes `cpu1startaddr` (AGENTS.md #9).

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
handler acks the W1C source and returns; it never touches ack/EOI itself.

## MMU

`mmu_core1.c` builds a 16 KiB L1 table in non-cacheable reserved DDR3 plus one
1 KiB L2 table for the top megabyte, because OCRAM (`0xFFFF0000`) and the GIC
(`0xFFFEC100`) share a 1 MiB section and need different attributes:

| Range | Attributes | Why |
| --- | --- | --- |
| `0x00000000-0x3FFFFFFF` | Normal, non-cacheable, XN | fabric writes these pools; no coherency exists |
| `0x40000000-0xFEFFFFFF` | fault | holes in the HPS map stay holes |
| `0xFF000000-0xFFEFFFFF` | Device, XN | GIC, timers, peripherals: ordering matters |
| `0xFFF00000-0xFFFEFFFF` | Device, 4 KiB pages | GIC and the CSR window at page granularity |
| `0xFFFF0000-0xFFFFFFFF` | Normal, non-cacheable, executable | code, vectors, ISRs, heap |

D-cache stays off. Enabling it needs the pool layout re-argued (every shared
page is non-cacheable, so the win is only in Core 1's own data) and that is not a
bring-up decision to make blind.

## Building

```sh
make FREERTOS_KERNEL=/media/igli/externaldrive/soc-sources/FreeRTOS-Kernel
```

Requires `gcc-arm-none-eabi`, which is **not installed** (see
`docs/PROJECT_STATE.md`). The Makefile is the specification of the build; it has
not produced an ELF in this session.

## What runs today

```sh
make -C test
```

builds `core1_gic.c` and `mmu_core1.c` against a fake register file and
caller-supplied memory. Those two files are the ones whose bugs would be silent
(a stolen interrupt, a cacheable shared buffer), so they get the test coverage
that does not need a board.
