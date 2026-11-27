/* acq.c */
#include "acq.h"

#include <stddef.h>

static int at_high_rail(uint16_t code)
{
    return code >= (ACQ_ADC_MAX - ACQ_RAIL_MARGIN);
}

static int at_low_rail(uint16_t code)
{
    return code <= ACQ_RAIL_MARGIN;
}

void acq_init(acq_t *a)
{
    if (a == NULL) {
        return;
    }
    a->slot     = (uint8_t)(ACQ_SLOTS - 1u);   /* LEDs are off after reset */
    a->primed   = 0u;
    a->flags    = 0u;
    a->red      = 0u;
    a->dark_red = 0u;
    a->ir       = 0u;
    a->seq      = 0u;
}

acq_led_t acq_tick(acq_t *a, uint16_t adc_code, acq_sample_t *out, int *ready)
{
    const uint16_t code = (uint16_t)(adc_code & ACQ_ADC_MAX);

    if (ready != NULL) {
        *ready = 0;
    }
    if (a == NULL) {
        return ACQ_LED_OFF;
    }

    switch (a->slot) {
    case 0u:
        a->red    = code;
        a->primed = 1u;
        if (at_high_rail(code) || at_low_rail(code)) {
            a->flags = (uint8_t)(a->flags | ACQ_FLAG_SAT_RED);
        }
        break;
    case 1u:
        a->dark_red = code;
        if (at_high_rail(code)) {
            a->flags = (uint8_t)(a->flags | ACQ_FLAG_SAT_DARK);
        }
        break;
    case 2u:
        a->ir = code;
        if (at_high_rail(code) || at_low_rail(code)) {
            a->flags = (uint8_t)(a->flags | ACQ_FLAG_SAT_IR);
        }
        break;
    default:
        if (at_high_rail(code)) {
            a->flags = (uint8_t)(a->flags | ACQ_FLAG_SAT_DARK);
        }
        if ((a->primed != 0u) && (out != NULL) && (ready != NULL)) {
            out->seq      = a->seq;
            out->red      = a->red;
            out->ir       = a->ir;
            out->dark_red = a->dark_red;
            out->dark_ir  = code;
            out->flags    = a->flags;
            *ready        = 1;
            a->seq++;
        }
        a->flags = 0u;
        break;
    }

    a->slot = (uint8_t)((a->slot + 1u) % ACQ_SLOTS);
    if (a->slot == 0u) {
        return ACQ_LED_RED;
    }
    if (a->slot == 2u) {
        return ACQ_LED_IR;
    }
    return ACQ_LED_OFF;
}
