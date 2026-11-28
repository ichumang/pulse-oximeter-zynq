/* poxi_types.h - data types shared by acquisition, processing, telemetry
 * and the host tools. 
 *
 * One acq_sample_t per acquisition cycle (125 Hz) goes from the timer
 * interrupt to the main loop; one ppg_result_t per sample comes out of the
 * processing. Both are sent to the host in telemetry frames (poxi_proto.h),
 * and python/poxi/api.py reads the flag bits from this file.
 */
#ifndef POXI_TYPES_H
#define POXI_TYPES_H

#include <stdint.h>

/* acquisition flags, per sample */
#define ACQ_FLAG_SAT_RED  (1u << 0)
#define ACQ_FLAG_SAT_IR   (1u << 1)
#define ACQ_FLAG_SAT_DARK (1u << 2)
#define ACQ_FLAG_SAT_ANY  (ACQ_FLAG_SAT_RED | ACQ_FLAG_SAT_IR | ACQ_FLAG_SAT_DARK)

typedef struct {
    uint32_t seq;
    uint16_t red;
    uint16_t ir;
    uint16_t dark_red;   /* dark slot after the red pulse */
    uint16_t dark_ir;    /* dark slot after the IR pulse  */
    uint8_t  flags;
} acq_sample_t;

/* result flags. HR and SpO2 may be shown only when PPG_F_VALID is set;
 * every other bit says why a reading is blocked. */
#define PPG_F_VALID         (1u << 0)
#define PPG_F_WARMUP        (1u << 1)
#define PPG_F_SATURATED     (1u << 2)
#define PPG_F_PROBE_OFF     (1u << 3)
#define PPG_F_LOW_PERFUSION (1u << 4)
#define PPG_F_NO_PULSE      (1u << 5)
#define PPG_F_UNSTABLE      (1u << 6)
#define PPG_F_FAULT         (1u << 7)

typedef struct {
    double   hr_bpm;
    double   spo2_pct;
    double   pi_pct;     /* perfusion index, IR channel */
    double   ratio;      /* R = (AC/DC red) / (AC/DC IR) */
    uint32_t flags;
    uint32_t beats;
} ppg_result_t;

#endif /* POXI_TYPES_H */
