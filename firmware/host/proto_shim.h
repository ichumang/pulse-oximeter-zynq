/* proto_shim.h - flat C interface to the telemetry encoder (poxi_proto.c)
 * for the host-side tests (python/poxi/proto_c.py). Host build only. */
#ifndef PROTO_SHIM_H 
#define PROTO_SHIM_H

#include <stddef.h>
#include <stdint.h>

/* s: seq, red, ir, dark_red, dark_ir, flags (as acq_sample_t) */
size_t   ps_frame_raw(uint8_t *buf, size_t cap, uint32_t seq, const uint32_t s[6]);
/* d: hr_bpm, spo2_pct, pi_pct, ratio; u: flags, beats (as ppg_result_t) */
size_t   ps_frame_result(uint8_t *buf, size_t cap, uint32_t seq, const double d[4], const uint32_t u[2]);
uint32_t ps_crc16(const uint8_t *data, size_t len);

#endif /* PROTO_SHIM_H */
