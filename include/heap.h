#ifndef HEAP_H
#define HEAP_H

#include <stdint.h>

/* 4 MiB is way more than the shell will ever need */
#define HEAP_FRAMES 1024u

void heap_init(void *base, uint32_t size);
void *kmalloc(uint32_t n);
void kfree(void *p);
void heap_stats(uint32_t *used, uint32_t *freeb, uint32_t *blocks);

#endif
