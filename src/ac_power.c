/* Power of phasors (S12-S13 of docs/theory/06-ac-power.md). Not written yet: the statement and its
 * test come first. */
#include "ac_power.h"

AcPower ac_power(Phasor v, Phasor i)
{
    (void)v;
    (void)i;
    return (AcPower){0, 0, 0, 0};
}

int correction_capacitor(double p, double q, double vrms, double omega, double target, double *farad)
{
    (void)p;
    (void)q;
    (void)vrms;
    (void)omega;
    (void)target;
    (void)farad;
    return -1;
}
