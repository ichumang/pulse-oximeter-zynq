/* ring.h - single-producer / single-consumer queue of acq_sample_t.
 * 
 * Producer: timer interrupt. Consumer: main loop. No locks; each index is
 * written by exactly one side. A full queue drops the new sample and counts
 * it, so the interrupt never blocks.
 */
#ifndef RING_H
#define RING_H

#include <stdint.h>

#include "acq.h"

#define RING_CAPACITY 64u   /* power of two, 0.5 s of samples at 125 Hz */

#ifndef POXI_MEMORY_BARRIER
#define POXI_MEMORY_BARRIER() __sync_synchronize()
#endif

typedef struct {
    acq_sample_t buf[RING_CAPACITY];
    volatile uint32_t head;      /* written by producer only */
    volatile uint32_t tail;      /* written by consumer only */
    volatile uint32_t dropped;   /* written by producer only */
} ring_t;

void ring_init(ring_t *r);
int ring_push(ring_t *r, const acq_sample_t *s);
int ring_pop(ring_t *r, acq_sample_t *s);
uint32_t ring_count(const ring_t *r);

#endif /* RING_H */
