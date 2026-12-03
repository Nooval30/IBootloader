OUTPUT_FORMAT(elf32-i386)
ENTRY(kmain)

SECTIONS
{
    . = 0x10000;

    /* stage 2 looks for the magic at KERNEL_BASE and reads the entry address
     * from KERNEL_BASE + 4. keep these two in sync with boot_info.h. */
    .header : { LONG(0x4C4E524B) LONG(kmain) }

    .text   : { *(.text.kmain) *(.text*) }
    .rodata : { *(.rodata*) }
    .data   : { *(.data*) *(.bss*) *(COMMON) }

    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
