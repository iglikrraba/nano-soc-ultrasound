/*
 * core1_ocram.ld - Core 1 (FreeRTOS) link for 64 KiB OCRAM at 0xFFFF0000.
 *
 * Placement rules, from the locked invariants:
 *   - CONTRIBUTING.md #9: U-Boot parks CPU1 in a WFE loop at 0xFFFF0000 and releases
 *     it there, so _start must sit exactly at OCRAM base.
 *   - OCRAM is 64 KiB: 0xFFFF0000 - 0xFFFFFFFF (TRM 12 p.13-4, Table 13-1,
 *     On-chip RAM Address Range; also linux-socfpga
 *     arch/arm/boot/dts/intel/socfpga/socfpga.dtsi:785 sram@ffff0000,
 *     reg = <0xffff0000 0x10000>).
 *   - Kernel, vectors and ISRs stay inside 0xFFFF0000-0xFFFFFBFF, the window
 *     the Linux loader owns. 0xFFFFFC00 is the stack top, 0xFFFFFCC0 the GO
 *     word, and 0xFFFFFE00-0xFFFFFFFF the immutable release stub. The stub is
 *     a separate image (core1_stub.ld); the loader never writes above
 *     0xFFFFFBFF, so a runaway image cannot corrupt the release path.
 *
 *  0xFFFF0000  .text.boot     _start, WFE/GO handshake
 *  0xFFFF0400  .vectors       VBAR (32-byte aligned per the A9)
 *  0xFFFF0800  .text .rodata .data .bss ...
 *  0xFFFFEC00  __stack_bottom  bottom of the 4 KiB stack window
 *  0xFFFFEC00  UND stack      512 B, top 0xFFFFEE00
 *  0xFFFFEE00  ABT stack      512 B, top 0xFFFFF000
 *  0xFFFFF000  FIQ stack      512 B, top 0xFFFFF200
 *  0xFFFFF200  IRQ stack      512 B, top 0xFFFFF400
 *  0xFFFFF400  SVC stack      2 KiB, top 0xFFFFFC00 (boot + kernel stack)
 *  0xFFFFFC00  __stack_top    192 B below the GO word
 *  0xFFFFFCC0  __go_word      4 B, written by Core 0 before SEV
 *  0xFFFFFCC4  end of the permitted window
 *  0xFFFFFE00  release stub  U-Boot-owned, immutable
 *
 * The stacks are not output sections: __stack_top is fixed at 0xFFFFFC00 and
 * boot_trampoline.S points each ARM exception mode's banked SP at its own slice
 * of the 4 KiB window, so an abort or IRQ can never run on a stale pointer.
 * The image MEMORY region is 0xFC00 bytes (0xFFFF0000-0xFFFFFBFF); its top
 * 4 KiB is this stack window. The ASSERTs below guarantee the image stops 4 KiB
 * short of __stack_top, that the slices fill the window exactly, and that the
 * stack stays below the GO word.
 */
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)

MEMORY
{
    /* 0xFC00 bytes = 64 KiB minus the top 1 KiB: the 192 B guard, the GO word
     * and its gap, and the 512 B stub. The 4 KiB stack window below 0xFFFFFC00
     * is inside this region but is not an output section. */
    OCRAM (rwx) : ORIGIN = 0xFFFF0000, LENGTH = 0xFC00
}

__go_word   = 0xFFFFFCC0;   /* CORE1_GO_WORD_ADDR, see core1_boot.h        */
__go_magic  = 0x434F5245;   /* 'CORE' - CORE1_GO_MAGIC                     */
__stack_top = 0xFFFFFC00;
__vectors_start = 0xFFFF0400;

/*
 * Exception-mode stacks, bottom-up. Each ARM mode has its own banked SP, and
 * U-Boot leaves all of them at reset values, so boot_trampoline.S sets every
 * one before the GO handshake. 512 B per exception mode is 30x the 16 B the
 * ARM_CA9 port pushes in IRQ mode (entry pair + SRSDB) and covers the abort/
 * undefined terminals that must never take a second fault; SVC gets the rest
 * because it is the boot and kernel stack. Measured with -fstack-usage at -O2:
 * core1_main -> wall_tracker_init -> wall_tracker_configure -> wt_validate_roi
 * is 264 B, the tick ISR path adds ~200 B, so 2 KiB is ~4x the worst chain.
 */
__stack_bottom   = 0xFFFFEC00;
__und_stack_top  = __stack_bottom + 0x200;
__abt_stack_top  = __und_stack_top + 0x200;
__fiq_stack_top  = __abt_stack_top + 0x200;
__irq_stack_top  = __fiq_stack_top + 0x200;
__svc_stack_top  = __stack_top;

SECTIONS
{
    .text.boot 0xFFFF0000 : {
        KEEP(*(.text.boot))
    } > OCRAM

    .vectors __vectors_start : {
        KEEP(*(.vectors))
    } > OCRAM

    .text ORIGIN(OCRAM) + 0x800 : ALIGN(64) {
        *(.text .text.*)
    } > OCRAM

    .rodata : ALIGN(64) {
        *(.rodata .rodata.*)
    } > OCRAM

    .data : ALIGN(64) {
        *(.data .data.*)
    } > OCRAM

    . = ALIGN(8);
    __bss_start = .;
    .bss (NOLOAD) : ALIGN(8) {
        *(.bss .bss.*)
        *(COMMON)
    } > OCRAM
    . = ALIGN(8);
    __bss_end = .;
    __image_end = .;

    /* Two bounds on purpose: the hard interface limit is the loader window
     * (0xFFFF0000-0xFFFFFBFF, so __image_end may be at most 0xFFFFFC00), and
     * the operational limit is the bottom of the 4 KiB stack window. A future
     * change that resizes either still cannot put the image over the GO word. */
    ASSERT(__image_end <= 0xFFFFFC00, "Core 1 image runs past the loader window")
    ASSERT(__bss_end <= __stack_bottom, "OCRAM: less than 4 KiB left for the stacks")
    ASSERT(__stack_top < 0xFFFFFCC0, "stack would grow into the GO word")
    ASSERT(__stack_bottom == 0xFFFFEC00, "stack window must start at 0xFFFFEC00")
    ASSERT(__svc_stack_top == __stack_top, "SVC stack must end at __stack_top")
    ASSERT(__irq_stack_top + 0x800 == __stack_top,
           "exception stacks must fill the 4 KiB stack window exactly")
    ASSERT((__vectors_start & 0x1F) == 0, "VBAR must be 32-byte aligned")

    /DISCARD/ : {
        *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.note*)
    }
}
