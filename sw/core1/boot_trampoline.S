@ SPDX-License-Identifier: GPL-2.0-only
@
@ boot_trampoline.S - Core 1 entry at OCRAM base (0xFFFF0000).
@
@ U-Boot parks CPU1 in a WFE loop at 0xFFFF0000 and releases it there
@ (CONTRIBUTING.md #9). We overwrite that loop with this image, so _start must be the
@ first instruction at OCRAM base - the linker script enforces it - and the
@ first thing it does is re-establish the same "wait until someone says go"
@ semantics, so a release that happens before Core 0 has finished programming
@ the DDR pool does not run into a half-built world.
@
@ Release protocol (core1_boot.h):
@   Core 0: store CORE1_GO_MAGIC to CORE1_GO_WORD_ADDR; dsb; sev
@   CPU1  : WFE loop, falls through when the magic appears, then clears it.
@
@ No MMU and no caches are assumed on entry. The banked SPs for SVC, IRQ, FIQ,
@ Abort and Undef are all set here (the linker script slices the 4 KiB window
@ below __stack_top) before the GO handshake, so no exception can run on a
@ reset-value stack pointer. The image is linked at its physical address and the
@ L1 table is an identity map, so the stacks stay valid across the MMU enable.

    .syntax unified
    .arm

    .section .text.boot, "ax"
    .global _start
    .type   _start, %function
_start:                             @ 0xFFFF0000 - OCRAM base
    b       boot_reset

    .ltorg

@ ---------------------------------------------------------------------------
@ Vectors. VBAR needs 32-byte alignment; the linker script puts this at
@ 0xFFFF0400 so it is also 1 KiB aligned, which keeps it clear of the
@ implementation-defined debug vector on some A9 revisions.
@ ---------------------------------------------------------------------------
    .section .vectors, "ax"
    .global __vectors_start
    .align  5
__vectors_start:
    b       boot_reset                  @ 0x00 reset
    b       core1_exc_undef             @ 0x04 undefined instruction
    b       FreeRTOS_SWI_Handler        @ 0x08 SVC - FreeRTOS yield path
    b       core1_exc_pabort            @ 0x0C prefetch abort
    b       core1_exc_dabort            @ 0x10 data abort
    b       core1_exc_unused            @ 0x14 reserved
    b       FreeRTOS_IRQ_Handler        @ 0x18 IRQ - GIC CPU interface
    b       core1_exc_fiq               @ 0x1C FIQ - unused

@ ---------------------------------------------------------------------------
@ Reset / release path.
@ ---------------------------------------------------------------------------
    .text
    .arm
    .global boot_reset
    .type   boot_reset, %function
boot_reset:
    @ Mask IRQ/FIQ and settle in SVC mode before touching anything banked.
    mrs     r0, cpsr
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x13               @ SVC mode
    orr     r0, r0, #0xC0               @ I = 1, F = 1
    msr     cpsr_c, r0

    ldr     sp, =__svc_stack_top

    @ ---- bank the exception-mode stacks ---------------------------------------
    @ Every mode has its own banked SP and U-Boot leaves them at reset values,
    @ so an undef/abort/FIQ/IRQ taken here (the GO wait below is entered before
    @ any C code runs, and core1_exc_dabort is the next stop for a bad MMU
    @ table) would push onto whatever the register held. The linker script
    @ slices the same 4 KiB window boot_trampoline uses: UND/ABT/FIQ/IRQ 512 B
    @ each below the 2 KiB SVC stack, all inside 0xFFFFEC00-0xFFFFFC00.
    @ 0xD2/0xD1/0xD7/0xDB keep I and F set while switching, and 0xD3 returns to
    @ SVC without touching r0-r12 (FIQ's r8-r12 bank is unused and stays so).
    msr     cpsr_c, #0xD2               @ IRQ mode
    ldr     sp, =__irq_stack_top
    msr     cpsr_c, #0xD1               @ FIQ mode
    ldr     sp, =__fiq_stack_top
    msr     cpsr_c, #0xD7               @ Abort mode
    ldr     sp, =__abt_stack_top
    msr     cpsr_c, #0xDB               @ Undef mode
    ldr     sp, =__und_stack_top
    msr     cpsr_c, #0xD3               @ back to SVC

    @ ---- wait for the GO word -------------------------------------------------
    ldr     r4, =__go_word_addr
    ldr     r5, =__go_magic
1:  ldr     r0, [r4]
    cmp     r0, r5
    beq     2f
    wfe                                 @ SEV from Core 0 wakes us here
    b       1b
2:  mov     r0, #0
    str     r0, [r4]                    @ consume the token: re-entry parks

    @ ---- architectural housekeeping -------------------------------------------
    mcr     p15, 0, r0, c7, c5, 0       @ ICIALLU: no stale instruction lines
    mcr     p15, 0, r0, c7, c5, 6       @ BPIALL:  no stale branch prediction
    dsb
    isb

    ldr     r0, =__vectors_start
    mcr     p15, 0, r0, c12, c0, 0      @ VBAR
    isb

    @ ---- zero .bss -------------------------------------------------------------
    ldr     r0, =__bss_start
    ldr     r1, =__bss_end
    mov     r2, #0
3:  cmp     r0, r1
    strlo   r2, [r0], #4
    blo     3b

    @ ---- MMU: identity map, NC DDR3 and NC OCRAM, device peripherals ----------
    bl      core1_mmu_init

    @ ---- never returns ---------------------------------------------------------
    bl      core1_main
4:  wfe
    b       4b
    .size   boot_reset, . - boot_reset

@ ---------------------------------------------------------------------------
@ Fault handlers: park with interrupts masked. A data abort here means the
@ image overran OCRAM or the MMU table is wrong; both are gerrit-blocking.
@ ---------------------------------------------------------------------------
    .global core1_exc_undef
    .global core1_exc_pabort
    .global core1_exc_dabort
    .global core1_exc_unused
    .global core1_exc_fiq
core1_exc_undef:
core1_exc_pabort:
core1_exc_dabort:
core1_exc_unused:
core1_exc_fiq:
    cpsid   if
5:  wfe
    b       5b

    @ Absolute symbols from the linker script, declared here so the literal
    @ pools resolve to plain addresses rather than section-relative offsets.
    .global __go_word_addr
    .set    __go_word_addr, __go_word
    .global __go_magic
    .set    __go_magic, 0x434F5245      @ CORE1_GO_MAGIC

    .ltorg
