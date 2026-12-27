/* Figures of docs/theory/02-transients.md. */
#include "../src/svg.h"
#include "../src/transient.h"
#include "figs.h"
#include "helpers.h"

#include <math.h>
#include <stddef.h>

enum { STEPS = 2000, EVERY = 125, DOTS = STEPS / EVERY + 1 };

/* Records one quantity of a run, times its scale, and its largest distance from an exponential. */
typedef struct {
    int is_current, index;
    double scale, start, end, tau;
    double x[DOTS], y[DOTS];
    int step;
    double worst;
} Record;

static void record(double t, const double *v, const double *current, void *context)
{
    Record *r = context;
    double got = r->scale * (r->is_current ? current[r->index] : v[r->index]);
    double want = r->end + (r->start - r->end) * exp(-t / r->tau);
    r->worst = worse(r->worst, fabs(got - want));
    if (r->step % EVERY == 0 && r->step / EVERY < DOTS) {
        r->x[r->step / EVERY] = t / r->tau;
        r->y[r->step / EVERY] = got;
    }
    r->step++;
}

/* S04: charging, discharging and the current of an inductor, over five time constants. */
static int waveforms(void)
{
    enum { C = 3, N = 201 };
    static Record rec[C] = {{0, 2, 1, 0, 1, 1e-3, {0}, {0}, 0, 0},
                            {0, 2, 1, 1, 0, 1e-3, {0}, {0}, 0, 0},
                            {1, 2, 1000, 0, 0.6, 5e-4, {0}, {0}, 0, 0}};
    static const double source[C] = {1, 0, 0.6};
    static const Store store[C] = {{STORE_CAPACITOR, 2, 0, 1e-6, 0},
                                   {STORE_CAPACITOR, 2, 0, 1e-6, 1},
                                   {STORE_INDUCTOR, 2, 0, 0.5, 0}};
    static const char *line[C] = {"1 - exp(-t / tau)", "exp(-t / tau)", "0.6 (1 - exp(-t / tau))"};
    static const char *dots[C] = {"capacitor charging, V", "capacitor discharging, V",
                                  "inductor, 0.6 V applied, mA"};
    static const char *colors[C] = {"#1f77b4", "#ff7f0e", "#2ca02c"};
    static double x[N], y[C][N];
    Series s[2 * C];
    for (int k = 0; k < C; k++) {
        const Element el[2] = {V(1, 0, source[k]), R(1, 2, 1000)};
        const Transient c = {3, el, 2, &store[k], 1, NULL, record, &rec[k]};
        if (transient_run(&c, 5 * rec[k].tau, STEPS) != 0) {
            return -1;
        }
        for (int i = 0; i < N; i++) {
            x[i] = 5.0 * i / (N - 1);
            y[k][i] = rec[k].end + (rec[k].start - rec[k].end) * exp(-x[i]);
        }
        s[2 * k] = (Series){line[k], x, y[k], N, colors[k], SVG_LINE};
        s[2 * k + 1] = (Series){dots[k], rec[k].x, rec[k].y, DOTS, colors[k], SVG_DOTS};
        fprintf(values, "| transient.svg | %s | %.9f after 5 tau; at most %.1e from the exponential over "
                        "%d steps |\n",
                dots[k], rec[k].y[DOTS - 1], rec[k].worst, STEPS);
    }
    Chart ch = {"RC and RL transients", "t / tau", "capacitor voltage (V), inductor current (mA)", 0, 5, 0,
                1.25, NULL, 0, 5};
    return svg_plot(fig_path("transient.svg"), &ch, s, 2 * C);
}

/* S05: the largest error against the step. */
static int trapezoidal(void)
{
    enum { D = 9 };
    static double x[D], y[D], lx[2], ly[2];
    for (int k = 0; k < D; k++) {
        int steps = 25 << k;
        Record r = {0, 2, 1, 0, 1, 1e-3, {0}, {0}, 1, 0};
        const Element el[2] = {V(1, 0, 1), R(1, 2, 1000)};
        const Store store = {STORE_CAPACITOR, 2, 0, 1e-6, 0};
        const Transient c = {3, el, 2, &store, 1, NULL, record, &r};
        if (transient_run(&c, 5e-3, steps) != 0) {
            return -1;
        }
        double h = 5.0 / steps;
        x[k] = log10(h);
        y[k] = log10(r.worst);
        if (k % 4 == 0) {
            fprintf(values, "| trapezoidal.svg | h = tau / %d | error %.4e, (h / tau)^2 / 12e = %.4e |\n",
                    steps / 5, r.worst, h * h / (12 * exp(1)));
        }
    }
    for (int i = 0; i < 2; i++) {
        lx[i] = i ? 0 : -4;
        ly[i] = 2 * lx[i] - log10(12 * exp(1));
    }
    Series s[2] = {{"(h / tau)^2 / 12e", lx, ly, 2, "#222222", SVG_LINE},
                   {"transient_run", x, y, D, "#d62728", SVG_DOTS}};
    Chart ch = {"Error of the trapezoidal rule", "log10 (h / tau)", "log10 (largest error)", -4, 0, -10, 0,
                NULL, 0, 4};
    return svg_plot(fig_path("trapezoidal.svg"), &ch, s, 2);
}

int figs_transient(void)
{
    return waveforms() | trapezoidal();
}
