/* Figures of docs/theory/04-maximum-power.md. */
#include "../src/equivalent.h"
#include "../src/power.h"
#include "../src/svg.h"
#include "figs.h"
#include "helpers.h"

#include <math.h>
#include <stddef.h>

enum { N = 201, D = 21 };

/* S08: the bridge of page 1 with a load in its middle. */
static int bridge_power(void)
{
    static const Element el[5] = {V(1, 0, 12), R(1, 2, 100), R(2, 0, 200), R(1, 3, 300), R(3, 0, 100)};
    static double lx[N], ly[N], dx[D], dy[D];
    double vth, rth, ohm, watt;
    if (thevenin_equivalent(4, el, 5, 2, 3, &vth, &rth) != 0 ||
        peak_load(4, el, 5, 2, 3, &ohm, &watt) != 0) {
        return -1;
    }
    for (int i = 0; i < N; i++) {
        lx[i] = 5.0 * i / (N - 1);
        double load = pow(10, lx[i]);
        ly[i] = 1e3 * vth * vth * load / ((rth + load) * (rth + load));
    }
    for (int i = 0; i < D; i++) {
        dx[i] = 5.0 * i / (D - 1);
        if (load_power(4, el, 5, 2, 3, pow(10, dx[i]), &dy[i]) != 0) {
            return -1;
        }
        dy[i] *= 1e3;
    }
    fprintf(values, "| load-power.svg | bridge, load in the middle | peak at %.6f ohm (Rth = %.6f), %.9f "
                    "mW (Vth^2 / 4 Rth = %.9f mW) |\n",
            ohm, rth, 1e3 * watt, 1e3 * vth * vth / (4 * rth));
    Series s[2] = {{"Vth^2 RL / (Rth + RL)^2", lx, ly, N, "#222222", SVG_LINE},
                   {"load_power, whole bridge", dx, dy, D, "#d62728", SVG_DOTS}};
    Chart c = {"Power taken by a load in the middle of the bridge", "log10 (load / 1 ohm)", "power (mW)",
               0, 5, 0, 50, "Rth", 0, 5};
    c.vline = log10(rth);
    return svg_plot(fig_path("load-power.svg"), &c, s, 2);
}

/* S09: power over its maximum and efficiency of a source of 10 V with 50 ohm. */
static int curve(void)
{
    static const Element el[2] = {V(1, 0, 10), R(1, 2, 50)};
    static double lx[N], lp[N], le[N], dx[D], dp[D], de[D];
    for (int i = 0; i < N; i++) {
        lx[i] = -2 + 4.0 * i / (N - 1);
        double x = pow(10, lx[i]);
        lp[i] = 4 * x / ((1 + x) * (1 + x));
        le[i] = x / (1 + x);
    }
    for (int i = 0; i < D; i++) {
        dx[i] = -2 + 4.0 * i / (D - 1);
        double x = pow(10, dx[i]), watt, v[3], current[3];
        const Element loaded[3] = {V(1, 0, 10), R(1, 2, 50), R(2, 0, 50 * x)};
        if (load_power(3, el, 2, 2, 0, 50 * x, &watt) != 0 ||
            mna_solve(3, loaded, 3, v, current) != 0) {
            return -1;
        }
        dp[i] = watt / 0.5; /* the peak, 10^2 / (4 * 50) W */
        de[i] = watt / (-10 * current[0]);
        if (i == D / 2 || i == D - 1) {
            fprintf(values, "| power-curve.svg | load of %.0f ohm on 50 ohm | power %.6f of the maximum, "
                            "efficiency %.6f |\n",
                    50 * x, dp[i], de[i]);
        }
    }
    Series s[4] = {{"4x / (1 + x)^2", lx, lp, N, "#1f77b4", SVG_LINE},
                   {"power / maximum", dx, dp, D, "#1f77b4", SVG_DOTS},
                   {"x / (1 + x)", lx, le, N, "#ff7f0e", SVG_LINE},
                   {"efficiency", dx, de, D, "#ff7f0e", SVG_DOTS}};
    Chart c = {"Power and efficiency against the load", "log10 (x), x = RL / Rth", "fraction", -2, 2, 0,
               1.25, NULL, 0, 4};
    return svg_plot(fig_path("power-curve.svg"), &c, s, 4);
}

int figs_power(void)
{
    return bridge_power() | curve();
}
