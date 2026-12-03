#ifndef IDT_H
#define IDT_H

#include <stdint.h>

/* the bits of the interrupt stack frame we actually look at */
struct int_frame {
    uint32_t eip, cs, eflags;
};

void idt_init(void);
void idt_set_gate(int n, void (*handler)(void));

#endif
