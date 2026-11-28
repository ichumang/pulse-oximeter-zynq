/* test_frontend.c - bring-up sequence, ISR behaviour, fault reaction. */ 
#include "afe_devices.h"
#include "fake_poxi.h"
#include "frontend.h"
#include "poxi_regs.h"
#include "tinytest.h"

void test_frontend(void)
{
    fake_poxi_t f;
    poxi_bus_t bus;
    ring_t ring;
    frontend_t fe;
    frontend_cfg_t cfg = { 0x300u, 0x280u, 1u };
    acq_sample_t s;
    uint32_t i;
    int order_ok;
    static const uint32_t k_init[8] = {
        0x280000u, 0x20000Fu, 0x300000u, 0x380001u,
        0x182800u, 0x193000u, 0x1A0000u, 0x1B0000u
    };

    fake_poxi_init(&f, &bus);
    ring_init(&ring);
    TT_CHECK("SWR-03", frontend_init(&fe, &bus, &ring, &cfg) == POXI_OK);
    TT_CHECK("SWR-03", f.log_n == 10u);
    order_ok = 1;
    for (i = 0u; i < 8u; i++) {
        order_ok &= (f.log[i].dev == 1u) && (f.log[i].tx == k_init[i]);
    }
    TT_CHECK("SWR-03", order_ok == 1);
    TT_CHECK("SWR-03", f.log[8].dev == 2u && f.log[8].tx == 0x4001u);
    TT_CHECK("SWR-03", f.log[9].dev == 3u && f.log[9].tx == 0x2100u);

    /* invalid configuration is rejected before touching the hardware */
    cfg.pga_gain_code = 9u;
    TT_CHECK("SWR-05", frontend_init(&fe, &bus, &ring, &cfg) == POXI_E_PARAM);
    cfg.pga_gain_code = 1u;

    /* 9 slots -> LED sequence and 2 samples (the first cycle only primes) */
    TT_CHECK("SWR-03", frontend_init(&fe, &bus, &ring, &cfg) == POXI_OK);
    f.adc_value = 1234u;
    frontend_slot_isr(&fe);
    TT_CHECK("SWR-01", fake_poxi_led_out(&f) == POXI_LED_RED);
    frontend_slot_isr(&fe);
    TT_CHECK("SWR-01", fake_poxi_led_out(&f) == POXI_LED_OFF);
    frontend_slot_isr(&fe);
    TT_CHECK("SWR-01", fake_poxi_led_out(&f) == POXI_LED_IR);
    for (i = 0u; i < 6u; i++) {
        frontend_slot_isr(&fe);
    }
    TT_CHECK("SWR-01", ring_count(&ring) == 2u);
    TT_CHECK("SWR-01", ring_pop(&ring, &s) == 1 && s.red == 1234u && s.ir == 1234u);
    TT_CHECK("SWR-02", (f.status & POXI_ST_LED_CONFLICT) == 0u);

    /* SPI hangs while the IR LED is on -> fault latched, LEDs off, ISR inert */
    frontend_slot_isr(&fe);
    frontend_slot_isr(&fe);
    TT_CHECK("SWR-05", fake_poxi_led_out(&f) == POXI_LED_IR);
    f.hang = 1;
    frontend_slot_isr(&fe);
    TT_CHECK("SWR-05", fe.faulted == 1u && fe.spi_errors == 1u);
    TT_CHECK("SWR-05", fake_poxi_led_out(&f) == POXI_LED_OFF);
    f.hang = 0;
    f.status = 0u;
    i = f.log_n;
    frontend_slot_isr(&fe);
    TT_CHECK("SWR-05", f.log_n == i);   /* no further bus traffic */

    /* shutdown: LEDs off, DAC three-state, ADC shutdown mode */
    TT_CHECK("SWR-18", frontend_shutdown(&fe) == POXI_OK);
    TT_CHECK("SWR-18", f.log[f.log_n - 2u].tx == 0x20003Fu);
    TT_CHECK("SWR-18", f.log[f.log_n - 1u].tx == ad7887_frame(AD7887_CTRL_SHUTDOWN));
    TT_CHECK("SWR-18", fake_poxi_led_out(&f) == POXI_LED_OFF);
}
