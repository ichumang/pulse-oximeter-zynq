/* fake_poxi.c */ 
#include "fake_poxi.h"

#include <string.h>

#include "poxi_regs.h"

static uint32_t fake_read(void *ctx, uint32_t off)
{
    fake_poxi_t *f = (fake_poxi_t *)ctx;

    switch (off) {
    case POXI_REG_CTRL:
        return f->ctrl;
    case POXI_REG_STATUS:
        if (((f->status & POXI_ST_BUSY) != 0u) && (f->hang == 0)) {
            if (f->polls_left > 0u) {
                f->polls_left--;
            }
            if (f->polls_left == 0u) {
                f->status = (f->status & ~POXI_ST_BUSY) | POXI_ST_DONE;
                f->rxdata = f->pending_rx;
                return f->status | POXI_ST_BUSY;   /* this read still saw BUSY */
            }
        }
        return f->status;
    case POXI_REG_TXDATA:
        return f->txdata;
    case POXI_REG_RXDATA:
        return f->rxdata;
    case POXI_REG_LED:
        return f->led_req;
    case POXI_REG_ID:
        return f->id;
    default:
        return 0u;
    }
}

static void fake_write(void *ctx, uint32_t off, uint32_t v)
{
    fake_poxi_t *f = (fake_poxi_t *)ctx;
    uint32_t dev;

    switch (off) {
    case POXI_REG_CTRL:
        f->ctrl = v & ~POXI_CTRL_START;
        if ((v & POXI_CTRL_START) == 0u) {
            break;
        }
        dev = (v & POXI_CTRL_DEV_MASK) >> 1;
        if ((f->status & POXI_ST_BUSY) != 0u) {
            f->status |= POXI_ST_OVERRUN;
        } else if (dev == 0u) {
            f->status |= POXI_ST_CFG_ERR;
        } else {
            f->status = (f->status | POXI_ST_BUSY) & ~POXI_ST_DONE;
            f->polls_left = f->xfer_polls;
            f->pending_rx = (dev == 3u) ? ((uint32_t)f->adc_value & 0x0FFFu) : 0u;
            if (f->log_n < FAKE_LOG_MAX) {
                f->log[f->log_n].dev  = dev;
                f->log[f->log_n].ctrl = v & ~POXI_CTRL_START;
                f->log[f->log_n].tx   = f->txdata;
                f->log_n++;
            }
        }
        break;
    case POXI_REG_STATUS:
        f->status &= ~(v & (POXI_ST_DONE | POXI_ST_ERRORS));
        break;
    case POXI_REG_TXDATA:
        f->txdata = v;
        break;
    case POXI_REG_LED:
        f->led_req = v & 3u;
        f->led_writes++;
        if (f->led_req == 3u) {
            f->status |= POXI_ST_LED_CONFLICT;
        }
        break;
    default:
        break;
    }
}

void fake_poxi_init(fake_poxi_t *f, poxi_bus_t *bus)
{
    memset(f, 0, sizeof(*f));
    f->xfer_polls = 3u;
    f->id = POXI_ID_VALUE;
    bus->read32  = fake_read;
    bus->write32 = fake_write;
    bus->ctx     = f;
}

uint32_t fake_poxi_led_out(const fake_poxi_t *f)
{
    return (f->led_req == 3u) ? 0u : f->led_req;
}
