/* a small first-fit heap. every block has a 16 byte header in front of it,
 * so keep allocations 16 byte aligned and splitting stays cheap. */
#include "heap.h"

struct blk {
    uint32_t size;
    uint32_t free;
    struct blk *next;
    struct blk *prev;
};

static struct blk *head;
static uint32_t heap_lo, heap_hi;

void heap_init(void *base, uint32_t size)
{
    head = (struct blk *)base;
    head->size = size - sizeof(struct blk);
    head->free = 1;
    head->next = head->prev = 0;

    heap_lo = (uint32_t)base;
    heap_hi = heap_lo + size;
}

void *kmalloc(uint32_t n)
{
    if (!head)
        return 0;

    n = (n + 15) & ~15u;
    if (!n)
        n = 16;

    for (struct blk *b = head; b; b = b->next) {
        if (!b->free || b->size < n)
            continue;

        /* only split when the leftover chunk can hold a header + something
         * useful, otherwise we'd just litter the heap with tiny fragments */
        if (b->size >= n + sizeof(struct blk) + 16) {
            struct blk *nb = (struct blk *)((uint8_t *)(b + 1) + n);
            nb->size = b->size - n - sizeof(struct blk);
            nb->free = 1;
            nb->next = b->next;
            nb->prev = b;
            if (b->next)
                b->next->prev = nb;
            b->next = nb;
            b->size = n;
        }

        b->free = 0;
        return b + 1;
    }

    return 0;
}

void kfree(void *p)
{
    if (!p || (uint32_t)p <= heap_lo || (uint32_t)p >= heap_hi)
        return;

    struct blk *b = (struct blk *)p - 1;
    if (b->free)
        return;     /* double free, ignore */

    b->free = 1;

    if (b->next && b->next->free) {
        b->size += sizeof(struct blk) + b->next->size;
        b->next = b->next->next;
        if (b->next)
            b->next->prev = b;
    }

    if (b->prev && b->prev->free) {
        b->prev->size += sizeof(struct blk) + b->size;
        b->prev->next = b->next;
        if (b->next)
            b->next->prev = b->prev;
    }
}

void heap_stats(uint32_t *used, uint32_t *freeb, uint32_t *blocks)
{
    *used = *freeb = *blocks = 0;

    for (struct blk *b = head; b; b = b->next) {
        (*blocks)++;
        if (b->free)
            *freeb += b->size;
        else
            *used += b->size;
    }
}
