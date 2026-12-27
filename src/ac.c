/* Phasor analysis (S10 of docs/theory/05-sallen-key.md). Not written yet: the statement and its test
 * come first. */
#include "ac.h"

int ac_solve(int nodes, const AcElement *elements, int count, double omega, Phasor *v, Phasor *current)
{
    (void)nodes;
    (void)elements;
    (void)count;
    (void)omega;
    (void)v;
    (void)current;
    return -1;
}

double phasor_abs(Phasor p)
{
    return p.re;
}

double phasor_arg(Phasor p)
{
    return p.im;
}
