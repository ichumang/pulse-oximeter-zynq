/* test_proto.c - telemetry framing. */
#include <string.h> 

#include "poxi_proto.h"
#include "tinytest.h"

void test_proto(void)
{
    static const uint8_t k_check[] = "123456789";
    uint8_t buf[POXI_FRAME_MAX];
    acq_sample_t s = { 5u, 0x1234u, 0x0ABCu, 0x0010u, 0x0020u, 0x03u };
    ppg_result_t r;
    size_t n;
    uint16_t crc;

    /* CRC-16/CCITT-FALSE reference check value */
    TT_CHECK("SWR-16", poxi_crc16(k_check, 9u) == 0x29B1u);

    n = poxi_frame_raw(buf, sizeof(buf), 0x0102u, &s);
    TT_CHECK("SWR-16", n == POXI_FRAME_OVERHEAD + POXI_RAW_LEN);
    TT_CHECK("SWR-16", buf[0] == POXI_FRAME_SOF && buf[1] == POXI_FRAME_RAW);
    TT_CHECK("SWR-16", buf[2] == 0x02u && buf[3] == 0x01u && buf[4] == POXI_RAW_LEN);
    TT_CHECK("SWR-16", buf[5] == 0x34u && buf[6] == 0x12u && buf[13] == 0x03u);
    crc = poxi_crc16(&buf[1], 4u + POXI_RAW_LEN);
    TT_CHECK("SWR-16", buf[14] == (uint8_t)(crc >> 8) && buf[15] == (uint8_t)(crc & 0xFFu));
    TT_CHECK("SWR-16", poxi_frame_raw(buf, 10u, 0u, &s) == 0u);

    memset(&r, 0, sizeof(r));
    r.hr_bpm   = 72.04;
    r.spo2_pct = 97.46;
    r.pi_pct   = 1.5;
    r.ratio    = 0.5016;
    r.flags    = 0x01u;
    r.beats    = 70000u;
    n = poxi_frame_result(buf, sizeof(buf), 7u, &r);
    TT_CHECK("SWR-16", n == POXI_FRAME_OVERHEAD + POXI_RESULT_LEN);
    TT_CHECK("SWR-16", (buf[5] | (buf[6] << 8)) == 720);   /* 72.0 bpm  */
    TT_CHECK("SWR-16", (buf[7] | (buf[8] << 8)) == 975);   /* 97.5 %    */
    TT_CHECK("SWR-16", (buf[15] | (buf[16] << 8)) == 0xFFFF); /* clamped */
    r.hr_bpm = -5.0;
    (void)poxi_frame_result(buf, sizeof(buf), 8u, &r);
    TT_CHECK("SWR-16", (buf[5] | (buf[6] << 8)) == 0);
}
