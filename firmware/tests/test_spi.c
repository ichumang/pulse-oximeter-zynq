/* test_spi.c - SPI access layer against the register model. */ 
#include <stddef.h>

#include "fake_poxi.h"
#include "poxi_regs.h"
#include "poxi_spi.h"
#include "tinytest.h"

/* The prototype's wait loop, as printed in the report appendix (with the
 * missing semicolon added). Returns the number of iterations it ran. */
static unsigned prototype_wait_iterations(const volatile unsigned *spi_done)
{
    unsigned wait = 0u;
    do {
        wait++;
    } while ((*spi_done == 0u) && (wait > 1000000u));
    return wait;
}

void test_spi(void)
{
    fake_poxi_t f;
    poxi_bus_t bus;
    uint32_t rx = 0u;
    volatile unsigned never_done = 0u;

    fake_poxi_init(&f, &bus);
    TT_CHECK("SWR-05", poxi_check_id(&bus) == POXI_OK);
    f.id = 0xDEADBEEFu;
    TT_CHECK("SWR-05", poxi_check_id(&bus) == POXI_E_HW);
    f.id = POXI_ID_VALUE;

    /* normal ADC transfer: mode (1,1), 16 bit */
    f.adc_value = 0x0ABCu;
    TT_CHECK("SWR-04", poxi_spi_xfer(&bus, POXI_DEV_ADC, 0x2100u, &rx, 100u) == POXI_OK);
    TT_CHECK("SWR-04", rx == 0x0ABCu);
    TT_CHECK("SWR-04", f.log[0].ctrl == (POXI_CTRL_DEV_ADC | POXI_CTRL_CPOL | POXI_CTRL_CPHA));
    TT_CHECK("SWR-04", f.log[0].tx == 0x2100u);

    /* DAC: 24 bit, mode (1,0) */
    TT_CHECK("SWR-04", poxi_spi_xfer(&bus, POXI_DEV_DAC, 0x380001u, NULL, 100u) == POXI_OK);
    TT_CHECK("SWR-04", f.log[1].ctrl == (POXI_CTRL_DEV_DAC | POXI_CTRL_CPOL | POXI_CTRL_LEN24));

    /* PGA: 16 bit, mode (1,1) */
    TT_CHECK("SWR-04", poxi_spi_xfer(&bus, POXI_DEV_PGA, 0x4001u, NULL, 100u) == POXI_OK);
    TT_CHECK("SWR-04", f.log[2].ctrl == (POXI_CTRL_DEV_PGA | POXI_CTRL_CPOL | POXI_CTRL_CPHA));

    /* the function waits for completion: it read STATUS until BUSY cleared */
    f.xfer_polls = 20u;
    TT_CHECK("SWR-05", poxi_spi_xfer(&bus, POXI_DEV_ADC, 0x2100u, &rx, 100u) == POXI_OK);
    TT_CHECK("SWR-05", (f.status & POXI_ST_BUSY) == 0u);

    /* transfer never finishes -> timeout, not a silent return */
    f.hang = 1;
    TT_CHECK("SWR-05", poxi_spi_xfer(&bus, POXI_DEV_ADC, 0x2100u, &rx, 50u) == POXI_E_TIMEOUT);
    /* still busy -> next request is refused instead of overwriting TXDATA */
    TT_CHECK("SWR-05", poxi_spi_xfer(&bus, POXI_DEV_ADC, 0x2100u, &rx, 50u) == POXI_E_BUSY);
    f.hang = 0;
    f.status = 0u;

    /* overrun flag reported by the hardware is surfaced and cleared */
    f.xfer_polls = 3u;
    f.status = POXI_ST_OVERRUN;
    TT_CHECK("SWR-05", poxi_spi_xfer(&bus, POXI_DEV_ADC, 0x2100u, &rx, 50u) == POXI_E_HW);
    TT_CHECK("SWR-05", (f.status & POXI_ST_OVERRUN) == 0u);

    /* parameter checks */
    TT_CHECK("SWR-05", poxi_spi_xfer(NULL, POXI_DEV_ADC, 0u, &rx, 50u) == POXI_E_PARAM);
    TT_CHECK("SWR-05", poxi_spi_xfer(&bus, POXI_DEV_COUNT, 0u, &rx, 50u) == POXI_E_PARAM);
    TT_CHECK("SWR-05", poxi_spi_xfer(&bus, POXI_DEV_ADC, 0u, &rx, 0u) == POXI_E_PARAM);

    /* LED register: only single-LED states are accepted */
    TT_CHECK("SWR-02", poxi_led_set(&bus, POXI_LED_RED) == POXI_OK);
    TT_CHECK("SWR-02", fake_poxi_led_out(&f) == POXI_LED_RED);
    TT_CHECK("SWR-02", poxi_led_set(&bus, POXI_LED_RED | POXI_LED_IR) == POXI_E_PARAM);
    TT_CHECK("SWR-02", fake_poxi_led_out(&f) == POXI_LED_OFF);

    /* PR-01: the prototype loop exits after one iteration although SPI is
     * not done - it never waits. */
    TT_CHECK("PR-01", prototype_wait_iterations(&never_done) == 1u);
}
