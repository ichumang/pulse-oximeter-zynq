/* frontend.h - bring-up and per-slot service of the analog front end.
 * 
 * frontend_slot_isr() is the body of the 2 ms timer interrupt:
 *   1. read the ADC (conversion of the slot that just ended)
 *   2. advance the acquisition schedule and switch the LEDs
 *   3. queue a complete sample for the main loop
 * On any SPI error the LEDs are switched off and the front end latches a
 * fault. It does not restart by itself; that needs frontend_init().
 */
#ifndef FRONTEND_H
#define FRONTEND_H

#include <stdint.h>

#include "acq.h"
#include "poxi_spi.h"
#include "ring.h"

typedef struct {
    uint16_t red_code;        /* DAC code, red LED intensity (channel B) */
    uint16_t ir_code;         /* DAC code, IR LED intensity  (channel A) */
    uint32_t pga_gain_code;   /* MCP6S2x gain code 0..7                  */
} frontend_cfg_t;

typedef struct {
    const poxi_bus_t *bus;
    ring_t           *ring;
    acq_t             acq;
    uint32_t          spi_errors;
    volatile uint8_t  faulted;
} frontend_t;

poxi_status_t frontend_init(frontend_t *fe, const poxi_bus_t *bus, ring_t *ring,
                            const frontend_cfg_t *cfg);
void frontend_slot_isr(frontend_t *fe);
poxi_status_t frontend_shutdown(frontend_t *fe);

#endif /* FRONTEND_H */
