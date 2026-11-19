@ SPDX-License-Identifier: GPL-2.0-only
@
@ boot_stub.S - immutable Core 1 release stub at 0xFFFFFE00.
@
@ The stub lives in the last 512 B of OCRAM, above the GO word and outside the
@ Core 1 image window (0xFFFF0000-0xFFFFFBFF). U-Boot places it once and points
@ CPU1's reset vector here; the image loader never writes it, so a corrupt or
@ partially loaded image cannot change the release path.
@
@ Entry conditions: CPU1 out of reset, MMU off, I-cache/D-cache off. The stub
@ polls the GO word without touching anything else and waits in WFE, so a
@ release that arrives before the loader has finished is harmless.
@
@ The stub does NOT consume the GO token: the image at 0xFFFF0000 does that, so
@ the legacy path (U-Boot parks CPU1 directly at 0xFFFF0000) keeps working.
@
@ Release protocol (core1_boot.h):
@   Core 0: copy image to 0xFFFF0000..0xFFFFFBFF; DSB
@           store CORE1_GO_MAGIC to 0xFFFFFCC0; DSB; SEV
@   CPU1  : this stub sees the magic, invalidates stale instruction lines and
@           branches to 0xFFFF0000. _start then consumes the token.

    .syntax unified
    .arm

    .section .text.stub, "ax"
    .global _core1_stub
    .type   _core1_stub, %function
_core1_stub:                            @ 0xFFFFFE00
    ldr     r4, =0xFFFFFCC0             @ CORE1_GO_WORD_ADDR
    ldr     r5, =0x434F5245             @ CORE1_GO_MAGIC ('CORE')
1:  ldr     r0, [r4]
    cmp     r0, r5
    beq     2f
    wfe                                 @ SEV from Core 0 wakes us here
    b       1b

2:  @ The image is in place. Drop every instruction line the core may have
    @ fetched from OCRAM before the loader wrote it, and every stale branch
    @ prediction, before the first fetch from 0xFFFF0000.
    mov     r0, #0
    mcr     p15, 0, r0, c7, c5, 0       @ ICIALLU
    mcr     p15, 0, r0, c7, c5, 6       @ BPIALL
    dsb
    isb

    ldr     r0, =0xFFFF0000             @ Core 1 image entry (_start)
    bx      r0

    .ltorg
    .size   _core1_stub, . - _core1_stub
