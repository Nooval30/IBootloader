/* PS/2 keyboard on IRQ1. assumes scancode set 1 (which is what qemu and most
 * BIOSes leave us with). XXX set 2 hardware will look like garbage here. */
#include "keyboard.h"
#include "idt.h"
#include "pic.h"
#include "io.h"

/* scancode -> ascii. the \0 holes are keys we don't bother mapping. */
static const char km_lo[] =
    "\0\0" "1234567890-=" "\b\t"
    "qwertyuiop[]" "\n\0"
    "asdfghjkl;'" "`\0" "\\"
    "zxcvbnm,./" "\0*\0 ";

static const char km_up[] =
    "\0\0" "!@#$%^&*()_+" "\b\t"
    "QWERTYUIOP{}" "\n\0"
    "ASDFGHJKL:\"" "~\0" "|"
    "ZXCVBNM<>?" "\0*\0 ";

/* 256 entry ring buffer. head/tail are uint8_t so they wrap on their own. */
static volatile uint16_t buf[256];
static volatile uint8_t head, tail;
static int shift, caps, ext;

static void push(int c)
{
    uint8_t n = (uint8_t)(head + 1);
    if (n != tail) {
        buf[head] = (uint16_t)c;
        head = n;
    }
}

static void __attribute__((interrupt)) irq1(struct int_frame *f)
{
    (void)f;
    uint8_t sc = inb(0x60);

    if (sc == 0xE0) {
        ext = 1;
    } else if (ext) {
        ext = 0;
        if (sc == 0x48)
            push(KEY_UP);
        else if (sc == 0x50)
            push(KEY_DOWN);
        /* everything else prefixed with 0xE0 (and all releases) is ignored */
    } else if (sc == 0x2A || sc == 0x36) {
        shift = 1;
    } else if (sc == 0xAA || sc == 0xB6) {
        shift = 0;
    } else if (sc == 0x3A) {
        caps ^= 1;
    } else if (!(sc & 0x80) && sc < sizeof(km_lo) - 1) {
        char c = shift ? km_up[sc] : km_lo[sc];
        if (caps && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
            c ^= 0x20;
        if (c && c != '\t')
            push(c);
    }

    pic_eoi(1);
}

void keyboard_init(void)
{
    idt_set_gate(0x21, (void (*)(void))irq1);
    pic_unmask(1);
}

int keyboard_empty(void)
{
    return head == tail;
}

int keyboard_pop(void)
{
    if (head == tail)
        return -1;

    int c = buf[tail];
    tail = (uint8_t)(tail + 1);
    return c;
}
