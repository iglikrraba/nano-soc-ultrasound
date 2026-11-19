/*
 * core1_stub.ld - link the immutable release stub at 0xFFFFFE00.
 *
 * The stub is a separate image from core1.elf on purpose: U-Boot places it in
 * the top 512 B of OCRAM and never updates it, while the Linux loader owns
 * 0xFFFF0000-0xFFFFFBFF. The two ranges must not touch.
 */
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_core1_stub)

MEMORY
{
    STUB (rwx) : ORIGIN = 0xFFFFFE00, LENGTH = 0x200
}

SECTIONS
{
    .text : {
        KEEP(*(.text.stub))
    } > STUB

    /DISCARD/ : {
        *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.note*)
    }
}

ASSERT(_core1_stub == 0xFFFFFE00, "stub entry must be OCRAM top - 512")
ASSERT(SIZEOF(.text) <= 0x200, "stub does not fit the top 512 B of OCRAM")
