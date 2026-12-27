/* The Sallen-Key low-pass solved as a circuit against its transfer function and design formulas
 * (S10-S11 of docs/theory/05-sallen-key.md). */
#include "../src/filter.h"
#include "check.h"
#include "helpers.h"

#include <math.h>

static const double TWO_PI = 6.283185307179586;

/* Random parts, 1 kohm to 100 kohm and 1 nF to 100 nF, gain 1 to 3, with q between 0.2 and 20. The
 * formulas are written out here so that the test does not rest on sallen_key_design. */
static SallenKey random_filter(double *fc, double *q)
{
    SallenKey f;
    do {
        f.r1 = pow(10, 3 + 2 * uniform());
        f.r2 = pow(10, 3 + 2 * uniform());
        f.c1 = pow(10, -9 + 2 * uniform());
        f.c2 = pow(10, -9 + 2 * uniform());
        f.gain = pick(4) == 0 ? 1 : 1 + 2 * uniform();
        double root = sqrt(f.r1 * f.r2 * f.c1 * f.c2);
        *fc = 1 / (TWO_PI * root);
        *q = root / (f.r1 * f.c1 + f.r2 * f.c1 + f.r1 * f.c2 * (1 - f.gain));
    } while (!(*q > 0.2 && *q < 20));
    return f;
}

/* S10: H = K / (1 - x^2 + j x / Q) at 1000 random filters and frequencies, x from 0.01 to 100. */
static void test_transfer_function(void)
{
    double err = 0;
    int compared = 0;
    for (int t = 0; t < 1000; t++) {
        double fc, q, x = pow(10, 4 * uniform() - 2);
        SallenKey f = random_filter(&fc, &q);
        Phasor h = {NAN, NAN};
        compared += sallen_key_response(&f, x * fc, &h) == 0;
        double re = 1 - x * x, im = x / q, d = re * re + im * im;
        Phasor want = {f.gain * re / d, -f.gain * im / d};
        err = worse(err, hypot(h.re - want.re, h.im - want.im) / hypot(want.re, want.im));
    }
    CHECK_LE(err, 1e-9);
    CHECK(compared == 1000);
}

/* S11: fc and q read off the response of the circuit against the design formulas. */
static void test_cutoff_and_q(void)
{
    double err_fc = 0, err_q = 0, err_design = 0;
    int compared = 0;
    for (int t = 0; t < 1000; t++) {
        double fc, q, mfc = NAN, mq = NAN, dfc = NAN, dq = NAN;
        SallenKey f = random_filter(&fc, &q);
        int rc = sallen_key_measure(&f, &mfc, &mq);
        rc |= sallen_key_design(&f, &dfc, &dq);
        err_fc = worse(err_fc, fabs(mfc / fc - 1));
        err_q = worse(err_q, fabs(mq / q - 1));
        err_design = worse(err_design, worse(fabs(dfc / fc - 1), fabs(dq / q - 1)));
        compared += rc == 0;
    }
    CHECK_LE(err_fc, 1e-9);
    CHECK_LE(err_q, 1e-9);
    CHECK_LE(err_design, 1e-12);
    CHECK(compared == 1000);
}

/* S11: with q = 1 / sqrt 2 the gain is K / sqrt(1 + x^4): the filter is 3 dB down at fc. */
static void test_butterworth(void)
{
    /* Unity gain, equal resistors, c2 = 2 c1: q = sqrt(2) / 2. */
    const SallenKey f = {1e4, 1e4, 1e-8, 2e-8, 1};
    double fc = 1 / (TWO_PI * 1e4 * sqrt(2e-16)), err = 0;
    int compared = 0;
    for (int k = 0; k <= 40; k++) {
        double x = pow(10, -2 + k / 10.0);
        Phasor h = {NAN, NAN};
        compared += sallen_key_response(&f, x * fc, &h) == 0;
        err = worse(err, fabs(phasor_abs(h) * sqrt(1 + x * x * x * x) - 1));
    }
    CHECK_LE(err, 1e-9);
    CHECK(compared == 41);
}

static void test_ac_refuses(void)
{
    const AcElement rc[3] = {{AC_VSOURCE, 1, 0, 1, 0}, {AC_RESISTOR, 1, 2, 1e3, 0}, {AC_CAPACITOR, 2, 0, 1e-6, 0}};
    Phasor v[3], current[3];
    int refused = 0;
    CHECK(ac_solve(3, rc, 3, 1000, v, current) == 0 && fabs(phasor_abs(v[2]) - sqrt(0.5)) <= 1e-12 &&
          fabs(phasor_arg(v[2]) + TWO_PI / 8) <= 1e-12);
    refused += ac_solve(3, rc, 3, 0, v, current) == -1;
    refused += ac_solve(3, rc, 3, NAN, v, current) == -1;
    refused += ac_solve(2, rc, 3, 1000, v, current) == -1;
    refused += ac_solve(3, rc, 1, 1000, v, current) == -1; /* node 2 hangs loose */
    AcElement bad[3] = {rc[0], rc[1], rc[2]};
    bad[2].value = 0;
    refused += ac_solve(3, bad, 3, 1000, v, current) == -1;
    bad[2] = (AcElement){(AcKind)9, 2, 0, 1, 0};
    refused += ac_solve(3, bad, 3, 1000, v, current) == -1;
    bad[2] = (AcElement){AC_VSOURCE, 1, 0, 2, 0}; /* two sources in parallel, node 2 on the resistor */
    refused += ac_solve(3, bad, 3, 1000, v, current) == -1;
    CHECK(refused == 7);

    const SallenKey bad_filter[4] = {
        {0, 1e4, 1e-8, 1e-8, 1}, {1e4, 1e4, -1e-8, 1e-8, 1}, {1e4, 1e4, 1e-8, 1e-8, 0.5}, {1e4, 1e4, 1e-8, 1e-8, 3.5}};
    int filters = 0;
    for (int k = 0; k < 4; k++) { /* the last one oscillates */
        double fc, q;
        Phasor h;
        filters += sallen_key_design(&bad_filter[k], &fc, &q) == -1 &&
                   sallen_key_response(&bad_filter[k], 1000, &h) == -1 &&
                   sallen_key_measure(&bad_filter[k], &fc, &q) == -1;
    }
    CHECK(filters == 4);
}

int main(void)
{
    RUN(test_transfer_function);
    RUN(test_cutoff_and_q);
    RUN(test_butterworth);
    RUN(test_ac_refuses);
    CHECK_DONE();
}
