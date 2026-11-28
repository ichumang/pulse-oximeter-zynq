/* fake_poxi.h - register-level model of the poxi_regs peripheral for host
 * tests. Behaviour follows hw/rtl/poxi_regs.vhd: BUSY for a few status
 * polls after START, OVERRUN on START while busy, CFG_ERR on DEV = 00,
 * LED interlock. Fault injection: 'hang' keeps BUSY set forever. 
 */
#ifndef FAKE_POXI_H
#define FAKE_POXI_H

#include <stdint.h>

#include "poxi_spi.h"

#define FAKE_LOG_MAX 64u

typedef struct {
    uint32_t dev;     /* CTRL DEV field: 1 DAC, 2 PGA, 3 ADC */
    uint32_t ctrl;    /* CTRL value without START            */
    uint32_t tx;
} fake_frame_t;

typedef struct {
    uint32_t ctrl;
    uint32_t status;
    uint32_t txdata;
    uint32_t rxdata;
    uint32_t led_req;
    uint32_t polls_left;
    uint32_t xfer_polls;   /* status reads a transfer takes, default 3 */
    uint32_t pending_rx;
    uint16_t adc_value;    /* 12-bit code the ADC returns              */
    int      hang;
    uint32_t id;
    fake_frame_t log[FAKE_LOG_MAX];
    uint32_t log_n;
    uint32_t led_writes;
} fake_poxi_t;

void fake_poxi_init(fake_poxi_t *f, poxi_bus_t *bus);
uint32_t fake_poxi_led_out(const fake_poxi_t *f);   /* after interlock */

#endif /* FAKE_POXI_H */
