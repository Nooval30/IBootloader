/* 8259 PIC. remap it out of the way of the CPU exception vectors, then we can
 * mask/unmask lines as drivers come up. */
#include "pic.h"
#include "io.h"

static uint8_t mask_master = 0xFF, mask_slave = 0xFF;

void pic_init(void)
{
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20);       /* master irqs -> 0x20..0x27 */
    outb(0xA1, 0x28);       /* slave irqs  -> 0x28..0x2F */
    outb(0x21, 0x04);       /* slave is wired to master irq2 */
    outb(0xA1, 0x02);
    outb(0x21, 0x01);       /* 8086 mode */
    outb(0xA1, 0x01);
    outb(0x21, mask_master);
    outb(0xA1, mask_slave);
}

void pic_unmask(uint8_t irq)
{
    if (irq < 8) {
        mask_master &= (uint8_t)~(1u << irq);
        outb(0x21, mask_master);
    } else {
        mask_slave &= (uint8_t)~(1u << (irq - 8));
        mask_master &= (uint8_t)~(1u << 2);
        outb(0x21, mask_master);
        outb(0xA1, mask_slave);
    }
}

void pic_eoi(uint8_t irq)
{
    if (irq >= 8)
        outb(0xA0, 0x20);
    outb(0x20, 0x20);
}
