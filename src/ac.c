/* Modified nodal analysis with complex numbers (S10 of docs/theory/05-sallen-key.md). */
#include "ac.h"

#include <complex.h>
#include <math.h>
#include <stdlib.h>

/* Checks the elements, and that every node is joined to ground by elements that pass a current or by
 * the output of an op-amp, whose supply is grounded. Returns the number of extra unknowns, or -1. */
static int check(int nodes, const AcElement *el, int count, int *part)
{
    int extra = 0, changed = 1;
    for (int k = 0; k < count; k++) {
        const AcElement *e = &el[k];
        if (e->a < 0 || e->a >= nodes || e->b < 0 || e->b >= nodes) {
            return -1;
        }
        switch (e->kind) {
        case AC_RESISTOR:
        case AC_CAPACITOR:
        case AC_INDUCTOR:
            if (!(e->value > 0) || !isfinite(e->value)) {
                return -1;
            }
            break;
        case AC_VSOURCE:
        case AC_ISOURCE:
            if (!isfinite(e->value)) {
                return -1;
            }
            extra += e->kind == AC_VSOURCE;
            break;
        case AC_OPAMP:
            if (e->out <= 0 || e->out >= nodes) {
                return -1;
            }
            extra++;
            break;
        default:
            return -1;
        }
    }
    for (int n = 0; n < nodes; n++) {
        part[n] = n == 0;
    }
    while (changed) {
        changed = 0;
        for (int k = 0; k < count; k++) {
            if (el[k].kind == AC_ISOURCE) {
                continue;
            }
            int a = el[k].kind == AC_OPAMP ? 0 : el[k].a, b = el[k].kind == AC_OPAMP ? el[k].out : el[k].b;
            if (part[a] != part[b]) {
                part[a] = part[b] = changed = 1;
            }
        }
    }
    for (int n = 0; n < nodes; n++) {
        if (!part[n]) {
            return -1;
        }
    }
    return extra;
}

/* Gaussian elimination with partial pivoting of the m x m row-major system a x = b, in place. */
static int gauss(int m, double complex *a, double complex *b)
{
    double scale = 0;
    for (int i = 0; i < m * m; i++) {
        scale = fmax(scale, cabs(a[i]));
    }
    for (int c = 0; c < m; c++) {
        int p = c;
        for (int r = c + 1; r < m; r++) {
            if (cabs(a[r * m + c]) > cabs(a[p * m + c])) {
                p = r;
            }
        }
        if (!(cabs(a[p * m + c]) > 1e-300 * scale)) {
            return -1;
        }
        for (int k = 0; p != c && k < m; k++) {
            double complex t = a[c * m + k];
            a[c * m + k] = a[p * m + k];
            a[p * m + k] = t;
        }
        double complex t = b[c];
        b[c] = b[p];
        b[p] = t;
        for (int r = c + 1; r < m; r++) {
            double complex f = a[r * m + c] / a[c * m + c];
            for (int k = c; f != 0 && k < m; k++) {
                a[r * m + k] -= f * a[c * m + k];
            }
            b[r] -= f * b[c];
        }
    }
    for (int r = m - 1; r >= 0; r--) {
        for (int k = r + 1; k < m; k++) {
            b[r] -= a[r * m + k] * b[k];
        }
        b[r] /= a[r * m + r];
    }
    return 0;
}

/* The admittance of a resistor, capacitor or inductor. */
static double complex admittance(const AcElement *e, double omega)
{
    if (e->kind == AC_RESISTOR) {
        return 1 / e->value;
    }
    return I * (e->kind == AC_CAPACITOR ? omega * e->value : -1 / (omega * e->value));
}

int ac_solve(int nodes, const AcElement *elements, int count, double omega, Phasor *v, Phasor *current)
{
    if (nodes < 2 || count < 0 || !(omega > 0) || !isfinite(omega)) {
        return -1;
    }
    int *part = malloc((size_t)nodes * sizeof *part);
    if (!part) {
        return -1;
    }
    int extra = check(nodes, elements, count, part);
    free(part);
    if (extra < 0) {
        return -1;
    }
    /* Unknowns: the voltages of the nodes 0 .. nodes - 1, then one current per voltage source and
     * op-amp. The row of node 0 says v = 0; that of any other node, that the currents leaving it add
     * up to zero. */
    int m = nodes + extra, row = nodes, rc = -1;
    double complex *a = calloc((size_t)m * (size_t)m, sizeof *a);
    double complex *x = calloc((size_t)m, sizeof *x);
    if (a && x) {
        for (int k = 0; k < count; k++) {
            const AcElement *e = &elements[k];
            if (e->kind == AC_ISOURCE) {
                x[e->a] -= e->value;
                x[e->b] += e->value;
            } else if (e->kind == AC_VSOURCE || e->kind == AC_OPAMP) {
                if (e->kind == AC_VSOURCE) {
                    a[e->a * m + row] += 1;
                    a[e->b * m + row] -= 1;
                    x[row] = e->value;
                } else {
                    a[e->out * m + row] += 1;
                }
                a[row * m + e->a] += 1;
                a[row * m + e->b] -= 1;
                row++;
            } else {
                double complex y = admittance(e, omega);
                a[e->a * m + e->a] += y;
                a[e->b * m + e->b] += y;
                a[e->a * m + e->b] -= y;
                a[e->b * m + e->a] -= y;
            }
        }
        for (int k = 0; k < m; k++) {
            a[k] = k == 0;
        }
        x[0] = 0;
        rc = gauss(m, a, x);
    }
    if (rc == 0) {
        for (int n = 0; n < nodes; n++) {
            v[n] = (Phasor){creal(x[n]), cimag(x[n])};
        }
        row = nodes;
        for (int k = 0; k < count; k++) {
            const AcElement *e = &elements[k];
            double complex i;
            if (e->kind == AC_ISOURCE) {
                i = e->value;
            } else if (e->kind == AC_VSOURCE || e->kind == AC_OPAMP) {
                i = x[row++];
            } else {
                i = admittance(e, omega) * (x[e->a] - x[e->b]);
            }
            current[k] = (Phasor){creal(i), cimag(i)};
        }
    }
    free(a);
    free(x);
    return rc;
}

double phasor_abs(Phasor p)
{
    return hypot(p.re, p.im);
}

double phasor_arg(Phasor p)
{
    return atan2(p.im, p.re);
}
