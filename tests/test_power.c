/* The load that takes the most power against the Thevenin resistance (S08-S09 of
 * docs/theory/04-maximum-power.md). */
#include "../src/equivalent.h"
#include "../src/power.h"
#include "check.h"
#include "helpers.h"

#include <math.h>

/* A random network and a port of it with resistance and voltage; returns the number of nodes. */
static int random_source(Element *el, int *count, int *a, int *b, double *vth, double *rth)
{
    for (int tries = 0; tries < 1000; tries++) {
        int n = 3 + pick(38);
        *count = random_network(n, el);
        *a = pick(n);
        *b = pick(n - 1);
        *b += *b >= *a;
        /* Without a voltage every load takes the same power, none. */
        if (thevenin_equivalent(n, el, *count, *a, *b, vth, rth) == 0 && *rth > 1e-6 &&
            fabs(*vth) > 0.1) {
            return n;
        }
    }
    return 0;
}

/* S08: the peak of the sweep lies at the Thevenin resistance and has the height vth^2 / 4 rth. */
static void test_peak_at_rth(void)
{
    double err = 0, height = 0;
    int compared = 0;
    for (int t = 0; t < 200; t++) {
        Element el[MAXE];
        int count, a, b;
        double vth, rth, ohm = NAN, watt = NAN;
        int n = random_source(el, &count, &a, &b, &vth, &rth);
        int rc = peak_load(n, el, count, a, b, &ohm, &watt);
        err = worse(err, fabs(ohm / rth - 1));
        height = worse(height, fabs(watt / (vth * vth / (4 * rth)) - 1));
        compared += n > 0 && rc == 0;
    }
    CHECK_LE(err, 1e-3);
    CHECK_LE(height, 1e-6);
    CHECK(compared == 200);
}

/* S08: no other load of the same port takes more. */
static void test_no_load_takes_more(void)
{
    double excess = -INFINITY;
    int compared = 0;
    for (int t = 0; t < 200; t++) {
        Element el[MAXE];
        int count, a, b;
        double vth, rth;
        int n = random_source(el, &count, &a, &b, &vth, &rth);
        for (int k = 0; k < 20; k++) {
            double watt = NAN;
            compared += load_power(n, el, count, a, b, rth * pow(10, 4 * uniform() - 2), &watt) == 0;
            excess = worse(excess, watt / (vth * vth / (4 * rth)) - 1);
        }
    }
    CHECK_LE(excess, 1e-8);
    CHECK(compared == 4000);
}

/* S09: the curve 4 x / (1 + x)^2, equal for x and 1 / x, and the efficiency x / (1 + x) of a source
 * with its internal resistance. */
static void test_power_curve(void)
{
    double curve = 0, mirror = 0, efficiency = 0;
    int compared = 0;
    for (int t = 0; t < 1000; t++) {
        double e = 1 + 19 * uniform(), r = pow(10, 4 * uniform()), x = pow(10, 4 * uniform() - 2);
        const Element el[2] = {V(1, 0, e), R(1, 2, r)};
        const Element loaded[3] = {V(1, 0, e), R(1, 2, r), R(2, 0, x * r)};
        double peak = e * e / (4 * r), p = NAN, q = NAN, v[3], current[3] = {NAN, NAN, NAN};
        int rc = load_power(3, el, 2, 2, 0, x * r, &p);
        rc |= load_power(3, el, 2, 2, 0, r / x, &q);
        rc |= mna_solve(3, loaded, 3, v, current);
        curve = worse(curve, fabs(p / peak - 4 * x / ((1 + x) * (1 + x))));
        mirror = worse(mirror, fabs(p - q) / peak);
        efficiency = worse(efficiency, fabs(p / (-e * current[0]) - x / (1 + x)));
        compared += rc == 0;
    }
    CHECK_LE(curve, 1e-12);
    CHECK_LE(mirror, 1e-12);
    CHECK_LE(efficiency, 1e-12);
    CHECK(compared == 1000);
}

static void test_power_refuses(void)
{
    const Element el[3] = {V(1, 0, 10), R(1, 2, 1000), R(2, 0, 3000)};
    const Element dead[2] = {R(1, 0, 1000), R(1, 2, 1000)};
    double ohm, watt;
    int refused = 0;
    refused += load_power(3, el, 3, 2, 0, 0, &watt) == -1;
    refused += load_power(3, el, 3, 2, 0, INFINITY, &watt) == -1;
    refused += load_power(3, el, 3, 2, 5, 100, &watt) == -1;
    refused += peak_load(3, el, 3, 1, 0, &ohm, &watt) == -1; /* an ideal source: no peak */
    refused += peak_load(3, dead, 2, 1, 2, &ohm, &watt) == -1; /* no source: no power */
    CHECK(refused == 5);
    CHECK(load_power(3, el, 3, 2, 0, 750, &watt) == 0 && fabs(watt - 0.01875) <= 1e-14);
}

int main(void)
{
    RUN(test_peak_at_rth);
    RUN(test_no_load_takes_more);
    RUN(test_power_curve);
    RUN(test_power_refuses);
    CHECK_DONE();
}
