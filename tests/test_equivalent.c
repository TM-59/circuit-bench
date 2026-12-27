/* Thevenin and Norton equivalents against hand-solved ports and against the full network under load
 * (S06-S07 of docs/theory/03-equivalents.md). */
#include "../src/equivalent.h"
#include "check.h"
#include "helpers.h"

#include <math.h>

/* S06 and S07: ports solved by hand, in the networks of page 1; in is the current through a wire. */
static void test_ports_by_hand(void)
{
    static const struct {
        const char *name;
        int nodes, count;
        Element el[5];
        int a, b;
        double vth, rth, in;
    } port[4] = {
        {"divider", 3, 3, {V(1, 0, 10), R(1, 2, 1000), R(2, 0, 3000)}, 2, 0, 7.5, 750,
         10e-3},
        {"current-driven", 3, 4, {I(0, 1, 2e-3), R(1, 0, 1000), R(1, 2, 1000), R(2, 0, 1000)}, 2, 0,
         2.0 / 3, 2000.0 / 3, 1e-3},
        {"bridge without its middle arm", 4, 5,
         {V(1, 0, 12), R(1, 2, 100), R(2, 0, 200), R(1, 3, 300), R(3, 0, 100)}, 2, 3, 5,
         200.0 / 3 + 75, 3.0 / 85},
        {"floating source", 4, 4, {V(1, 0, 10), R(1, 2, 1000), V(2, 3, 4), R(3, 0, 1000)}, 3, 0, 3,
         500, 6e-3},
    };
    int solved = 0;
    for (int k = 0; k < 4; k++) {
        double vth = NAN, rth = NAN, in = NAN, rn = NAN;
        printf("  %s\n", port[k].name);
        solved += thevenin_equivalent(port[k].nodes, port[k].el, port[k].count, port[k].a, port[k].b,
                                      &vth, &rth) == 0 &&
                  norton_equivalent(port[k].nodes, port[k].el, port[k].count, port[k].a, port[k].b, &in,
                                    &rn) == 0;
        CHECK_REL(vth, port[k].vth, 1e-12);
        CHECK_REL(rth, port[k].rth, 1e-12);
        CHECK_REL(in, port[k].in, 1e-12);
        CHECK_REL(rn, port[k].rth, 1e-12);
    }
    CHECK(solved == 4);
}

/* The current from a to b through one more element of the full network, and the voltage v(a) - v(b);
 * the largest node voltage in *scale. */
static double through(int n, const Element *el, int count, Element extra, double *volt, double *scale)
{
    Element all[MAXE];
    double v[MAXN], cur[MAXE];
    for (int k = 0; k < count; k++) {
        all[k] = el[k];
    }
    all[count] = extra;
    if (mna_solve(n, all, count + 1, v, cur) != 0) {
        return NAN;
    }
    *volt = v[extra.a] - v[extra.b];
    *scale = 0;
    for (int k = 0; k < n; k++) {
        *scale = fmax(*scale, fabs(v[k]));
    }
    return cur[count];
}

/* A random network of helpers.h and a port of it with resistance between its nodes. Voltage sources
 * alone between a and b fix the voltage and allow no short circuit; in a network of 3 nodes they can
 * join every pair, so each attempt draws a new network. */
static int random_port(Element *el, int *count, int *a, int *b)
{
    for (;;) {
        int n = 3 + pick(38);
        double vth, rth;
        *count = random_network(n, el);
        *a = pick(n);
        *b = pick(n - 1);
        *b += *b >= *a;
        if (thevenin_equivalent(n, el, *count, *a, *b, &vth, &rth) != 0 || rth >= 1e-6) {
            return n;
        }
    }
}

/* S06: the load current with the full network and with the equivalent. */
static void test_load_current(void)
{
    double err = 0;
    int compared = 0;
    for (int t = 0; t < 200; t++) {
        Element el[MAXE];
        int count, a, b, n = random_port(el, &count, &a, &b);
        double vth = NAN, rth = NAN;
        int rc = thevenin_equivalent(n, el, count, a, b, &vth, &rth);
        for (int d = 0; d <= 6; d++) {
            double load = pow(10, d), volt = NAN, scale = NAN;
            double full = through(n, el, count, (Element)R(a, b, load), &volt, &scale);
            err = worse(err, fabs(full - vth / (rth + load)) * (rth + load) / scale);
            compared += rc == 0;
        }
    }
    printf("  %d of 1400 loads compared\n", compared);
    CHECK_LE(err, 1e-10);
    CHECK(compared == 1400);
}

/* S07: in rn = vth, and the voltage across a load of the Norton equivalent and of the full network. */
static void test_norton(void)
{
    double err_match = 0, err_load = 0;
    int compared = 0;
    for (int t = 0; t < 200; t++) {
        Element el[MAXE];
        int count, a, b, n = random_port(el, &count, &a, &b);
        double vth = NAN, rth = NAN, in = NAN, rn = NAN, volt = NAN, scale = NAN;
        int rc = thevenin_equivalent(n, el, count, a, b, &vth, &rth);
        rc |= norton_equivalent(n, el, count, a, b, &in, &rn);
        double got = through(n, el, count, (Element)R(a, b, 1000), &volt, &scale);
        err_match = worse(err_match, fabs(in * rn - vth) / scale);
        err_load = worse(err_load, fabs(volt - in * rn * 1000 / (rn + 1000)) / scale);
        compared += rc == 0 && isfinite(got);
    }
    CHECK_LE(err_match, 1e-10);
    CHECK_LE(err_load, 1e-10);
    CHECK(compared == 200);
}

static void test_equivalent_refuses(void)
{
    const Element el[3] = {V(1, 0, 10), R(1, 2, 1000), R(2, 0, 3000)};
    const Element loose[2] = {V(1, 0, 10), I(1, 2, 1e-3)};
    double x = NAN, r = NAN;
    int refused = 0;
    refused += thevenin_equivalent(3, el, 3, 2, 2, &x, &r) == -1;
    refused += thevenin_equivalent(3, el, 3, 2, 3, &x, &r) == -1;
    refused += thevenin_equivalent(3, el, 3, -1, 0, &x, &r) == -1;
    refused += thevenin_equivalent(3, loose, 2, 2, 0, &x, &r) == -1;
    refused += norton_equivalent(3, el, 3, 1, 0, &x, &r) == -1;
    CHECK(refused == 5);
    /* The terminals of an ideal source have no resistance between them. */
    CHECK(thevenin_equivalent(3, el, 3, 1, 0, &x, &r) == 0 && fabs(x - 10) <= 1e-12 && r == 0);
}

int main(void)
{
    RUN(test_ports_by_hand);
    RUN(test_load_current);
    RUN(test_norton);
    RUN(test_equivalent_refuses);
    CHECK_DONE();
}
