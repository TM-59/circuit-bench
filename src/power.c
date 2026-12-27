/* Maximum power transfer (S08-S09 of docs/theory/04-maximum-power.md). */
#include "power.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

int load_power(int nodes, const Element *elements, int count, int a, int b, double ohm, double *watt)
{
    if (nodes < 2 || count < 0 || !(ohm > 0) || !isfinite(ohm)) {
        return -1;
    }
    Element *el = malloc((size_t)(count + 1) * sizeof *el);
    double *v = malloc((size_t)nodes * sizeof *v);
    double *current = malloc((size_t)(count + 1) * sizeof *current);
    int rc = -1;
    if (el && v && current) {
        memcpy(el, elements, (size_t)count * sizeof *el);
        el[count] = (Element){CIRCUIT_RESISTOR, a, b, ohm};
        rc = mna_solve(nodes, el, count + 1, v, current);
        if (rc == 0) {
            *watt = ohm * current[count] * current[count];
        }
    }
    free(el);
    free(v);
    free(current);
    return rc;
}

int peak_load(int nodes, const Element *elements, int count, int a, int b, double *ohm, double *watt)
{
    /* The power has one maximum over log10 of the load, so four loads per decade bracket it. */
    enum { FIRST = -12, LAST = 36 };
    int best = FIRST;
    double most = 0, p;
    for (int k = FIRST; k <= LAST; k++) {
        if (load_power(nodes, elements, count, a, b, pow(10, k / 4.0), &p) != 0) {
            return -1;
        }
        if (p > most) {
            most = p;
            best = k;
        }
    }
    if (!(most > 0) || best == FIRST || best == LAST) {
        return -1;
    }
    /* Golden-section search between the neighbours of the best load. */
    const double golden = (sqrt(5) - 1) / 2;
    double lo = (best - 1) / 4.0, hi = (best + 1) / 4.0;
    double x1 = hi - golden * (hi - lo), x2 = lo + golden * (hi - lo), p1, p2;
    int rc = load_power(nodes, elements, count, a, b, pow(10, x1), &p1);
    rc |= load_power(nodes, elements, count, a, b, pow(10, x2), &p2);
    while (rc == 0 && hi - lo > 1e-8) {
        if (p1 > p2) {
            hi = x2;
            x2 = x1;
            p2 = p1;
            x1 = hi - golden * (hi - lo);
            rc = load_power(nodes, elements, count, a, b, pow(10, x1), &p1);
        } else {
            lo = x1;
            x1 = x2;
            p1 = p2;
            x2 = lo + golden * (hi - lo);
            rc = load_power(nodes, elements, count, a, b, pow(10, x2), &p2);
        }
    }
    if (rc != 0) {
        return -1;
    }
    *ohm = pow(10, (lo + hi) / 2);
    return load_power(nodes, elements, count, a, b, *ohm, watt);
}
