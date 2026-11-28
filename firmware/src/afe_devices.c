/* afe_devices.c  */
#include "afe_devices.h"

uint32_t ad5624r_word(uint32_t cmd, uint32_t addr, uint32_t data16)
{
    return ((cmd & 7u) << 19) | ((addr & 7u) << 16) | (data16 & 0xFFFFu);
}

uint32_t ad5624r_set_code(uint32_t channel, uint16_t code12)
{
    return ad5624r_word(AD5624R_CMD_WRITE_UPDATE, channel, ((uint32_t)code12 & 0x0FFFu) << 4);
}

uint32_t ad5624r_power(uint32_t pd_mode, uint32_t channel_mask)
{
    return ad5624r_word(AD5624R_CMD_POWER, 0u, ((pd_mode & 3u) << 4) | (channel_mask & 0x0Fu));
}

uint32_t ad5624r_reset(void)
{
    return ad5624r_word(AD5624R_CMD_RESET, 0u, 0u);
}

uint32_t ad5624r_ldac_pin_mode(void)
{
    return ad5624r_word(AD5624R_CMD_LDAC, 0u, 0u);
}

uint32_t ad5624r_internal_ref(int on)
{
    return ad5624r_word(AD5624R_CMD_REF, 0u, (on != 0) ? 1u : 0u);
}

uint32_t ad7887_frame(uint32_t ctrl)
{
    return (ctrl & 0xFFu) << 8;
}

uint16_t ad7887_result(uint32_t rx)
{
    return (uint16_t)(rx & 0x0FFFu);   /* four leading zeros, then 12 bits */
}

uint32_t mcp6s2x_gain_frame(uint32_t gain_code)
{
    return (MCP6S2X_WRITE_GAIN << 8) | (gain_code & 7u);
}

uint32_t mcp6s2x_gain_of(uint32_t gain_code)
{
    static const uint32_t k_gain[8] = { 1u, 2u, 4u, 5u, 8u, 10u, 16u, 32u };
    return (gain_code < 8u) ? k_gain[gain_code] : 0u;
}
