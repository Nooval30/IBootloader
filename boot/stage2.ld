OUTPUT_FORMAT(elf32-i386)
ENTRY(_start)

SECTIONS
{
    . = 0x7E00;

    .text   : { *(.entry) *(.text*) }
    .rodata : { *(.rodata*) }

    /* .bss goes into .data on purpose: the output is a flat binary and nothing
     * clears bss for us, so keeping it in .data makes it part of the image. */
    .data   : { *(.data*) *(.bss*) *(COMMON) }

    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
