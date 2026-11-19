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
 *   - Kernel, vectors and ISRs stay inside 0xFFFF0000-0xFFFFFBFF, the window
 *     the Linux loader owns. 0xFFFFFC00 is the stack top, 0xFFFFFCC0 the GO
 *     word, and 0xFFFFFE00-0xFFFFFFFF the immutable release stub. The stub is
 *     a separate image (core1_stub.ld); the loader never writes above
 *     0xFFFFFBFF, so a runaway image cannot corrupt the release path.
 *
 *  0xFFFF0000  .text.boot     _start, WFE/GO handshake
 *  0xFFFF0400  .vectors       VBAR (32-byte aligned per the A9)
 *  0xFFFF0800  .text .rodata .data .bss ...
 *  ...
 *  0xFFFFFBFF  end of the loader window (MEMORY length 0xFC00)
 *  0xFFFFFC00  __stack_top   192 B below the GO word
 *  0xFFFFFCC0  __go_word      4 B, written by Core 0 before SEV
 *  0xFFFFFCC4  end of the permitted window
 *  0xFFFFFE00  release stub  U-Boot-owned, immutable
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
    /* 0xFC00 bytes = 64 KiB minus stack, GO word and the top 512 B stub. */
    OCRAM (rwx) : ORIGIN = 0xFFFF0000, LENGTH = 0xFC00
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

    /* Nothing may be emitted past the loader window (0xFFFF0000-0xFFFFFBFF).
     * 0xFFFFFC00 is __stack_top and 0xFFFFFCC0 the GO word; the stub sits at
     * 0xFFFFFE00, so an overrun must fail here rather than at run time. */
    ASSERT(__image_end <= 0xFFFFFC00, "Core 1 image runs past the loader window")
    ASSERT(__bss_end <= __stack_top - 0x1000, "OCRAM: less than 4 KiB left for the stack")
    ASSERT(__stack_top < 0xFFFFFCC0, "stack would grow into the GO word")
    ASSERT((__vectors_start & 0x1F) == 0, "VBAR must be 32-byte aligned")

    /DISCARD/ : {
        *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.note*)
    }
}
