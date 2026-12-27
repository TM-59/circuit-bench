/* Thevenin and Norton equivalents (S06-S07 of docs/theory/03-equivalents.md). */
#include "equivalent.h"

#include <stdlib.h>
#include <string.h>

/* Solves the network with one more element, its own sources scaled by 0 or 1, and writes the voltage
 * v(a) - v(b) and the current through the extra element. */
static int solve_with(int nodes, const Element *elements, int count, double sources, Element extra,
                      double *voltage, double *through)
{
    if (nodes < 2 || count < 0) {
        return -1;
    }
    Element *el = malloc((size_t)(count + 1) * sizeof *el);
    double *v = malloc((size_t)nodes * sizeof *v);
    double *current = malloc((size_t)(count + 1) * sizeof *current);
    int rc = -1;
    if (el && v && current) {
        memcpy(el, elements, (size_t)count * sizeof *el);
        for (int k = 0; k < count; k++) {
            if (el[k].kind != CIRCUIT_RESISTOR) {
                el[k].value *= sources;
            }
        }
        el[count] = extra;
        rc = mna_solve(nodes, el, count + 1, v, current);
        if (rc == 0) {
            *voltage = v[extra.a] - v[extra.b];
            *through = current[count];
        }
    }
    free(el);
    free(v);
    free(current);
    return rc;
}

int thevenin_equivalent(int nodes, const Element *elements, int count, int a, int b, double *vth,
                        double *rth)
{
    if (a == b) {
        return -1;
    }
    /* A current source of 0 A changes nothing; one of -1 A from a to b drives 1 A into a. */
    double through;
    if (solve_with(nodes, elements, count, 1, (Element){CIRCUIT_ISOURCE, a, b, 0}, vth, &through) != 0) {
        return -1;
    }
    return solve_with(nodes, elements, count, 0, (Element){CIRCUIT_ISOURCE, a, b, -1}, rth, &through);
}

int norton_equivalent(int nodes, const Element *elements, int count, int a, int b, double *in,
                      double *rn)
{
    double vth, zero;
    if (thevenin_equivalent(nodes, elements, count, a, b, &vth, rn) != 0) {
        return -1;
    }
    return solve_with(nodes, elements, count, 1, (Element){CIRCUIT_VSOURCE, a, b, 0}, &zero, in);
}
