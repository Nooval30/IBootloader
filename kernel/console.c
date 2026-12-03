/* 80x25 VGA text console, also mirrored to COM1 so `make run-nogui` works. */
#include "console.h"
#include "io.h"
#include "idt.h"
#include "pic.h"

#define VGA  ((volatile uint16_t *)0xB8000)
#define COM1 0x3F8

/* start halfway down the screen so the bootloader's messages stay visible */
static int cx = 0, cy = 14;
static uint8_t col = COLOR_GRAY;

/* serial rx ring. irq4 fills it, serial_getc() drains it. */
static volatile uint8_t rxbuf[256];
static volatile uint8_t rx_head, rx_tail;

static void cursor_update(void)
{
    uint16_t pos = (uint16_t)(cy * 80 + cx);
    outb(0x3D4, 0x0F);
    outb(0x3D5, pos & 0xFF);
    outb(0x3D4, 0x0E);
    outb(0x3D5, pos >> 8);
}

static void ser(char c)
{
    while (!(inb(COM1 + 5) & 0x20))
        ;
    outb(COM1, (uint8_t)c);
}

void serial_init(void)
{
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x01);       /* divisor 1 = 115200 baud */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);       /* 8n1 */
    outb(COM1 + 2, 0xC7);       /* fifo on, clear both ends */
    outb(COM1 + 4, 0x0B);
}

static void __attribute__((interrupt)) irq4(struct int_frame *f)
{
    (void)f;

    for (;;) {
        uint8_t lsr = inb(COM1 + 5);
        if (!(lsr & 0x01) || lsr == 0xFF)   /* 0xFF means no uart at all */
            break;

        uint8_t b = inb(COM1);
        uint8_t n = (uint8_t)(rx_head + 1);
        if (n != rx_tail) {
            rxbuf[rx_head] = b;
            rx_head = n;
        }
    }

    pic_eoi(4);
}

void serial_irq_enable(void)
{
    outb(COM1 + 1, 0x01);       /* rx data available */
    idt_set_gate(0x24, (void (*)(void))irq4);
    pic_unmask(4);
}

int serial_getc(void)
{
    if (rx_head != rx_tail) {
        int c = rxbuf[rx_tail];
        rx_tail = (uint8_t)(rx_tail + 1);
        return c;
    }

    /* irq should have grabbed it, but polling still works if it's disabled */
    uint8_t lsr = inb(COM1 + 5);
    if ((lsr & 0x01) && lsr != 0xFF)
        return inb(COM1);
    return -1;
}

static void scroll(void)
{
    for (int i = 0; i < 80 * 24; i++)
        VGA[i] = VGA[i + 80];
    for (int i = 0; i < 80; i++)
        VGA[80 * 24 + i] = (uint16_t)(col << 8) | ' ';
    cy = 24;
}

void kset_color(uint8_t c)
{
    col = c;
}

void kputc(char c)
{
    if (c == '\n') {
        ser('\r');
        ser('\n');
        cx = 0;
        cy++;
    } else if (c == '\b') {
        if (cx > 0) {
            cx--;
            VGA[cy * 80 + cx] = (uint16_t)(col << 8) | ' ';
            ser('\b');
            ser(' ');
            ser('\b');
        }
    } else {
        ser(c);
        VGA[cy * 80 + cx] = (uint16_t)(col << 8) | (uint8_t)c;
        if (++cx >= 80) {
            cx = 0;
            cy++;
        }
    }

    if (cy >= 25)
        scroll();
    cursor_update();
}

void kputs(const char *s)
{
    while (*s)
        kputc(*s++);
}

void kclear(void)
{
    for (int i = 0; i < 80 * 25; i++)
        VGA[i] = (uint16_t)(COLOR_GRAY << 8) | ' ';
    cx = cy = 0;
    cursor_update();
}

void kdec(uint32_t v)
{
    char b[11];
    int i = 0;

    if (!v) {
        kputc('0');
        return;
    }
    while (v) {
        b[i++] = (char)('0' + v % 10);
        v /= 10;
    }
    while (i)
        kputc(b[--i]);
}

void khex(uint64_t v, int digits)
{
    static const char h[] = "0123456789ABCDEF";

    kputs("0x");
    for (int i = (digits - 1) * 4; i >= 0; i -= 4)
        kputc(h[(v >> i) & 0xF]);
}
