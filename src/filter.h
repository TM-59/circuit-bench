/* Sallen-Key low-pass filter with an ideal op-amp. */
#ifndef FILTER_H
#define FILTER_H

#include "ac.h"

/* Input - r1 - r2 - non-inverting input; c1 from there to ground, c2 from between the resistors to the
 * output; the op-amp amplifies by gain >= 1. */
typedef struct {
    double r1, r2; /* ohm */
    double c1, c2; /* F */
    double gain;
} SallenKey;

/* The design formulas: the frequency fc (Hz) where the phase is -90 degrees, and the quality q.
 * Returns 0, or -1 when a part is not positive and finite, gain < 1 or the filter is unstable. */
int sallen_key_design(const SallenKey *f, double *fc, double *q);

/* Output over input at freq Hz, from ac_solve on the circuit. Returns 0, or -1 as above or when freq is
 * not positive and finite. */
int sallen_key_response(const SallenKey *f, double freq, Phasor *h);

/* fc and q read off the response, without the design formulas: fc by bisection on the -90 degrees
 * between 1 mHz and 1 GHz, q as the gain at fc over the gain far below it. Returns 0, or -1 as above or
 * when the phase does not cross -90 degrees in that range. */
int sallen_key_measure(const SallenKey *f, double *fc, double *q);

#endif
