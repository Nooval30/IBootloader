#ifndef PIC_H
#define PIC_H

#include <stdint.h>

void pic_init(void);
void pic_unmask(uint8_t irq);
void pic_eoi(uint8_t irq);      /* don't forget this at the end of an irq handler */

#endif
