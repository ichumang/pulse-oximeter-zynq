/* afe_devices.h - command words for the analog front-end devices.
 * 
 * Pure functions: they only build SPI frames, the transfer is done by
 * poxi_spi_xfer(). Bit layouts follow the device datasheets:
 *   AD5624R  quad 12-bit DAC
 *   AD7887   12-bit ADC
 *   MCP6S2x  programmable gain amplifier
 */
#ifndef AFE_DEVICES_H
#define AFE_DEVICES_H

#include <stdint.h>

/* ---- AD5624R: DB21..19 command, DB18..16 address, DB15..4 data -------- */
#define AD5624R_CMD_WRITE_UPDATE 3u
#define AD5624R_CMD_POWER        4u
#define AD5624R_CMD_RESET        5u
#define AD5624R_CMD_LDAC         6u
#define AD5624R_CMD_REF          7u

#define AD5624R_CH_A   0u   /* IR LED intensity            */
#define AD5624R_CH_B   1u   /* red LED intensity           */
#define AD5624R_CH_C   2u   /* pulse indicator LED          */
#define AD5624R_CH_D   3u   /* ambient light cancellation   */
#define AD5624R_CH_ALL 7u

#define AD5624R_PD_NORMAL     0u
#define AD5624R_PD_THREESTATE 3u
#define AD5624R_ALL_CHANNELS  0x0Fu

uint32_t ad5624r_word(uint32_t cmd, uint32_t addr, uint32_t data16);
uint32_t ad5624r_set_code(uint32_t channel, uint16_t code12);
uint32_t ad5624r_power(uint32_t pd_mode, uint32_t channel_mask);
uint32_t ad5624r_reset(void);
uint32_t ad5624r_ldac_pin_mode(void);
uint32_t ad5624r_internal_ref(int on);

/* ---- AD7887: 8-bit control register in the first byte of a 16-bit frame */
#define AD7887_REF_DISABLE (1u << 5)  /* 1 = external reference on VREF     */
#define AD7887_DUAL        (1u << 4)
#define AD7887_CH1         (1u << 3)
#define AD7887_PM_MODE1    0u         /* powered while CS low only          */
#define AD7887_PM_MODE2    1u         /* always powered                     */
#define AD7887_PM_MODE3    2u         /* shutdown after each conversion     */
#define AD7887_PM_MODE4    3u         /* standby after each conversion      */

/* Single channel, reference supplied externally (from the DAC board),
 * always powered: control byte 0x21, the value used on the prototype. */
#define AD7887_CTRL_RUN      (AD7887_REF_DISABLE | AD7887_PM_MODE2)
/* Mode 1: the converter shuts down once CS is high. */
#define AD7887_CTRL_SHUTDOWN (AD7887_REF_DISABLE | AD7887_PM_MODE1)

uint32_t ad7887_frame(uint32_t ctrl);
uint16_t ad7887_result(uint32_t rx);

/* ---- MCP6S2x: instruction byte + data byte ------------------------------ */
#define MCP6S2X_WRITE_GAIN 0x40u   /* instruction 010, A0 = 0 (gain register) */

uint32_t mcp6s2x_gain_frame(uint32_t gain_code);
/* Gain in V/V for gain_code 0..7, 0 for an invalid code. */
uint32_t mcp6s2x_gain_of(uint32_t gain_code);

#endif /* AFE_DEVICES_H */
