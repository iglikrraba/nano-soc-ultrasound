/*
 * core1_ocram.ld - Core 1 (FreeRTOS) link for 64 KiB OCRAM at 0xFFFF0000.
 *
 * Placement rules, from the locked invariants:
 *   - AGENTS.md #9: U-Boot parks CPU1 in a WFE loop at 0xFFFF0000 and releases
 *     it there, so _start must sit exactly at OCRAM base.
 *   - OCRAM is 64 KiB: 0xFFFF0000 - 0xFFFFFFFF (TRM 12 p.13-4, Table 13-1,
 *     On-chip RAM Address Range; also linux-socfpga
 *     arch/arm/boot/dts/intel/socfpga/socfpga.dtsi:785 sram@ffff0000,
 *     reg = <0xffff0000 0x10000>).
 *   - Kernel, vectors and ISRs stay inside 0xFFFF0000-0xFFFFFCFF. The top
 *     768 B (0xFFFFFD00-0xFFFFFFFF) are deliberately left out of the image:
 *     an overrun hits a hole and faults instead of silently overwriting the
 *     OCRAM top.
 *
 *  0xFFFF0000  .text.boot     _start, WFE/GO handshake
 *  0xFFFF0400  .vectors       VBAR (32-byte aligned per the A9)
 *  0xFFFF0800  .text .rodata .data .bss ...
 *  ...
 *  0xFFFFFCC0  __go_word      4 B, written by Core 0 before SEV
 *  0xFFFFFCFF  end of the permitted window
 *  0xFFFFFD00  guard, outside the image
 *
 * The stack is not an output section: __stack_top is fixed at 0xFFFFFC00 and
 * the stack grows down towards .bss. The ASSERT below guarantees at least
 * 4 KiB of headroom, so a stack overflow fails the link instead of corrupting
 * the heap at run time.
 */
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)

MEMORY
{
    /* 0xFD00 bytes = 64 KiB minus the 768 B guard at the top. */
    OCRAM (rwx) : ORIGIN = 0xFFFF0000, LENGTH = 0xFD00
}

__go_word   = 0xFFFFFCC0;   /* CORE1_GO_WORD_ADDR, see core1_boot.h        */
__go_magic  = 0x434F5245;   /* 'CORE' - CORE1_GO_MAGIC                     */
__stack_top = 0xFFFFFC00;
__vectors_start = 0xFFFF0400;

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

    /* Nothing may be emitted past the end of the 0xFD00 window. */
    ASSERT(__image_end <= 0xFFFFFCC0, "Core 1 image runs into the GO word / guard")
    ASSERT(__bss_end <= __stack_top - 0x1000, "OCRAM: less than 4 KiB left for the stack")
    ASSERT((__vectors_start & 0x1F) == 0, "VBAR must be 32-byte aligned")

    /DISCARD/ : {
        *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.note*)
    }
}
