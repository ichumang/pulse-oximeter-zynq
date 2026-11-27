/* frontend.c */
#include "frontend.h"

#include <stddef.h>

#include "afe_devices.h"
#include "poxi_regs.h"

static poxi_status_t dac(const poxi_bus_t *bus, uint32_t word)
{
    return poxi_spi_xfer(bus, POXI_DEV_DAC, word, NULL, POXI_SPI_MAX_POLLS);
}

poxi_status_t frontend_init(frontend_t *fe, const poxi_bus_t *bus, ring_t *ring,
                            const frontend_cfg_t *cfg)
{
    poxi_status_t st;
    size_t i;
    uint32_t words[8];

    if ((fe == NULL) || (bus == NULL) || (ring == NULL) || (cfg == NULL) ||
        (cfg->red_code > 0x0FFFu) || (cfg->ir_code > 0x0FFFu) ||
        (mcp6s2x_gain_of(cfg->pga_gain_code) == 0u)) {
        return POXI_E_PARAM;
    }
    fe->bus        = bus;
    fe->ring       = ring;
    fe->spi_errors = 0u;
    fe->faulted    = 1u;   /* stays set until bring-up completes */

    st = poxi_check_id(bus);
    if (st != POXI_OK) {
        return st;
    }
    st = poxi_led_set(bus, POXI_LED_OFF);
    if (st != POXI_OK) {
        return st;
    }

    words[0] = ad5624r_reset();
    words[1] = ad5624r_power(AD5624R_PD_NORMAL, AD5624R_ALL_CHANNELS);
    words[2] = ad5624r_ldac_pin_mode();
    words[3] = ad5624r_internal_ref(1);
    words[4] = ad5624r_set_code(AD5624R_CH_A, cfg->ir_code);
    words[5] = ad5624r_set_code(AD5624R_CH_B, cfg->red_code);
    words[6] = ad5624r_set_code(AD5624R_CH_C, 0u);
    words[7] = ad5624r_set_code(AD5624R_CH_D, 0u);
    for (i = 0u; i < (sizeof(words) / sizeof(words[0])); i++) {
        st = dac(bus, words[i]);
        if (st != POXI_OK) {
            return st;
        }
    }

    st = poxi_spi_xfer(bus, POXI_DEV_PGA, mcp6s2x_gain_frame(cfg->pga_gain_code),
                       NULL, POXI_SPI_MAX_POLLS);
    if (st != POXI_OK) {
        return st;
    }
    /* first frame loads the ADC control register, its result is discarded */
    st = poxi_spi_xfer(bus, POXI_DEV_ADC, ad7887_frame(AD7887_CTRL_RUN), NULL,
                       POXI_SPI_MAX_POLLS);
    if (st != POXI_OK) {
        return st;
    }

    acq_init(&fe->acq);
    fe->faulted = 0u;
    return POXI_OK;
}

static void enter_fault(frontend_t *fe)
{
    fe->faulted = 1u;
    fe->spi_errors++;
    (void)poxi_led_set(fe->bus, POXI_LED_OFF);
}

void frontend_slot_isr(frontend_t *fe)
{
    acq_sample_t sample;
    acq_led_t led;
    uint32_t rx = 0u;
    uint32_t led_bits;
    int ready = 0;

    if ((fe == NULL) || (fe->faulted != 0u)) {
        return;
    }
    if (poxi_spi_xfer(fe->bus, POXI_DEV_ADC, ad7887_frame(AD7887_CTRL_RUN), &rx,
                      POXI_SPI_MAX_POLLS) != POXI_OK) {
        enter_fault(fe);
        return;
    }

    led = acq_tick(&fe->acq, ad7887_result(rx), &sample, &ready);
    led_bits = (led == ACQ_LED_RED) ? POXI_LED_RED :
               (led == ACQ_LED_IR)  ? POXI_LED_IR  : POXI_LED_OFF;
    if (poxi_led_set(fe->bus, led_bits) != POXI_OK) {
        enter_fault(fe);
        return;
    }
    if (ready != 0) {
        (void)ring_push(fe->ring, &sample);
    }
}

poxi_status_t frontend_shutdown(frontend_t *fe)
{
    poxi_status_t st;

    if ((fe == NULL) || (fe->bus == NULL)) {
        return POXI_E_PARAM;
    }
    fe->faulted = 1u;
    (void)poxi_led_set(fe->bus, POXI_LED_OFF);
    st = dac(fe->bus, ad5624r_power(AD5624R_PD_THREESTATE, AD5624R_ALL_CHANNELS));
    if (st == POXI_OK) {
        st = poxi_spi_xfer(fe->bus, POXI_DEV_ADC, ad7887_frame(AD7887_CTRL_SHUTDOWN), NULL,
                           POXI_SPI_MAX_POLLS);
    }
    return st;
}
