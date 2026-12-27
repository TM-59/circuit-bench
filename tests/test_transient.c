/* RC and RL transients against the exponential, and the order of the trapezoidal rule (S04-S05 of
 * docs/theory/02-transients.md). */
#include "../src/transient.h"
#include "check.h"
#include "helpers.h"

#include <math.h>

/* An exponential from start to end with time constant tau, compared with one watched quantity. */
typedef struct {
    int is_current, index; /* current[index], or v[index] */
    double start, end, tau;
    double worst;
    int seen;
} Watch;

static void compare(double t, const double *v, const double *current, void *context)
{
    Watch *w = context;
    double got = w->is_current ? current[w->index] : v[w->index];
    double want = w->end + (w->start - w->end) * exp(-t / w->tau);
    w->worst = worse(w->worst, fabs(got - want));
    w->seen++;
}

/* Runs five time constants; returns the largest error over the size of the exponential. */
static double run(int nodes, const Element *el, int count, Store store, Watch *w, int steps)
{
    Transient c = {nodes, el, count, &store, 1, NULL, compare, w};
    w->worst = 0;
    w->seen = 0;
    if (transient_run(&c, 5 * w->tau, steps) != 0 || w->seen != steps + 1) {
        return NAN;
    }
    return w->worst / (fabs(w->start) + fabs(w->end));
}

/* A value spread evenly over the decades from 10^lo to 10^hi. */
static double decades(double lo, double hi)
{
    return pow(10, lo + (hi - lo) * uniform());
}

/* S04: a capacitor charged and discharged through a resistor. */
static void test_rc_exponential(void)
{
    double err = 0;
    for (int k = 0; k < 200; k++) {
        double e = 20 * uniform() - 10, v0 = 20 * uniform() - 10;
        double r = decades(1, 5), c = decades(-9, -4);
        const Element el[2] = {V(1, 0, e), R(1, 2, r)};
        Watch w = {.index = 2, .start = v0, .end = e, .tau = r * c};
        err = worse(err, run(3, el, 2, (Store){STORE_CAPACITOR, 2, 0, c, v0}, &w, 2000));
    }
    CHECK_LE(err, 1e-6);
}

/* S04: the current of an inductor in series with a resistor. */
static void test_rl_exponential(void)
{
    double err = 0;
    for (int k = 0; k < 200; k++) {
        double e = 20 * uniform() - 10, r = decades(0, 4), l = decades(-6, 0);
        double i0 = (20 * uniform() - 10) / r;
        const Element el[2] = {V(1, 0, e), R(1, 2, r)};
        Watch w = {.is_current = 1, .index = 2, .start = i0, .end = e / r, .tau = l / r};
        err = worse(err, run(3, el, 2, (Store){STORE_INDUCTOR, 2, 0, l, i0}, &w, 2000));
    }
    CHECK_LE(err, 1e-6);
}

/* S04: a capacitor behind a loaded divider sees the parallel resistance of its arms. */
static void test_rc_network(void)
{
    double err = 0;
    for (int k = 0; k < 200; k++) {
        double e = 5 + 5 * uniform(), r1 = decades(2, 4), r2 = decades(2, 4), r3 = decades(2, 4);
        double c = decades(-9, -5);
        const Element el[4] = {V(1, 0, e), R(1, 2, r1), R(2, 0, r2), R(2, 3, r3)};
        Watch w = {.index = 3, .start = 0, .end = e * r2 / (r1 + r2),
                   .tau = (r3 + r1 * r2 / (r1 + r2)) * c};
        err = worse(err, run(4, el, 4, (Store){STORE_CAPACITOR, 3, 0, c, 0}, &w, 2000));
    }
    CHECK_LE(err, 1e-6);
}

/* S05: the largest error is (h / tau)^2 / (12 e) of the step and falls with the square of h. */
static void test_trapezoidal_order(void)
{
    const Element el[2] = {V(1, 0, 1), R(1, 2, 1000)};
    double before = 0, order = 0, constant = 0;
    for (int steps = 100; steps <= 3200; steps *= 2) {
        Watch w = {.index = 2, .start = 0, .end = 1, .tau = 1e-3};
        double err = run(3, el, 2, (Store){STORE_CAPACITOR, 2, 0, 1e-6, 0}, &w, steps);
        double h = 5.0 / steps, predicted = h * h / (12 * exp(1));
        printf("  h = tau / %-4d error %.4e, predicted %.4e\n", steps / 5, err, predicted);
        if (steps > 100) {
            order = worse(order, fabs(log2(before / err) - 2));
            constant = worse(constant, fabs(err / predicted - 1));
        }
        before = err;
    }
    CHECK_LE(order, 0.02);
    CHECK_LE(constant, 0.01);
}

static void ignore(double t, const double *v, const double *current, void *context)
{
    (void)t;
    (void)v;
    (void)current;
    (void)context;
}

static void test_transient_refuses(void)
{
    const Element el[2] = {V(1, 0, 5), R(1, 2, 1000)};
    const Store good = {STORE_CAPACITOR, 2, 0, 1e-6, 0};
    const Store bad[6] = {
        {STORE_CAPACITOR, 2, 0, 0, 0},           /* no capacitance */
        {STORE_INDUCTOR, 2, 0, -1, 0},           /* negative inductance */
        {STORE_CAPACITOR, 2, 0, 1e-6, NAN},      /* unknown initial voltage */
        {STORE_CAPACITOR, 1, 0, 1e-6, 0},        /* in parallel with a voltage source */
        {STORE_CAPACITOR, 2, 7, 1e-6, 0},        /* no such node */
        {(StoreKind)9, 2, 0, 1e-6, 0},           /* no such kind */
    };
    Transient c = {3, el, 2, &good, 1, NULL, ignore, NULL};
    int refused = 0;
    CHECK(transient_run(&c, 1e-3, 10) == 0);
    refused += transient_run(&c, 0, 10) == -1;
    refused += transient_run(&c, NAN, 10) == -1;
    refused += transient_run(&c, 1e-3, 0) == -1;
    for (int k = 0; k < 6; k++) {
        c.stores = &bad[k];
        refused += transient_run(&c, 1e-3, 10) == -1;
    }
    CHECK(refused == 9);
}

int main(void)
{
    RUN(test_rc_exponential);
    RUN(test_rl_exponential);
    RUN(test_rc_network);
    RUN(test_trapezoidal_order);
    RUN(test_transient_refuses);
    CHECK_DONE();
}
