/* Thevenin and Norton equivalents (S06-S07 of docs/theory/03-equivalents.md). Not written yet: the
 * statement and its test come first. */
#include "equivalent.h"

int thevenin_equivalent(int nodes, const Element *elements, int count, int a, int b, double *vth,
                        double *rth)
{
    (void)nodes;
    (void)elements;
    (void)count;
    (void)a;
    (void)b;
    (void)vth;
    (void)rth;
    return -1;
}

int norton_equivalent(int nodes, const Element *elements, int count, int a, int b, double *in,
                      double *rn)
{
    (void)nodes;
    (void)elements;
    (void)count;
    (void)a;
    (void)b;
    (void)in;
    (void)rn;
    return -1;
}
