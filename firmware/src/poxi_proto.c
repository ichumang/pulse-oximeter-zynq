/* poxi_proto.c */
#include "poxi_proto.h"

uint16_t poxi_crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;
    size_t i;
    unsigned bit;

    for (i = 0u; i < len; i++) {
        crc = (uint16_t)(crc ^ (uint16_t)((uint16_t)data[i] << 8));
        for (bit = 0u; bit < 8u; bit++) {
            if ((crc & 0x8000u) != 0u) {
                crc = (uint16_t)((uint16_t)(crc << 1) ^ 0x1021u);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

static uint16_t clamp_u16(double v)
{
    if (!(v > 0.0)) {        /* also catches NaN */
        return 0u;
    }
    if (v >= 65535.0) {
        return 65535u;
    }
    return (uint16_t)(v + 0.5);
}

static size_t finish(uint8_t *buf, uint8_t type, uint16_t seq, size_t len)
{
    uint16_t crc;

    buf[0] = POXI_FRAME_SOF;
    buf[1] = type;
    put_u16(&buf[2], seq);
    buf[4] = (uint8_t)len;
    crc = poxi_crc16(&buf[1], 4u + len);
    buf[5u + len] = (uint8_t)(crc >> 8);
    buf[6u + len] = (uint8_t)(crc & 0xFFu);
    return POXI_FRAME_OVERHEAD + len;
}

size_t poxi_frame_raw(uint8_t *buf, size_t cap, uint16_t seq, const acq_sample_t *s)
{
    if ((buf == NULL) || (s == NULL) || (cap < (POXI_FRAME_OVERHEAD + POXI_RAW_LEN))) {
        return 0u;
    }
    put_u16(&buf[5], s->red);
    put_u16(&buf[7], s->ir);
    put_u16(&buf[9], s->dark_red);
    put_u16(&buf[11], s->dark_ir);
    buf[13] = s->flags;
    return finish(buf, POXI_FRAME_RAW, seq, POXI_RAW_LEN);
}

size_t poxi_frame_result(uint8_t *buf, size_t cap, uint16_t seq, const ppg_result_t *r)
{
    if ((buf == NULL) || (r == NULL) || (cap < (POXI_FRAME_OVERHEAD + POXI_RESULT_LEN))) {
        return 0u;
    }
    put_u16(&buf[5], clamp_u16(r->hr_bpm * 10.0));
    put_u16(&buf[7], clamp_u16(r->spo2_pct * 10.0));
    put_u16(&buf[9], clamp_u16(r->pi_pct * 100.0));
    put_u16(&buf[11], clamp_u16(r->ratio * 1000.0));
    put_u16(&buf[13], (uint16_t)(r->flags & 0xFFFFu));
    put_u16(&buf[15], (uint16_t)((r->beats > 0xFFFFu) ? 0xFFFFu : r->beats));
    return finish(buf, POXI_FRAME_RESULT, seq, POXI_RESULT_LEN);
}
