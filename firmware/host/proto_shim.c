/* proto_shim.c - see proto_shim.h */ 
#include "proto_shim.h"

#include "poxi_proto.h"

size_t ps_frame_raw(uint8_t *buf, size_t cap, uint32_t seq, const uint32_t s[6])
{
    acq_sample_t a;

    a.seq      = s[0];
    a.red      = (uint16_t)s[1];
    a.ir       = (uint16_t)s[2];
    a.dark_red = (uint16_t)s[3];
    a.dark_ir  = (uint16_t)s[4];
    a.flags    = (uint8_t)s[5];
    return poxi_frame_raw(buf, cap, (uint16_t)(seq & 0xFFFFu), &a);
}

size_t ps_frame_result(uint8_t *buf, size_t cap, uint32_t seq, const double d[4], const uint32_t u[2])
{
    ppg_result_t r;

    r.hr_bpm   = d[0];
    r.spo2_pct = d[1];
    r.pi_pct   = d[2];
    r.ratio    = d[3];
    r.flags    = u[0];
    r.beats    = u[1];
    return poxi_frame_result(buf, cap, (uint16_t)(seq & 0xFFFFu), &r);
}

uint32_t ps_crc16(const uint8_t *data, size_t len)
{
    return poxi_crc16(data, len);
}
