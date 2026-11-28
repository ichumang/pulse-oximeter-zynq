/* test_acq_ring.c - acquisition schedule and ISR -> main queue. */
#include "acq.h"
#include "ring.h"
#include "tinytest.h" 

void test_acq(void)
{
    acq_t a;
    acq_sample_t s;
    int ready = 0;
    acq_led_t led;
    int both_on_seen = 0;
    int samples = 0;
    unsigned k;
    /* LED state expected for the slot that follows each tick */
    static const acq_led_t k_seq[4] = { ACQ_LED_RED, ACQ_LED_OFF, ACQ_LED_IR, ACQ_LED_OFF };

    acq_init(&a);

    /* first tick reads the reset (dark) slot and asks for RED; no sample yet */
    led = acq_tick(&a, 7u, &s, &ready);
    TT_CHECK("SWR-01", led == ACQ_LED_RED);
    TT_CHECK("SWR-01", ready == 0);

    /* one full cycle: RED=1000, dark=100, IR=2000, dark=110 */
    led = acq_tick(&a, 1000u, &s, &ready);
    TT_CHECK("SWR-01", led == ACQ_LED_OFF && ready == 0);
    led = acq_tick(&a, 100u, &s, &ready);
    TT_CHECK("SWR-01", led == ACQ_LED_IR && ready == 0);
    led = acq_tick(&a, 2000u, &s, &ready);
    TT_CHECK("SWR-01", led == ACQ_LED_OFF && ready == 0);
    led = acq_tick(&a, 110u, &s, &ready);
    TT_CHECK("SWR-01", led == ACQ_LED_RED && ready == 1);
    TT_CHECK("SWR-01", s.red == 1000u && s.dark_red == 100u && s.ir == 2000u && s.dark_ir == 110u);
    TT_CHECK("SWR-01", s.seq == 0u && s.flags == 0u);

    /* 400 more ticks: one sample per 4 ticks, LED sequence fixed */
    for (k = 0u; k < 400u; k++) {
        led = acq_tick(&a, 1500u, &s, &ready);
        if (led != k_seq[(k + 1u) % 4u]) {
            both_on_seen = 1;   /* any deviation from the schedule */
        }
        samples += ready;
    }
    TT_CHECK("SWR-01", samples == 100);
    TT_CHECK("SWR-02", both_on_seen == 0);
    TT_CHECK("SWR-01", s.seq == 100u);

    /* saturation flags travel with the sample */
    acq_init(&a);
    (void)acq_tick(&a, 0u, &s, &ready);
    (void)acq_tick(&a, 4095u, &s, &ready);   /* red at the high rail */
    (void)acq_tick(&a, 100u, &s, &ready);
    (void)acq_tick(&a, 3u, &s, &ready);      /* IR at the low rail   */
    (void)acq_tick(&a, 100u, &s, &ready);
    TT_CHECK("SWR-11", ready == 1);
    TT_CHECK("SWR-11", (s.flags & ACQ_FLAG_SAT_RED) != 0u && (s.flags & ACQ_FLAG_SAT_IR) != 0u);
    (void)acq_tick(&a, 1000u, &s, &ready);
    (void)acq_tick(&a, 4090u, &s, &ready);   /* ambient saturates the detector */
    (void)acq_tick(&a, 1000u, &s, &ready);
    (void)acq_tick(&a, 100u, &s, &ready);
    TT_CHECK("SWR-11", ready == 1 && s.flags == ACQ_FLAG_SAT_DARK);
}

void test_ring(void)
{
    ring_t r;
    acq_sample_t s = { 0u, 0u, 0u, 0u, 0u, 0u };
    acq_sample_t o;
    uint32_t i;
    int ok = 1;

    ring_init(&r);
    TT_CHECK("SWR-17", ring_pop(&r, &o) == 0);
    for (i = 0u; i < RING_CAPACITY; i++) {
        s.seq = i;
        ok &= ring_push(&r, &s);
    }
    TT_CHECK("SWR-17", ok == 1 && ring_count(&r) == RING_CAPACITY);
    s.seq = 999u;
    TT_CHECK("SWR-17", ring_push(&r, &s) == 0 && r.dropped == 1u);
    for (i = 0u; i < RING_CAPACITY; i++) {
        ok &= ring_pop(&r, &o) && (o.seq == i);
    }
    TT_CHECK("SWR-17", ok == 1 && ring_count(&r) == 0u);

    /* index wrap-around near UINT32_MAX */
    r.head = 0xFFFFFFF0u;
    r.tail = 0xFFFFFFF0u;
    for (i = 0u; i < 40u; i++) {
        s.seq = i;
        ok &= ring_push(&r, &s);
        ok &= ring_pop(&r, &o) && (o.seq == i);
    }
    TT_CHECK("SWR-17", ok == 1 && ring_count(&r) == 0u);
}
