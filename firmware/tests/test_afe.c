/* test_afe.c - command words of the analog front-end devices.
 * Expected values are the words that ran on the prototype hardware, decoded
 * against the datasheet bit layouts (see docs/prototype-review.md). 
 */
#include "afe_devices.h"
#include "tinytest.h"

void test_afe(void)
{
    /* AD5624R */
    TT_CHECK("SWR-03", ad5624r_reset() == 0x280000u);
    TT_CHECK("SWR-03", ad5624r_power(AD5624R_PD_NORMAL, AD5624R_ALL_CHANNELS) == 0x20000Fu);
    TT_CHECK("SWR-03", ad5624r_ldac_pin_mode() == 0x300000u);
    TT_CHECK("SWR-03", ad5624r_internal_ref(1) == 0x380001u);
    TT_CHECK("SWR-03", ad5624r_set_code(AD5624R_CH_A, 0x123u) == 0x181230u);
    TT_CHECK("SWR-03", ad5624r_set_code(AD5624R_CH_B, 0x0FFFu) == 0x19FFF0u);
    TT_CHECK("SWR-03", ad5624r_set_code(AD5624R_CH_D, 0xFFFFu) == 0x1BFFF0u); /* clipped */
    TT_CHECK("SWR-18", ad5624r_power(AD5624R_PD_THREESTATE, AD5624R_ALL_CHANNELS) == 0x20003Fu);

    /* AD7887 */
    TT_CHECK("SWR-03", ad7887_frame(AD7887_CTRL_RUN) == 0x2100u);
    TT_CHECK("SWR-18", ad7887_frame(AD7887_CTRL_SHUTDOWN) == 0x2000u);
    /* PR-06: the prototype's "power down" byte 0x21 is mode 2 (always on) */
    TT_CHECK("PR-06", (0x21u & 3u) == AD7887_PM_MODE2);
    TT_CHECK("PR-06", (AD7887_CTRL_SHUTDOWN & 3u) == AD7887_PM_MODE1);
    TT_CHECK("SWR-03", ad7887_result(0x0000FABCu) == 0x0ABCu);

    /* MCP6S2x */
    TT_CHECK("SWR-03", mcp6s2x_gain_frame(1u) == 0x4001u);
    TT_CHECK("SWR-03", mcp6s2x_gain_of(0u) == 1u);
    TT_CHECK("SWR-03", mcp6s2x_gain_of(7u) == 32u);
    TT_CHECK("SWR-03", mcp6s2x_gain_of(8u) == 0u);
}
