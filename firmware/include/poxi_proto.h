/* poxi_proto.h - UART telemetry frames.
 * 
 *   SOF(0xA5) TYPE SEQ_L SEQ_H LEN PAYLOAD[LEN] CRC_H CRC_L
 *
 * CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF) over TYPE..PAYLOAD.
 * Multi-byte payload fields are little-endian.
 *
 *   RAW    (0x01, 9 bytes):  red, ir, dark_red, dark_ir (u16), acq flags (u8)
 *   RESULT (0x02, 12 bytes): hr x10, spo2 x10, pi x100, ratio x1000,
 *                            flags, beats (all u16)
 */
#ifndef POXI_PROTO_H
#define POXI_PROTO_H

#include <stddef.h>
#include <stdint.h>

#include "poxi_types.h"

#define POXI_FRAME_SOF      0xA5u
#define POXI_FRAME_RAW      0x01u
#define POXI_FRAME_RESULT   0x02u
#define POXI_FRAME_OVERHEAD 7u
#define POXI_RAW_LEN        9u
#define POXI_RESULT_LEN     12u
#define POXI_FRAME_MAX      (POXI_FRAME_OVERHEAD + POXI_RESULT_LEN)

uint16_t poxi_crc16(const uint8_t *data, size_t len);

/* Return the frame length, or 0 if cap is too small. */
size_t poxi_frame_raw(uint8_t *buf, size_t cap, uint16_t seq, const acq_sample_t *s);
size_t poxi_frame_result(uint8_t *buf, size_t cap, uint16_t seq, const ppg_result_t *r);

#endif /* POXI_PROTO_H */
