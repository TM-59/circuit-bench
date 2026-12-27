/* Phasor results against averages over the simulated waveforms, and the correction of the power factor
 * (S12-S13 of docs/theory/06-ac-power.md). */
#include "../src/ac_power.h"
#include "../src/transient.h"
#include "check.h"
#include "helpers.h"

#include <math.h>

/* 400 steps per period; one period is averaged after 100 periods in which the start dies away. */
enum { PERIOD = 400, SETTLE = 100, STEPS = (SETTLE + 1) * PERIOD };

static const double TWO_PI = 6.283185307179586;

/* A load between node 1 and ground, driven by amplitude cos(omega t). */
typedef struct {
    double amplitude, omega;
    double v[STEPS + 1], i[STEPS + 1]; /* voltage and current of the load */
    int step;
} Drive;

static void drive(double t, Element *el, void *context)
{
    const Drive *d = context;
    el[0].value = d->amplitude * cos(d->omega * t);
}

static void observe(double t, const double *v, const double *current, void *context)
{
    Drive *d = context;
    (void)t;
    if (d->step <= STEPS) {
        d->v[d->step] = v[1];
        d->i[d->step] = -current[0];
    }
    d->step++;
}

/* The averages over the last period: of v i, of v a quarter period earlier times i, and the rms. */
static AcPower averages(const Drive *d)
{
    double p = 0, q = 0, vv = 0, ii = 0;
    for (int k = STEPS - PERIOD + 1; k <= STEPS; k++) {
        p += d->v[k] * d->i[k] / PERIOD;
        q += d->v[k - PERIOD / 4] * d->i[k] / PERIOD;
        vv += d->v[k] * d->v[k] / PERIOD;
        ii += d->i[k] * d->i[k] / PERIOD;
    }
    return (AcPower){p, q, sqrt(vv * ii), p / sqrt(vv * ii)};
}

/* S12: 40 random loads of each of four kinds, reactances from 0.1 to 3 times the resistance: R-L,
 * R-C, R in series with R parallel L, and R-L parallel to R-C. */
static void test_time_averages(void)
{
    static Drive d;
    double err_p = 0, err_q = 0, err_s = 0, err_pf = 0;
    int compared = 0;
    for (int t = 0; t < 160; t++) {
        double r = pow(10, 1 + 3 * uniform()), w = TWO_PI * pow(10, 1 + 4 * uniform());
        double r2 = r * pow(10, 2 * uniform() - 1), e = 1 + 99 * uniform();
        double l = r * pow(10, -1 + 1.477 * uniform()) / w, c = 1 / (w * r2 * pow(10, -1 + 1.477 * uniform()));
        int kind = t % 4, nodes = kind == 3 ? 4 : 3, count = kind == 0 || kind == 1 ? 2 : 3;
        const Element el[3] = {V(1, 0, 0), R(1, 2, r),
                               kind == 2 ? (Element)R(2, 0, r2) : (Element)R(1, 3, r2)};
        const Store store[2] = {kind == 1 ? (Store){STORE_CAPACITOR, 2, 0, 1 / (w * w * l), 0}
                                          : (Store){STORE_INDUCTOR, 2, 0, l, 0},
                                {STORE_CAPACITOR, 3, 0, c, 0}};
        const AcElement ac[5] = {
            {AC_VSOURCE, 1, 0, e, 0},
            {AC_RESISTOR, 1, 2, r, 0},
            kind == 1 ? (AcElement){AC_CAPACITOR, 2, 0, store[0].value, 0}
                      : (AcElement){AC_INDUCTOR, 2, 0, l, 0},
            kind == 2 ? (AcElement){AC_RESISTOR, 2, 0, r2, 0} : (AcElement){AC_RESISTOR, 1, 3, r2, 0},
            {AC_CAPACITOR, 3, 0, c, 0}};
        Phasor v[4], current[5];
        int rc = ac_solve(nodes, ac, kind == 3 ? 5 : kind == 2 ? 4 : 3, w, v, current);
        AcPower want = ac_power(v[1], (Phasor){-current[0].re, -current[0].im});
        d.amplitude = e;
        d.omega = w;
        d.step = 0;
        const Transient circuit = {nodes, el, count, store, kind == 3 ? 2 : 1, drive, observe, &d};
        rc |= transient_run(&circuit, (SETTLE + 1) * TWO_PI / w, STEPS);
        AcPower got = averages(&d);
        err_p = worse(err_p, fabs(want.p - got.p) / got.s);
        err_q = worse(err_q, fabs(want.q - got.q) / got.s);
        err_s = worse(err_s, fabs(want.s / got.s - 1));
        err_pf = worse(err_pf, fabs(want.pf - got.pf));
        compared += rc == 0;
    }
    CHECK_LE(err_p, 1e-3);
    CHECK_LE(err_q, 1e-3);
    CHECK_LE(err_s, 1e-3);
    CHECK_LE(err_pf, 1e-3);
    CHECK(compared == 160);
}

/* S12: example 7.4 of Fiore, AC Electrical Circuit Analysis: 20 V peak at 10 kHz on 20 ohm in series
 * with 100 ohm parallel to 1 mH. Its results are printed with three digits. */
static void test_textbook_example(void)
{
    const AcElement el[4] = {{AC_VSOURCE, 1, 0, 20, 0},
                             {AC_RESISTOR, 1, 2, 20, 0},
                             {AC_RESISTOR, 2, 0, 100, 0},
                             {AC_INDUCTOR, 2, 0, 1e-3, 0}};
    Phasor v[3], current[4];
    int rc = ac_solve(3, el, 4, TWO_PI * 1e4, v, current);
    CHECK(rc == 0);
    AcPower s = ac_power(v[1], (Phasor){-current[0].re, -current[0].im});
    CHECK_REL(s.s, 3.03, 5e-3);
    CHECK_REL(s.p, 2.22, 5e-3);
    CHECK_REL(s.q, 2.07, 5e-3);
}

/* S13: the capacitor of the formula in parallel with a random R-L load, and the source current. */
static void test_correction(void)
{
    double err_pf = 0, err_p = 0, err_current = 0;
    int compared = 0, least = 0;
    for (int t = 0; t < 200; t++) {
        double r = pow(10, 3 * uniform()), w = TWO_PI * (t % 2 ? 50 : 60), ratio = 0.5 + 4 * uniform();
        double e = 325, pf = 1 / hypot(1, ratio), target = t % 4 == 0 ? 1 : pf + (1 - pf) * uniform();
        AcElement el[4] = {{AC_VSOURCE, 1, 0, e, 0},
                           {AC_RESISTOR, 1, 2, r, 0},
                           {AC_INDUCTOR, 2, 0, r * ratio / w, 0},
                           {AC_CAPACITOR, 1, 0, 0, 0}};
        Phasor v[3], current[4];
        int rc = ac_solve(3, el, 3, w, v, current);
        AcPower before = ac_power(v[1], (Phasor){-current[0].re, -current[0].im});
        double i_before = phasor_abs(current[0]), c = NAN;
        rc |= correction_capacitor(before.p, before.q, e / sqrt(2), w, target, &c);
        el[3].value = c;
        rc |= ac_solve(3, el, 4, w, v, current);
        AcPower after = ac_power(v[1], (Phasor){-current[0].re, -current[0].im});
        double i_after = phasor_abs(current[0]);
        err_pf = worse(err_pf, fabs(after.pf - target));
        err_p = worse(err_p, fabs(after.p / before.p - 1));
        err_current = worse(err_current, fabs(i_after / i_before - before.pf / target));
        if (t % 4 == 0) { /* no other capacitor gives less current than the one for unity */
            int more = 1;
            for (int k = 0; k < 2; k++) {
                el[3].value = c * (k ? 1.01 : 0.99);
                more &= ac_solve(3, el, 4, w, v, current) == 0 && phasor_abs(current[0]) > i_after;
            }
            least += more;
        }
        compared += rc == 0;
    }
    CHECK_LE(err_pf, 1e-9);
    CHECK_LE(err_p, 1e-9);
    CHECK_LE(err_current, 1e-9);
    CHECK(least == 50);
    CHECK(compared == 200);
}

static void test_correction_refuses(void)
{
    double c;
    int refused = 0;
    refused += correction_capacitor(0, 100, 230, 314, 1, &c) == -1;
    refused += correction_capacitor(100, -100, 230, 314, 1, &c) == -1;
    refused += correction_capacitor(100, 100, 0, 314, 1, &c) == -1;
    refused += correction_capacitor(100, 100, 230, 0, 1, &c) == -1;
    refused += correction_capacitor(100, 100, 230, 314, 1.1, &c) == -1;
    refused += correction_capacitor(100, 100, 230, 314, 0.5, &c) == -1; /* below the present 0.707 */
    refused += correction_capacitor(NAN, 100, 230, 314, 1, &c) == -1;
    CHECK(refused == 7);
    /* 100 var at 230 V and 314 rad/s take 100 / (314 * 230^2) F. */
    CHECK(correction_capacitor(100, 100, 230, 314, 1, &c) == 0 &&
          fabs(c / (100 / (314.0 * 230 * 230)) - 1) <= 1e-12);
}

int main(void)
{
    RUN(test_time_averages);
    RUN(test_textbook_example);
    RUN(test_correction);
    RUN(test_correction_refuses);
    CHECK_DONE();
}
