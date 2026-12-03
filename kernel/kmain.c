/* kmain. bring the pieces up one by one then hand control to the shell. */
#include "bootinfo.h"
#include "console.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "timer.h"
#include "keyboard.h"
#include "pmm.h"
#include "heap.h"
#include "shell.h"

boot_info_t g_boot_info;
int g_boot_valid;

/* kernel.ld patched the magic + entry address into the header at KERNEL_BASE,
 * this is the function it jumps to. the section attribute keeps kmain first
 * so the header lands at a known spot. */
__attribute__((section(".text.kmain")))
void kmain(boot_info_t *bi)
{
    if (bi && bi->magic == BOOTINFO_MAGIC) {
        g_boot_info = *bi;
        g_boot_valid = 1;
    }

    serial_init();
    gdt_init();
    idt_init();
    pic_init();
    serial_irq_enable();
    timer_init(100);
    keyboard_init();

    if (g_boot_valid && pmm_init((e820_entry_t *)g_boot_info.mmap_addr, g_boot_info.mmap_count)) {
        uint32_t hp = pmm_alloc_contig(HEAP_FRAMES);
        if (hp)
            heap_init((void *)hp, HEAP_FRAMES * FRAME_SIZE);
    }

    kset_color(COLOR_GREEN);
    kputs("\n>>> Kernel up: GDT, IDT, timer, keyboard, memory. Type 'help'. <<<\n");
    kset_color(COLOR_GRAY);

    shell_run();
}
