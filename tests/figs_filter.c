/* Figures of docs/theory/05-sallen-key.md: three filters of unity gain with fc = 1 kHz. */
#include "../src/filter.h"
#include "../src/svg.h"
#include "figs.h"

#include <math.h>
#include <stddef.h>

int figs_filter(void)
{
    enum { F = 3, N = 201, D = 21 };
    static const double q[F] = {0.5, 0.7071067811865476, 3};
    static const char *line[F] = {"formula, Q = 0.5", "formula, Q = 0.707", "formula, Q = 3"};
    static const char *dots[F] = {"circuit, Q = 0.5", "circuit, Q = 0.707", "circuit, Q = 3"};
    static const char *colors[F] = {"#1f77b4", "#2ca02c", "#d62728"};
    static double lx[N], gain[F][N], phase[F][N], dx[D], dgain[F][D], dphase[F][D];
    const double degree = 180 / acos(-1);
    Series g[2 * F], p[2 * F];
    for (int k = 0; k < F; k++) {
        /* Equal resistors r and gain 1: q = sqrt(c2 / c1) / 2. */
        double r = 1e4, root = 1 / (2 * acos(-1) * 1000 * r);
        SallenKey f = {r, r, root / (2 * q[k]), root * 2 * q[k], 1};
        double fc, mq;
        if (sallen_key_measure(&f, &fc, &mq) != 0) {
            return -1;
        }
        Phasor at, above;
        if (sallen_key_response(&f, 1e3, &at) != 0 || sallen_key_response(&f, 1e5, &above) != 0) {
            return -1;
        }
        fprintf(values, "| sallen-key.svg | designed for 1 kHz and Q = %.6f | circuit: fc = %.9f Hz, Q = "
                        "%.9f; %.4f dB at fc, %.4f dB at 100 fc |\n",
                q[k], fc, mq, 20 * log10(phasor_abs(at)), 20 * log10(phasor_abs(above)));
        for (int i = 0; i < N; i++) {
            lx[i] = 1 + 4.0 * i / (N - 1);
            double x = pow(10, lx[i] - 3);
            gain[k][i] = -20 * log10(hypot(1 - x * x, x / q[k]));
            phase[k][i] = -atan2(x / q[k], 1 - x * x) * degree;
        }
        for (int i = 0; i < D; i++) {
            Phasor h;
            dx[i] = 1 + 4.0 * i / (D - 1);
            if (sallen_key_response(&f, pow(10, dx[i]), &h) != 0) {
                return -1;
            }
            dgain[k][i] = 20 * log10(phasor_abs(h));
            dphase[k][i] = phasor_arg(h) * degree;
        }
        g[2 * k] = (Series){line[k], lx, gain[k], N, colors[k], SVG_LINE};
        g[2 * k + 1] = (Series){dots[k], dx, dgain[k], D, colors[k], SVG_DOTS};
        p[2 * k] = (Series){line[k], lx, phase[k], N, colors[k], SVG_LINE};
        p[2 * k + 1] = (Series){dots[k], dx, dphase[k], D, colors[k], SVG_DOTS};
    }
    Chart cg = {"Gain of the Sallen-Key low-pass", "log10 (frequency / 1 Hz)", "gain (dB)", 1, 5, -90, 30,
                "fc", 3, 4};
    Chart cp = {"Phase of the Sallen-Key low-pass", "log10 (frequency / 1 Hz)", "phase (degrees)", 1, 5,
                -180, 0, "fc", 3, 4};
    return svg_plot(fig_path("sallen-key.svg"), &cg, g, 2 * F) |
           svg_plot(fig_path("sallen-key-phase.svg"), &cp, p, 2 * F);
}
