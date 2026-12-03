/* 80x25 VGA text console, also mirrored to COM1 so `make run-nogui` works. */
#include "console.h"
#include "io.h"

#define VGA  ((volatile uint16_t *)0xB8000)
#define COM1 0x3F8

/* start halfway down the screen so the bootloader's messages stay visible */
static int cx = 0, cy = 14;
static uint8_t col = COLOR_GRAY;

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

/* 115200 8N1, no flow control */
void serial_init(void)
{
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0x01);       /* enable the fifo but don't clear it, stage2
                                 * may already have queued some input for us */
    outb(COM1 + 4, 0x0B);
}

int serial_getc(void)
{
    if (!(inb(COM1 + 5) & 0x01))
        return -1;
    return inb(COM1);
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
