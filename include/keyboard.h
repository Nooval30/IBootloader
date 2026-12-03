#ifndef KEYBOARD_H
#define KEYBOARD_H

/* arrows come back as values above 0xFF so they can't clash with ascii */
#define KEY_UP   0x100
#define KEY_DOWN 0x101

void keyboard_init(void);
int keyboard_empty(void);
int keyboard_pop(void);     /* -1 if the buffer is empty */

#endif
