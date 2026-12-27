/* Figures of docs/theory/06-ac-power.md. */
#include "../src/ac_power.h"
#include "../src/svg.h"
#include "../src/transient.h"
#include "figs.h"
#include "helpers.h"

#include <math.h>
#include <stddef.h>

enum { PERIOD = 400, SETTLE = 40, SHOWN = 2, EVERY = 20, DOTS = SHOWN * PERIOD / EVERY + 1, N = 201 };

static const double TWO_PI = 6.283185307179586;

typedef struct {
    double omega;
    double v[DOTS], i[DOTS], p[DOTS];
    int step;
} Wave;

static void drive(double t, Element *el, void *context)
{
    const Wave *w = context;
    el[0].value = cos(w->omega * t);
}

/* Current in units of 10 mA, power in units of 10 mW, so that all three curves fit one axis. */
static void observe(double t, const double *v, const double *current, void *context)
{
    Wave *w = context;
    (void)t;
    int k = w->step++ - SETTLE * PERIOD;
    if (k >= 0 && k % EVERY == 0 && k / EVERY < DOTS) {
        w->v[k / EVERY] = v[1];
        w->i[k / EVERY] = -100 * current[0];
        w->p[k / EVERY] = -100 * v[1] * current[0];
    }
}

/* S12: 1 V on 100 ohm in series with 100 ohm of inductive reactance at 50 Hz. */
static int waveforms(void)
{
    static Wave w;
    static double lx[N], lv[N], li[N], lp[N], dx[DOTS], ax[2], ay[2];
    w.omega = TWO_PI * 50;
    const double l = 100 / w.omega;
    const Element el[2] = {V(1, 0, 0), R(1, 2, 100)};
    const Store store = {STORE_INDUCTOR, 2, 0, l, 0};
    const Transient circuit = {3, el, 2, &store, 1, drive, observe, &w};
    const AcElement ac[3] = {{AC_VSOURCE, 1, 0, 1, 0}, {AC_RESISTOR, 1, 2, 100, 0}, {AC_INDUCTOR, 2, 0, l, 0}};
    Phasor v[3], current[3];
    if (transient_run(&circuit, (SETTLE + SHOWN) / 50.0, (SETTLE + SHOWN) * PERIOD) != 0 ||
        ac_solve(3, ac, 3, w.omega, v, current) != 0) {
        return -1;
    }
    AcPower s = ac_power(v[1], (Phasor){-current[0].re, -current[0].im});
    for (int k = 0; k < N; k++) {
        lx[k] = (double)SHOWN * k / (N - 1);
        lv[k] = cos(TWO_PI * lx[k]);
        li[k] = 100 * phasor_abs(current[1]) * cos(TWO_PI * lx[k] + phasor_arg(current[1]));
        lp[k] = lv[k] * li[k];
    }
    double mean = 0;
    for (int k = 0; k < DOTS; k++) {
        dx[k] = (double)k * EVERY / PERIOD;
        mean += k > 0 ? w.p[k] / (DOTS - 1) : 0;
    }
    for (int k = 0; k < 2; k++) {
        ax[k] = SHOWN * k;
        ay[k] = 100 * s.p;
    }
    fprintf(values, "| ac-power.svg | 1 V, 100 ohm + j100 ohm | P = %.6f mW, Q = %.6f mvar, S = %.6f mVA, "
                    "power factor %.6f; average of the waveform %.6f mW |\n",
            1e3 * s.p, 1e3 * s.q, 1e3 * s.s, s.pf, 10 * mean);
    Series c[7] = {{"voltage (V), phasor", lx, lv, N, "#1f77b4", SVG_LINE},
                   {"voltage, simulated", dx, w.v, DOTS, "#1f77b4", SVG_DOTS},
                   {"current (10 mA), phasor", lx, li, N, "#ff7f0e", SVG_LINE},
                   {"current, simulated", dx, w.i, DOTS, "#ff7f0e", SVG_DOTS},
                   {"power (10 mW), phasor", lx, lp, N, "#2ca02c", SVG_LINE},
                   {"power, simulated", dx, w.p, DOTS, "#2ca02c", SVG_DOTS},
                   {"P of ac_power (10 mW)", ax, ay, 2, "#222222", SVG_LINE}};
    Chart ch = {"Voltage, current and power of an inductive load", "time / period",
                "V, 10 mA, 10 mW", 0, SHOWN, -1, 1, NULL, 0, 4};
    return svg_plot(fig_path("ac-power.svg"), &ch, c, 7);
}

/* S13: a load of power factor 0.6 with a growing capacitor. */
static int correction(void)
{
    enum { D = 21 };
    static double lx[N], li[N], lf[N], dx[D], di[D], df[D];
    const double w = TWO_PI * 50, e = 325, r = 3, reactance = 4;
    AcElement el[4] = {{AC_VSOURCE, 1, 0, e, 0},
                       {AC_RESISTOR, 1, 2, r, 0},
                       {AC_INDUCTOR, 2, 0, reactance / w, 0},
                       {AC_CAPACITOR, 1, 0, 0, 0}};
    Phasor v[3], current[4];
    if (ac_solve(3, el, 3, w, v, current) != 0) {
        return -1;
    }
    AcPower load = ac_power(v[1], (Phasor){-current[0].re, -current[0].im});
    double alone = phasor_abs(current[0]), unity;
    if (correction_capacitor(load.p, load.q, e / sqrt(2), w, 1, &unity) != 0) {
        return -1;
    }
    for (int k = 0; k < N; k++) {
        lx[k] = 2.0 * k / (N - 1);
        li[k] = hypot(load.p, load.q * (1 - lx[k])) / load.s;
        lf[k] = load.p / hypot(load.p, load.q * (1 - lx[k]));
    }
    for (int k = 0; k < D; k++) {
        dx[k] = 2.0 * k / (D - 1);
        el[3].value = dx[k] * unity;
        if (ac_solve(3, el, k == 0 ? 3 : 4, w, v, current) != 0) {
            return -1;
        }
        AcPower s = ac_power(v[1], (Phasor){-current[0].re, -current[0].im});
        di[k] = phasor_abs(current[0]) / alone;
        df[k] = s.pf;
        if (k == 0 || k == D / 2) {
            fprintf(values, "| power-factor.svg | 3 ohm + j4 ohm, C = %.0f of Q / (omega V^2) = %.6f uF | "
                            "power factor %.6f, current %.6f of that without C |\n",
                    dx[k], 1e6 * unity, df[k], di[k]);
        }
    }
    Series s[4] = {{"current, formula", lx, li, N, "#1f77b4", SVG_LINE},
                   {"current, ac_solve", dx, di, D, "#1f77b4", SVG_DOTS},
                   {"power factor, formula", lx, lf, N, "#ff7f0e", SVG_LINE},
                   {"power factor, ac_solve", dx, df, D, "#ff7f0e", SVG_DOTS}};
    Chart c = {"Source current and power factor against the capacitor", "C / (Q / omega V^2)", "fraction",
               0, 2, 0.4, 1.2, NULL, 0, 4};
    return svg_plot(fig_path("power-factor.svg"), &c, s, 4);
}

int figs_ac_power(void)
{
    return waveforms() | correction();
}
