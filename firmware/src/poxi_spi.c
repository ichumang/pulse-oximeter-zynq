/* poxi_spi.c */
#include "poxi_spi.h"

#include <stddef.h>

#include "poxi_regs.h"

/* SPI mode per device, from the datasheet edge descriptions:
 *   AD5624R latches DIN on the falling SCLK edge        -> CPOL 1, CPHA 0
 *   MCP6S2x latches SI on the rising edge, modes (0,0)/(1,1)  -> CPOL 1, CPHA 1
 *   AD7887  latches DIN on the rising edge and drives
 *           DOUT on the falling edge                     -> CPOL 1, CPHA 1
 * The prototype ran the AD7887 in (1,0); see docs/prototype-review.md. */
static const uint32_t k_dev_ctrl[POXI_DEV_COUNT] = {
    POXI_CTRL_DEV_DAC | POXI_CTRL_CPOL | POXI_CTRL_LEN24,
    POXI_CTRL_DEV_PGA | POXI_CTRL_CPOL | POXI_CTRL_CPHA,
    POXI_CTRL_DEV_ADC | POXI_CTRL_CPOL | POXI_CTRL_CPHA
};

static int bus_ok(const poxi_bus_t *bus)
{
    return (bus != NULL) && (bus->read32 != NULL) && (bus->write32 != NULL);
}

poxi_status_t poxi_check_id(const poxi_bus_t *bus)
{
    if (!bus_ok(bus)) {
        return POXI_E_PARAM;
    }
    return (bus->read32(bus->ctx, POXI_REG_ID) == POXI_ID_VALUE) ? POXI_OK : POXI_E_HW;
}

poxi_status_t poxi_spi_xfer(const poxi_bus_t *bus, poxi_dev_t dev,
                            uint32_t tx, uint32_t *rx, uint32_t max_polls)
{
    uint32_t status;
    uint32_t polls = 0u;

    if (!bus_ok(bus) || ((unsigned)dev >= (unsigned)POXI_DEV_COUNT) || (max_polls == 0u)) {
        return POXI_E_PARAM;
    }

    status = bus->read32(bus->ctx, POXI_REG_STATUS);
    if ((status & POXI_ST_BUSY) != 0u) {
        return POXI_E_BUSY;
    }

    bus->write32(bus->ctx, POXI_REG_TXDATA, tx);
    bus->write32(bus->ctx, POXI_REG_CTRL, k_dev_ctrl[dev] | POXI_CTRL_START);

    do {
        status = bus->read32(bus->ctx, POXI_REG_STATUS);
        polls++;
    } while (((status & POXI_ST_BUSY) != 0u) && (polls < max_polls));

    if ((status & POXI_ST_BUSY) != 0u) {
        return POXI_E_TIMEOUT;
    }
    if ((status & (POXI_ST_OVERRUN | POXI_ST_CFG_ERR)) != 0u) {
        bus->write32(bus->ctx, POXI_REG_STATUS, POXI_ST_OVERRUN | POXI_ST_CFG_ERR);
        return POXI_E_HW;
    }
    if ((status & POXI_ST_DONE) == 0u) {
        return POXI_E_HW;
    }
    if (rx != NULL) {
        *rx = bus->read32(bus->ctx, POXI_REG_RXDATA);
    }
    return POXI_OK;
}

poxi_status_t poxi_led_set(const poxi_bus_t *bus, uint32_t led_bits)
{
    if (!bus_ok(bus)) {
        return POXI_E_PARAM;
    }
    if ((led_bits != POXI_LED_OFF) && (led_bits != POXI_LED_RED) && (led_bits != POXI_LED_IR)) {
        bus->write32(bus->ctx, POXI_REG_LED, POXI_LED_OFF);
        return POXI_E_PARAM;
    }
    bus->write32(bus->ctx, POXI_REG_LED, led_bits);
    return POXI_OK;
}
