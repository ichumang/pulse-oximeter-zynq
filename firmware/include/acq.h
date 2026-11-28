/* acq.h - LED / ADC acquisition schedule. 
 *
 * Called once per 2 ms slot from the timer interrupt. Four slots form one
 * cycle, so every channel is sampled at 125 Hz:
 *
 *   slot 0  RED on   -> sampled at the end of the slot
 *   slot 1  dark     -> ambient level after the red pulse
 *   slot 2  IR on
 *   slot 3  dark     -> ambient level after the IR pulse
 *
 * acq_tick() receives the ADC code of the slot that has just ended and
 * returns the LED state for the next slot. It never returns a state with
 * both LEDs on (the hardware also blocks that).
 */
#ifndef ACQ_H
#define ACQ_H

#include <stdint.h>

#include "poxi_types.h"   /* acq_sample_t, ACQ_FLAG_* */

#define ACQ_SLOTS        4u
#define ACQ_ADC_MAX      4095u
#define ACQ_RAIL_MARGIN  16u

typedef enum {
    ACQ_LED_OFF = 0,
    ACQ_LED_RED,
    ACQ_LED_IR
} acq_led_t;

typedef struct {
    uint8_t  slot;       /* slot currently being exposed */
    uint8_t  primed;
    uint8_t  flags;
    uint16_t red;
    uint16_t dark_red;
    uint16_t ir;
    uint32_t seq;
} acq_t;

void acq_init(acq_t *a);
acq_led_t acq_tick(acq_t *a, uint16_t adc_code, acq_sample_t *out, int *ready);

#endif /* ACQ_H */
