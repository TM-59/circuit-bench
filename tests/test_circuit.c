/* Modified nodal analysis against hand-solved networks, the R-2R ladder and Kirchhoff's laws (S01-S03
 * of docs/theory/01-nodal-analysis.md). The hand solutions are written out here, independently of
 * src/circuit.c. */
#include "../src/circuit.h"
#include "check.h"

#include <math.h>

enum { MAXN = 48, MAXE = 128 };

/* The larger of m and d, and NaN when either is NaN (fmax would drop it and let a NaN pass). */
static double worse(double m, double d)
{
    return (isnan(m) || isnan(d)) ? NAN : (d <= m ? m : d);
}

/* worse keeps a NaN held in either argument, so an error seeded with NaN for a refused call stays
 * NaN after finite values are folded in. */
static void test_worse_keeps_nan(void)
{
    CHECK(isnan(worse(NAN, 1.0)));
    CHECK(isnan(worse(1.0, NAN)));
    CHECK(worse(1.0, 2.0) == 2.0);
    CHECK(worse(2.0, 1.0) == 2.0);
}

/* Solve with the outputs pre-filled with NaN, so that a refusal or an unwritten value cannot pass;
 * *finite is 1 when every node voltage and element current is finite. */
static int solve(int nodes, const Element *el, int count, double *v, double *cur, int *finite)
{
    for (int n = 0; n < MAXN; n++) {
        v[n] = NAN;
    }
    for (int k = 0; k < MAXE; k++) {
        cur[k] = NAN;
    }
    int rc = mna_solve(nodes, el, count, v, cur);
    int ok = 1;
    for (int n = 0; n < nodes; n++) {
        ok = ok && isfinite(v[n]);
    }
    for (int k = 0; k < count; k++) {
        ok = ok && isfinite(cur[k]);
    }
    *finite = ok;
    return rc;
}

#define R(a, b, ohm) {CIRCUIT_RESISTOR, a, b, ohm}
#define V(a, b, volt) {CIRCUIT_VSOURCE, a, b, volt}
#define I(a, b, amp) {CIRCUIT_ISOURCE, a, b, amp}

typedef struct {
    const char *name;
    int nodes, count;
    Element el[8];
    double v[4];      /* hand-solved node voltages, v[0] = 0 */
    int sources;      /* number of voltage sources */
    int src[2];       /* their element indices */
    double isrc[2];   /* their hand-solved currents, from a to b */
} Network;

static const Network networks[4] = {
    {"divider", 3, 3, {V(1, 0, 10), R(1, 2, 1000), R(2, 0, 3000)}, {0, 10, 7.5}, 1, {0}, {-2.5e-3}},
    {"current-driven", 3, 4, {I(0, 1, 2e-3), R(1, 0, 1000), R(1, 2, 1000), R(2, 0, 1000)},
     {0, 4.0 / 3, 2.0 / 3}, 0, {0}, {0}},
    {"Wheatstone bridge", 4, 6,
     {V(1, 0, 12), R(1, 2, 100), R(2, 0, 200), R(1, 3, 300), R(3, 0, 100), R(2, 3, 50)},
     {0, 12, 144.0 / 23, 114.0 / 23}, 1, {0}, {-93.0 / 1150}},
    {"floating source", 4, 4, {V(1, 0, 10), R(1, 2, 1000), V(2, 3, 4), R(3, 0, 1000)},
     {0, 10, 7, 3}, 2, {0, 2}, {-3e-3, 3e-3}},
};

/* S01: node voltages and source currents of four networks solved by hand. */
static void test_hand_solved_networks(void)
{
    double v[MAXN], cur[MAXE];
    int solved = 0;
    for (int k = 0; k < 4; k++) {
        const Network *w = &networks[k];
        int finite;
        int rc = solve(w->nodes, w->el, w->count, v, cur, &finite);
        double vmax = 0, verr = rc == 0 ? 0 : NAN;
        for (int n = 0; n < w->nodes; n++) {
            vmax = fmax(vmax, fabs(w->v[n]));
        }
        for (int n = 0; n < w->nodes; n++) {
            verr = worse(verr, fabs(v[n] - w->v[n]) / vmax);
        }
        printf("  %s\n", w->name);
        CHECK_LE(verr, 1e-12);
        if (w->sources > 0) {
            double imax = 0, ierr = rc == 0 ? 0 : NAN;
            for (int m = 0; m < w->sources; m++) {
                imax = fmax(imax, fabs(w->isrc[m]));
            }
            for (int m = 0; m < w->sources; m++) {
                ierr = worse(ierr, fabs(cur[w->src[m]] - w->isrc[m]) / imax);
            }
            CHECK_LE(ierr, 1e-12);
        }
        CHECK(finite);
        solved += rc == 0 && finite;
    }
    CHECK(solved == 4);
}

/* S02: the voltage halves at every node of an R-2R ladder and the source delivers E / R. */
static void test_r2r_ladder(void)
{
    static const int sizes[] = {4, 12, 24};
    const double r = 1000, e = 10;
    int solved = 0;
    for (int s = 0; s < 3; s++) {
        int n = sizes[s], count = 0;
        Element el[MAXE];
        el[count++] = (Element)V(1, 0, e);
        for (int k = 1; k <= n; k++) {
            el[count++] = (Element)R(k, 0, 2 * r);
            if (k < n) {
                el[count++] = (Element)R(k, k + 1, r);
            }
        }
        el[count++] = (Element)R(n, 0, 2 * r);
        double v[MAXN], cur[MAXE];
        int finite;
        int rc = solve(n + 1, el, count, v, cur, &finite);
        double err = rc == 0 ? 0 : NAN;
        for (int k = 1; k <= n; k++) {
            err = worse(err, fabs(v[k] - e / ldexp(1, k - 1)) / e);
        }
        printf("  %d nodes: v_%d = %.6e V (E / 2^%d = %.6e V)\n", n, n, v[n], n - 1,
               e / ldexp(1, n - 1));
        CHECK_LE(err, 1e-12);
        /* The source current flows from a (node 1) to b (ground) through the source: -E / R. */
        CHECK_REL(-cur[0], e / r, 1e-12);
        CHECK(finite);
        solved += rc == 0 && finite;
    }
    CHECK(solved == 3);
}

/* A reproducible uniform number in [0, 1). */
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

/* A random connected network of n nodes (n >= 3): a resistor tree, n / 2 more resistors, a
 * grounded and a floating voltage source and two current sources. Returns the element count. */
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

/* S03: the current law at every node and Tellegen's power balance on random networks. */
static void test_kcl_and_power_balance(void)
{
    double kcl = 0, power = 0;
    int compared = 0;
    for (int t = 0; t < 200; t++) {
        int n = 3 + pick(38);
        Element el[MAXE];
        int count = random_network(n, el);
        double v[MAXN], cur[MAXE];
        int finite;
        int rc = solve(n, el, count, v, cur, &finite);
        double imax = 0, sum = 0, mag = 0, res = rc == 0 ? 0 : NAN;
        for (int k = 0; k < count; k++) {
            imax = worse(imax, fabs(cur[k]));
            double p = (v[el[k].a] - v[el[k].b]) * cur[k];
            sum += p;
            mag += fabs(p);
        }
        for (int node = 0; node < n; node++) {
            double net = 0;
            for (int k = 0; k < count; k++) {
                net += (el[k].a == node) * cur[k] - (el[k].b == node) * cur[k];
            }
            res = worse(res, fabs(net) / imax);
        }
        kcl = worse(kcl, res);
        power = worse(power, fabs(sum) / mag);
        compared += rc == 0 && finite && mag > 0;
    }
    printf("  %d of 200 random networks solved and compared\n", compared);
    CHECK_LE(kcl, 1e-12);
    CHECK_LE(power, 1e-12);
    CHECK(compared == 200);
}

/* S03: well-posed circuits that look risky are solved; singular circuits and bad input refused. */
static void test_rejects_singular_circuits(void)
{
    static const struct {
        int nodes, count;
        Element el[5];
    } good[4] = {
        {3, 3, {I(0, 1, 1e-3), R(1, 2, 1000), R(2, 0, 2000)}},
        {2, 1, {V(1, 0, 5)}},
        {4, 4, {V(1, 0, 10), R(1, 2, 1000), V(2, 3, 0), R(3, 0, 1000)}},
        {3, 3, {V(1, 2, 3), R(1, 0, 1000), R(2, 0, 2000)}},
    }, bad[9] = {
        {4, 3, {V(1, 0, 5), R(1, 0, 1000), R(2, 3, 1000)}},
        {3, 3, {V(1, 0, 5), R(1, 0, 1000), I(1, 2, 1e-3)}},
        {2, 3, {V(1, 0, 5), V(1, 0, 5), R(1, 0, 1000)}},
        {2, 2, {V(1, 1, 5), R(1, 0, 1000)}},
        {2, 2, {V(1, 0, 5), R(1, 0, 0)}},
        {2, 2, {V(1, 0, 5), R(1, 0, NAN)}},
        {2, 2, {V(1, 0, 5), R(1, 0, INFINITY)}},
        {3, 3, {V(1, 0, 5), R(1, 2, 1000), R(2, 5, 1000)}},
        {1, 1, {R(0, 0, 1000)}},
    };
    double v[MAXN], cur[MAXE];
    int solved = 0, refused = 0, finite;
    for (int k = 0; k < 4; k++) {
        solved += solve(good[k].nodes, good[k].el, good[k].count, v, cur, &finite) == 0 && finite;
    }
    for (int k = 0; k < 9; k++) {
        refused += solve(bad[k].nodes, bad[k].el, bad[k].count, v, cur, &finite) == -1;
    }
    printf("  %d of 4 well-posed circuits solved, %d of 9 singular circuits and bad inputs refused\n",
           solved, refused);
    CHECK(solved == 4);
    /* Refusing everything is not a model, so the refusals count only with the good circuits solved. */
    CHECK(refused == 9 && solved == 4);
}

int main(void)
{
    RUN(test_hand_solved_networks);
    RUN(test_r2r_ladder);
    RUN(test_kcl_and_power_balance);
    RUN(test_rejects_singular_circuits);
    RUN(test_worse_keeps_nan);
    CHECK_DONE();
}
