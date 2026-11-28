/* biquad.h - 2nd-order IIR section, transposed direct form II. 
 *
 *   y[n]  = b0 x[n] + s1
 *   s1    = b1 x[n] - a1 y[n] + s2
 *   s2    = b2 x[n] - a2 y[n]
 *
 * One biquad_t per channel and per stage: filter state must never be shared
 * between the red and IR streams.
 */
#ifndef BIQUAD_H
#define BIQUAD_H

typedef struct {
    double b0, b1, b2, a1, a2;
} biquad_coeffs_t;

typedef struct {
    biquad_coeffs_t c;
    double s1, s2;
} biquad_t;

void biquad_init(biquad_t *f, const biquad_coeffs_t *c);
/* Set the state to the steady state for a constant input x0, so a filter
 * started on a large DC level does not produce a start-up transient. */
void biquad_prime(biquad_t *f, double x0);
double biquad_step(biquad_t *f, double x);
double biquad_dc_gain(const biquad_coeffs_t *c);

#endif /* BIQUAD_H */
