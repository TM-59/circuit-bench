/* Regenerates the figures of docs/theory and the measured values quoted there:
 *   ./theory_figs docs/theory/figures
 * Every node voltage and current is computed by src/circuit.c; nothing is drawn by hand. */
#include "../src/circuit.h"
#include "../src/svg.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static char dir[512];
static FILE *values;

enum { MAXN = 48, MAXE = 128, NLINE = 200, NDOT = 25, NNET = 200 };

#define R(a, b, ohm) {CIRCUIT_RESISTOR, a, b, ohm}
#define V(a, b, volt) {CIRCUIT_VSOURCE, a, b, volt}
#define I(a, b, amp) {CIRCUIT_ISOURCE, a, b, amp}

static const char *path(const char *name)
{
    static char buf[600];
    snprintf(buf, sizeof buf, "%s/%s", dir, name);
    return buf;
}

/* The bridge of S01 with the lower right arm r4: node voltages from the Thevenin equivalents of the
 * two arms joined by the 50 ohm resistor. */
static void bridge_hand(double r4, double *v2, double *v3)
{
    double e2 = 12.0 * 200 / 300, r2 = 100.0 * 200 / 300;
    double e3 = 12.0 * r4 / (300 + r4), r3 = 300.0 * r4 / (300 + r4);
    double i = (e2 - e3) / (r2 + r3 + 50);
    *v2 = e2 - r2 * i;
    *v3 = e3 + r3 * i;
}

static int bridge_mna(double r4, double *v2, double *v3)
{
    Element el[6] = {V(1, 0, 12), R(1, 2, 100), R(2, 0, 200), R(1, 3, 300), R(3, 0, r4), R(2, 3, 50)};
    double v[4], cur[6];
    if (mna_solve(4, el, 6, v, cur) != 0) {
        return -1;
    }
    *v2 = v[2];
    *v3 = v[3];
    return 0;
}

/* S01: the bridge node voltages against the lower right arm. */
static int bridge(void)
{
    static double lx[NLINE + 1], l2[NLINE + 1], l3[NLINE + 1], dx[NDOT], d2[NDOT], d3[NDOT];
    for (int i = 0; i <= NLINE; i++) {
        lx[i] = 10 + 990.0 * i / NLINE;
        bridge_hand(lx[i], &l2[i], &l3[i]);
    }
    double worst = 0;
    for (int i = 0; i < NDOT; i++) {
        double h2, h3;
        dx[i] = 10 + 990.0 * i / (NDOT - 1);
        if (bridge_mna(dx[i], &d2[i], &d3[i]) != 0) {
            return -1;
        }
        bridge_hand(dx[i], &h2, &h3);
        double d = fmax(fabs(d2[i] - h2), fabs(d3[i] - h3)) / 12;
        worst = d <= worst ? worst : d;
    }
    double v2, v3;
    if (bridge_mna(100, &v2, &v3) != 0) {
        return -1;
    }
    fprintf(values, "| bridge.svg | Wheatstone bridge, lower right arm 100 ohm | v2 = %.12f V "
                    "(hand 144/23 = %.12f V), v3 = %.12f V (hand 114/23 = %.12f V) |\n",
            v2, 144.0 / 23, v3, 114.0 / 23);
    fprintf(values, "| bridge.svg | Wheatstone bridge, %d arms from 10 to 1000 ohm | largest node "
                    "voltage difference from the Thevenin formula %.1e of E |\n",
            NDOT, worst);
    Series s[4] = {
        {"v2, Thevenin formula", lx, l2, NLINE + 1, "#1f77b4", SVG_LINE},
        {"v2, mna_solve", dx, d2, NDOT, "#1f77b4", SVG_DOTS},
        {"v3, Thevenin formula", lx, l3, NLINE + 1, "#ff7f0e", SVG_LINE},
        {"v3, mna_solve", dx, d3, NDOT, "#ff7f0e", SVG_DOTS},
    };
    Chart ch = {"Wheatstone bridge node voltages", "lower right arm, node 3 to ground (ohm)",
                "node voltage (V)", 0, 1000, 0, 15, "balanced at 600 ohm", 600, 5};
    return svg_plot(path("bridge.svg"), &ch, s, 4);
}

/* S02: log2 of the node voltages of a 24-node R-2R ladder. */
static int ladder(void)
{
    enum { N = 24 };
    const double r = 1000, e = 10;
    Element el[MAXE];
    int count = 0;
    el[count++] = (Element)V(1, 0, e);
    for (int k = 1; k <= N; k++) {
        el[count++] = (Element)R(k, 0, 2 * r);
        if (k < N) {
            el[count++] = (Element)R(k, k + 1, r);
        }
    }
    el[count++] = (Element)R(N, 0, 2 * r);
    double v[N + 1], cur[MAXE];
    if (mna_solve(N + 1, el, count, v, cur) != 0) {
        return -1;
    }
    static double kx[N], ly[N], dy[N];
    double worst = 0;
    for (int k = 1; k <= N; k++) {
        double hand = e / ldexp(1, k - 1);
        kx[k - 1] = k;
        ly[k - 1] = log2(hand);
        dy[k - 1] = log2(v[k]);
        double d = fabs(v[k] - hand) / e;
        worst = d <= worst ? worst : d;
    }
    fprintf(values, "| ladder.svg | R-2R ladder, 24 nodes, R = 1 kohm, E = 10 V | v_24 = %.9e V "
                    "(E / 2^23 = %.9e V); largest node error %.1e of E; source current %.12f mA "
                    "(E / R = 10 mA) |\n",
            v[N], e / ldexp(1, N - 1), worst, -1e3 * cur[0]);
    Series s[2] = {{"E / 2^(k-1)", kx, ly, N, "#1f77b4", SVG_LINE},
                   {"mna_solve", kx, dy, N, "#d62728", SVG_DOTS}};
    Chart ch = {"Node voltages of an R-2R ladder", "node k", "log2 (v_k / 1 V)", 0, N + 1, -20, 5,
                NULL, 0, 5};
    return svg_plot(path("ladder.svg"), &ch, s, 2);
}

/* The random networks of tests/test_circuit.c, with the same seed and the same draws. */
static unsigned long long seed = 20261226ULL;
static double uniform(void)
{
    seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return (double)(seed >> 11) / 9007199254740992.0;
}

static int pick(int n)
{
    int k = (int)(uniform() * n);
    return k < n ? k : n - 1;
}

static int random_network(int n, Element *el)
{
    int count = 0;
    for (int k = 1; k < n; k++) {
        el[count++] = (Element)R(k, pick(k), pow(10, 1 + 4 * uniform()));
    }
    for (int x = 0; x < n / 2; x++) {
        int a = pick(n), b = pick(n - 1);
        b += b >= a;
        el[count++] = (Element)R(a, b, pow(10, 1 + 4 * uniform()));
    }
    el[count++] = (Element)V(1 + pick(n - 1), 0, 40 * uniform() - 20);
    int c = 1 + pick(n - 1), d = 1 + pick(n - 2);
    d += d >= c;
    el[count++] = (Element)V(c, d, 40 * uniform() - 20);
    for (int x = 0; x < 2; x++) {
        int a = pick(n), b = pick(n - 1);
        b += b >= a;
        el[count++] = (Element)I(a, b, 0.02 * uniform() - 0.01);
    }
    return count;
}

/* S03: current-law residual and power imbalance of the random networks. */
static int balance(void)
{
    static double nx[NNET], ky[NNET], py[NNET], tx[2], ty[2];
    double kmax = 0, pmax = 0;
    for (int t = 0; t < NNET; t++) {
        int n = 3 + pick(38);
        Element el[MAXE];
        int count = random_network(n, el);
        double v[MAXN], cur[MAXE];
        if (mna_solve(n, el, count, v, cur) != 0) {
            return -1;
        }
        double imax = 0, sum = 0, mag = 0, res = 0;
        for (int k = 0; k < count; k++) {
            imax = fmax(imax, fabs(cur[k]));
            double p = (v[el[k].a] - v[el[k].b]) * cur[k];
            sum += p;
            mag += fabs(p);
        }
        for (int node = 0; node < n; node++) {
            double net = 0;
            for (int k = 0; k < count; k++) {
                net += (el[k].a == node) * cur[k] - (el[k].b == node) * cur[k];
            }
            res = fmax(res, fabs(net) / imax);
        }
        nx[t] = n;
        /* A residual of exactly 0 is drawn at the bottom of the chart. */
        ky[t] = log10(fmax(res, 1e-18));
        py[t] = log10(fmax(fabs(sum) / mag, 1e-18));
        kmax = fmax(kmax, res);
        pmax = fmax(pmax, fabs(sum) / mag);
    }
    fprintf(values, "| balance.svg | %d random networks of 3 to 40 nodes | largest current-law "
                    "residual %.1e of the largest element current; largest power imbalance %.1e |\n",
            NNET, kmax, pmax);
    tx[0] = 0;
    tx[1] = 48;
    ty[0] = ty[1] = -12;
    Series s[3] = {{"current-law residual", nx, ky, NNET, "#1f77b4", SVG_DOTS},
                   {"power imbalance", nx, py, NNET, "#d62728", SVG_DOTS},
                   {"tolerance 1e-12", tx, ty, 2, "#888888", SVG_LINE}};
    Chart ch = {"Kirchhoff residuals and power balance of random networks", "number of nodes",
                "log10 relative residual", 0, 48, -18, -10, NULL, 0, 4};
    return svg_plot(path("balance.svg"), &ch, s, 3);
}

int main(int argc, char **argv)
{
    if (argc != 2 || strlen(argv[1]) >= sizeof dir) {
        fprintf(stderr, "usage: %s <output directory>\n", argv[0]);
        return 2;
    }
    strcpy(dir, argv[1]);
    values = fopen(path("values.md"), "w");
    if (!values) {
        perror("values.md");
        return 1;
    }
    fprintf(values, "# Measured values\n\nWritten by `make theory-figs` (tests/theory_figs.c); "
                    "do not edit by hand.\n\n| Figure | Point | Value |\n|---|---|---|\n");
    int bad = bridge() | ladder() | balance();
    if (fclose(values) != 0 || bad) {
        fprintf(stderr, "theory_figs: could not write every figure\n");
        return 1;
    }
    return 0;
}
