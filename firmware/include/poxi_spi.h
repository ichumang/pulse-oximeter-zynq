/* poxi_spi.h - register-level access to the SPI front end.
 * 
 * All hardware access goes through poxi_bus_t, so the same code runs on the
 * Zynq (memory-mapped AXI) and on a host PC against a register model.
 */
#ifndef POXI_SPI_H
#define POXI_SPI_H

#include <stdint.h>

typedef enum {
    POXI_OK = 0,
    POXI_E_PARAM,
    POXI_E_BUSY,
    POXI_E_TIMEOUT,
    POXI_E_HW
} poxi_status_t;

typedef struct {
    uint32_t (*read32)(void *ctx, uint32_t offset);
    void (*write32)(void *ctx, uint32_t offset, uint32_t value);
    void *ctx;
} poxi_bus_t;

typedef enum {
    POXI_DEV_DAC = 0,   /* AD5624R, 24 bit */
    POXI_DEV_PGA,       /* MCP6S2x, 16 bit */
    POXI_DEV_ADC,       /* AD7887,  16 bit */
    POXI_DEV_COUNT
} poxi_dev_t;

/* Status polls before a transfer is declared lost. One frame takes at most
 * 27 us at 1 MHz SCLK; 1000 AXI reads are well above that on a Zynq-7000.
 * This bound is an assumption, not a measurement on hardware. */
#define POXI_SPI_MAX_POLLS 1000u

poxi_status_t poxi_check_id(const poxi_bus_t *bus);

/* One complete SPI frame. Waits for completion, checks the error flags and
 * returns the received word through rx (may be NULL). */
poxi_status_t poxi_spi_xfer(const poxi_bus_t *bus, poxi_dev_t dev,
                            uint32_t tx, uint32_t *rx, uint32_t max_polls);

/* led_bits: POXI_LED_OFF, POXI_LED_RED or POXI_LED_IR. */
poxi_status_t poxi_led_set(const poxi_bus_t *bus, uint32_t led_bits);

#endif /* POXI_SPI_H */
