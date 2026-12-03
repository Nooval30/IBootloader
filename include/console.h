#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

#define COLOR_GRAY  0x07
#define COLOR_GREEN 0x0A
#define COLOR_CYAN  0x0B
#define COLOR_RED   0x0C
#define COLOR_PANIC 0x4F

void kputc(char c);
void kputs(const char *s);
void kdec(uint32_t v);
void khex(uint64_t v, int digits);
void kclear(void);
void kset_color(uint8_t c);

/* serial side of the console, handy for headless qemu */
void serial_init(void);
void serial_irq_enable(void);
int serial_getc(void);      /* -1 when there's nothing to read */

#endif
