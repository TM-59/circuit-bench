/* Sallen-Key low-pass filter (S10-S11 of docs/theory/05-sallen-key.md). */
#include "filter.h"

#include <math.h>

static const double TWO_PI = 6.283185307179586;

static int positive(double x)
{
    return x > 0 && isfinite(x);
}

int sallen_key_design(const SallenKey *f, double *fc, double *q)
{
    if (!positive(f->r1) || !positive(f->r2) || !positive(f->c1) || !positive(f->c2) ||
        !positive(f->gain) || f->gain < 1) {
        return -1;
    }
    double root = sqrt(f->r1 * f->r2 * f->c1 * f->c2);
    double damping = f->r1 * f->c1 + f->r2 * f->c1 + f->r1 * f->c2 * (1 - f->gain);
    if (!(damping > 0)) {
        return -1;
    }
    *fc = 1 / (TWO_PI * root);
    *q = root / damping;
    return 0;
}

int sallen_key_response(const SallenKey *f, double freq, Phasor *h)
{
    /* 1 input, 2 between the resistors, 3 non-inverting input, 4 output, 5 inverting input */
    enum { UNITY = 6, NODES = 6, PARTS = 8 };
    const double feedback = 1e4;
    double fc, q;
    Phasor v[NODES], current[PARTS];
    if (sallen_key_design(f, &fc, &q) != 0) {
        return -1;
    }
    int unity = f->gain == 1;
    const AcElement el[PARTS] = {
        {AC_VSOURCE, 1, 0, 1, 0},        {AC_RESISTOR, 1, 2, f->r1, 0},
        {AC_RESISTOR, 2, 3, f->r2, 0},   {AC_CAPACITOR, 3, 0, f->c1, 0},
        {AC_CAPACITOR, 2, 4, f->c2, 0},  {AC_OPAMP, 3, unity ? 4 : 5, 0, 4},
        {AC_RESISTOR, 5, 0, feedback, 0}, {AC_RESISTOR, 4, 5, feedback * (f->gain - 1), 0},
    };
    /* At gain 1 node 5 and its two resistors are left out. */
    if (ac_solve(unity ? NODES - 1 : NODES, el, unity ? UNITY : PARTS, TWO_PI * freq, v, current) != 0) {
        return -1;
    }
    *h = v[4];
    return 0;
}

int sallen_key_measure(const SallenKey *f, double *fc, double *q)
{
    /* The phase is above -90 degrees while the real part of h is positive. */
    double lo = -3, hi = 9;
    Phasor h;
    if (sallen_key_response(f, pow(10, lo), &h) != 0 || !(h.re > 0) ||
        sallen_key_response(f, pow(10, hi), &h) != 0 || h.re > 0) {
        return -1;
    }
    for (int k = 0; k < 60; k++) {
        double mid = (lo + hi) / 2;
        if (sallen_key_response(f, pow(10, mid), &h) != 0) {
            return -1;
        }
        if (h.re > 0) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    double at = pow(10, (lo + hi) / 2);
    Phasor low;
    if (sallen_key_response(f, at, &h) != 0 || sallen_key_response(f, 1e-6 * at, &low) != 0) {
        return -1;
    }
    *fc = at;
    *q = phasor_abs(h) / phasor_abs(low);
    return 0;
}
