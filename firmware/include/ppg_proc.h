/* ppg_proc.h - PPG processing: filtering, beat detection, HR, R, SpO2, SQI.
 * 
 * Input:  one acq_sample_t per cycle (125 Hz), ambient-corrected inside.
 * Output: ppg_result_t, updated on every sample.
 *
 * A result is only marked PPG_F_VALID after PPG_HISTORY consecutive clean
 * beats with no quality flag set. Any saturation, probe-off or missing pulse
 * clears the beat history, so a reading never mixes data from before and
 * after such an event.
 *
 * The SpO2 curve is the three-point R-curve from the prototype (R 0.4 ->
 * 100 %, 1.0 -> 85 %, 3.4 -> 0 %). It is NOT calibrated. A real device needs
 * an empirical calibration from a controlled desaturation study.
 */
#ifndef PPG_PROC_H
#define PPG_PROC_H

#include <stdint.h>

#include "biquad.h"
#include "poxi_types.h"   /* acq_sample_t, ppg_result_t, PPG_F_* */

#define PPG_HISTORY 5u

typedef struct {
    double warmup_s;          /* filters settle; no beats accepted       */
    double refractory_s;      /* minimum beat interval (max rate)        */
    double thr_frac;          /* beat threshold relative to peak level   */
    double thr_floor;         /* absolute beat threshold, ADC codes      */
    double peak_tau_s;        /* decay of the peak level reference       */
    double no_pulse_s;        /* no beat for this long -> NO_PULSE       */
    double hold_s;            /* flag hold time after SAT / PROBE_OFF    */
    double dc_min;            /* ambient-corrected level window, codes   */
    double dc_max;
    double pi_min_pct;        /* perfusion index below -> LOW_PERFUSION  */
    double ibi_cv_max;        /* beat interval variation -> UNSTABLE     */
    double amp_ratio_max;     /* AC amplitude max/min    -> UNSTABLE     */
    double ratio_spread_max;  /* R max - min             -> UNSTABLE     */
} ppg_cfg_t;

typedef struct {
    ppg_cfg_t cfg;
    double    fs;
    double    peak_decay;
    biquad_t  hp_r, lp_r, hp_ir, lp_ir;
    uint32_t  n;
    double    v1, v2;
    double    peak_ref;
    uint32_t  last_beat;       /* sample index of the last beat          */
    double    last_beat_t;     /* same, with sub-sample interpolation     */
    int       have_beat;
    double    r_max, r_min, ir_max, ir_min, dcr_sum, dcir_sum;
    uint32_t  dc_n;
    double    ibi[PPG_HISTORY];
    double    ratio[PPG_HISTORY];
    double    pi[PPG_HISTORY];
    double    amp[PPG_HISTORY];
    uint32_t  hist_n;
    uint32_t  hist_pos;
    uint32_t  last_event;
    int       event_seen;
    uint32_t  event_flags;
    int       fault;
    ppg_result_t res;
} ppg_proc_t;

void ppg_default_cfg(ppg_cfg_t *cfg);
void ppg_init(ppg_proc_t *p, const ppg_cfg_t *cfg);
void ppg_push(ppg_proc_t *p, const acq_sample_t *s);
void ppg_set_fault(ppg_proc_t *p);
double ppg_spo2_from_ratio(double r);

#endif /* PPG_PROC_H */
