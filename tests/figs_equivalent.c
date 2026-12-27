/* Figures of docs/theory/03-equivalents.md: the Wheatstone bridge of page 1 seen from its middle. */
#include "../src/equivalent.h"
#include "../src/svg.h"
#include "figs.h"
#include "helpers.h"

#include <math.h>
#include <stddef.h>

static const Element BRIDGE[5] = {V(1, 0, 12), R(1, 2, 100), R(2, 0, 200), R(1, 3, 300), R(3, 0, 100)};

/* Voltage and current of a load in the middle of the whole bridge. */
static int loaded(double ohm, double *volt, double *amp)
{
    Element el[6];
    double v[4], current[6];
    for (int k = 0; k < 5; k++) {
        el[k] = BRIDGE[k];
    }
    el[5] = (Element)R(2, 3, ohm);
    if (mna_solve(4, el, 6, v, current) != 0) {
        return -1;
    }
    *volt = v[2] - v[3];
    *amp = current[5];
    return 0;
}

int figs_equivalent(void)
{
    enum { N = 201, D = 21 };
    static double lx[N], ly[N], dx[D], di[D], dv[D], ex[2], ey[2];
    double vth, rth, in, rn, worst = 0;
    if (thevenin_equivalent(4, BRIDGE, 5, 2, 3, &vth, &rth) != 0 ||
        norton_equivalent(4, BRIDGE, 5, 2, 3, &in, &rn) != 0) {
        return -1;
    }
    for (int i = 0; i < N; i++) {
        lx[i] = 5.0 * i / (N - 1);
        ly[i] = 1e3 * vth / (rth + pow(10, lx[i]));
    }
    for (int i = 0; i < D; i++) {
        double amp;
        dx[i] = 5.0 * i / (D - 1);
        double ohm = pow(10, dx[i]);
        if (loaded(ohm, &dv[i], &amp) != 0) {
            return -1;
        }
        di[i] = 1e3 * amp;
        worst = worse(worst, fabs(amp - vth / (rth + ohm)) / in);
    }
    ex[0] = 0;
    ey[0] = 1e3 * in;
    ex[1] = vth;
    ey[1] = 0;
    fprintf(values, "| thevenin.svg | bridge seen from its middle | Vth = %.12f V, Rth = %.9f ohm (hand "
                    "425/3 = %.9f); %d loads within %.1e of the short-circuit current |\n",
            vth, rth, 425.0 / 3, D, worst);
    fprintf(values, "| norton.svg | bridge seen from its middle | In = %.9f mA (hand 3/85 A = %.9f mA), "
                    "Rn = %.9f ohm |\n",
            1e3 * in, 3e3 / 85, rn);
    Series s[2] = {{"Vth / (Rth + load)", lx, ly, N, "#222222", SVG_LINE},
                   {"mna_solve, whole bridge", dx, di, D, "#d62728", SVG_DOTS}};
    Chart c1 = {"Current through a load in the middle of the bridge", "log10 (load / 1 ohm)",
                "current (mA)", 0, 5, 0, 40, NULL, 0, 5};
    int bad = svg_plot(fig_path("thevenin.svg"), &c1, s, 2);
    Series n[2] = {{"from In to Vth", ex, ey, 2, "#222222", SVG_LINE},
                   {"mna_solve, loads of 1 ohm to 100 kohm", dv, di, D, "#d62728", SVG_DOTS}};
    Chart c2 = {"Voltage and current at the middle of the bridge", "voltage (V)", "current (mA)", 0, 5, 0,
                40, NULL, 0, 5};
    return bad | svg_plot(fig_path("norton.svg"), &c2, n, 2);
}
