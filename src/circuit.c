/* Modified nodal analysis of linear resistive circuits. */
#include "circuit.h"

#include <math.h>
#include <stdlib.h>

/* Union-find with path halving over the nodes. */
static int root(int *parent, int n)
{
    while (parent[n] != n) {
        parent[n] = parent[parent[n]];
        n = parent[n];
    }
    return n;
}

/* Checks the input and the two conditions of S03: every node joined to ground by resistors and
 * voltage sources, and no loop of voltage sources. Returns the number of voltage sources, or -1. */
static int well_posed(int nodes, const Element *el, int count, int *parent)
{
    int sources = 0;
    for (int k = 0; k < count; k++) {
        const Element *e = &el[k];
        if (e->a < 0 || e->a >= nodes || e->b < 0 || e->b >= nodes || !isfinite(e->value)) {
            return -1;
        }
        if (e->kind == CIRCUIT_RESISTOR) {
            if (!(e->value > 0)) {
                return -1;
            }
        } else if (e->kind == CIRCUIT_VSOURCE) {
            sources++;
        } else if (e->kind != CIRCUIT_ISOURCE) {
            return -1;
        }
    }
    /* No loop of voltage sources: each one must join two parts of the forest of sources so far. */
    for (int n = 0; n < nodes; n++) {
        parent[n] = n;
    }
    for (int k = 0; k < count; k++) {
        if (el[k].kind == CIRCUIT_VSOURCE) {
            int ra = root(parent, el[k].a), rb = root(parent, el[k].b);
            if (ra == rb) {
                return -1;
            }
            parent[ra] = rb;
        }
    }
    /* Every node reaches ground through resistors and voltage sources (current sources fix no
     * voltage). */
    for (int k = 0; k < count; k++) {
        if (el[k].kind == CIRCUIT_RESISTOR) {
            int ra = root(parent, el[k].a), rb = root(parent, el[k].b);
            parent[ra] = rb;
        }
    }
    for (int n = 1; n < nodes; n++) {
        if (root(parent, n) != root(parent, 0)) {
            return -1;
        }
    }
    return sources;
}

/* Gaussian elimination with partial pivoting of the m x m row-major system a x = b, in place;
 * the solution overwrites b. Returns -1 if a pivot vanishes. */
static int gauss(int m, double *a, double *b)
{
    double scale = 0;
    for (int i = 0; i < m * m; i++) {
        scale = fmax(scale, fabs(a[i]));
    }
    for (int c = 0; c < m; c++) {
        int p = c;
        for (int r = c + 1; r < m; r++) {
            if (fabs(a[r * m + c]) > fabs(a[p * m + c])) {
                p = r;
            }
        }
        if (!(fabs(a[p * m + c]) > 1e-300 * scale)) {
            return -1;
        }
        if (p != c) {
            for (int k = 0; k < m; k++) {
                double t = a[c * m + k];
                a[c * m + k] = a[p * m + k];
                a[p * m + k] = t;
            }
            double t = b[c];
            b[c] = b[p];
            b[p] = t;
        }
        for (int r = c + 1; r < m; r++) {
            double f = a[r * m + c] / a[c * m + c];
            if (f != 0) {
                for (int k = c; k < m; k++) {
                    a[r * m + k] -= f * a[c * m + k];
                }
                b[r] -= f * b[c];
            }
        }
    }
    for (int r = m - 1; r >= 0; r--) {
        double s = b[r];
        for (int k = r + 1; k < m; k++) {
            s -= a[r * m + k] * b[k];
        }
        b[r] = s / a[r * m + r];
    }
    return 0;
}

int mna_solve(int nodes, const Element *elements, int count, double *v, double *current)
{
    if (nodes < 2 || count < 0 || (count > 0 && !elements) || !v || !current) {
        return -1;
    }
    int *parent = malloc((size_t)nodes * sizeof *parent);
    if (!parent) {
        return -1;
    }
    int sources = well_posed(nodes, elements, count, parent);
    free(parent);
    if (sources < 0) {
        return -1;
    }
    /* Unknowns: v_1 .. v_{nodes-1} at rows 0 .. nodes - 2, then the source currents j. Node n sits
     * at row n - 1; ground has no row. */
    int m = nodes - 1 + sources;
    double *a = calloc((size_t)m * (size_t)m, sizeof *a);
    double *x = calloc((size_t)m, sizeof *x);
    if (!a || !x) {
        free(a);
        free(x);
        return -1;
    }
    int src = nodes - 1;
    for (int k = 0; k < count; k++) {
        const Element *e = &elements[k];
        int ra = e->a - 1, rb = e->b - 1;
        if (e->kind == CIRCUIT_RESISTOR) {
            double g = 1 / e->value;
            if (ra >= 0) {
                a[ra * m + ra] += g;
            }
            if (rb >= 0) {
                a[rb * m + rb] += g;
            }
            if (ra >= 0 && rb >= 0) {
                a[ra * m + rb] -= g;
                a[rb * m + ra] -= g;
            }
        } else if (e->kind == CIRCUIT_VSOURCE) {
            /* The source current j leaves node a and enters node b; its row is v_a - v_b = E. */
            if (ra >= 0) {
                a[ra * m + src] += 1;
                a[src * m + ra] += 1;
            }
            if (rb >= 0) {
                a[rb * m + src] -= 1;
                a[src * m + rb] -= 1;
            }
            x[src] = e->value;
            src++;
        } else {
            /* J leaves node a through the source and is driven into node b. */
            if (ra >= 0) {
                x[ra] -= e->value;
            }
            if (rb >= 0) {
                x[rb] += e->value;
            }
        }
    }
    int rc = gauss(m, a, x);
    if (rc == 0) {
        v[0] = 0;
        for (int n = 1; n < nodes; n++) {
            v[n] = x[n - 1];
        }
        src = nodes - 1;
        for (int k = 0; k < count; k++) {
            const Element *e = &elements[k];
            if (e->kind == CIRCUIT_RESISTOR) {
                current[k] = (v[e->a] - v[e->b]) / e->value;
            } else if (e->kind == CIRCUIT_VSOURCE) {
                current[k] = x[src++];
            } else {
                current[k] = e->value;
            }
        }
    }
    free(a);
    free(x);
    return rc;
}
