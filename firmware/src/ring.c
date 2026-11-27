/* ring.c */
#include "ring.h"

#include <stddef.h>

void ring_init(ring_t *r)
{
    if (r == NULL) {
        return;
    }
    r->head    = 0u;
    r->tail    = 0u;
    r->dropped = 0u;
}

uint32_t ring_count(const ring_t *r)
{
    return r->head - r->tail;   /* unsigned wrap-around is intended */
}

int ring_push(ring_t *r, const acq_sample_t *s)
{
    const uint32_t head = r->head;

    if ((head - r->tail) >= RING_CAPACITY) {
        r->dropped = r->dropped + 1u;
        return 0;
    }
    r->buf[head & (RING_CAPACITY - 1u)] = *s;
    POXI_MEMORY_BARRIER();      /* data visible before the index moves */
    r->head = head + 1u;
    return 1;
}

int ring_pop(ring_t *r, acq_sample_t *s)
{
    const uint32_t tail = r->tail;

    if (r->head == tail) {
        return 0;
    }
    POXI_MEMORY_BARRIER();
    *s = r->buf[tail & (RING_CAPACITY - 1u)];
    POXI_MEMORY_BARRIER();      /* copy done before the slot is released */
    r->tail = tail + 1u;
    return 1;
}
