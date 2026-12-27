/* Power of sinusoidal voltages and currents. */
#ifndef AC_POWER_H
#define AC_POWER_H

#include "ac.h"

typedef struct {
    double p;  /* real power, W: the average of v i */
    double q;  /* reactive power, var: positive when the current lags the voltage */
    double s;  /* apparent power, VA: the product of the rms values */
    double pf; /* power factor p / s, 0 when s = 0 */
} AcPower;

/* The power taken by a two-terminal circuit from the amplitudes of its voltage and of the current into
 * its positive terminal. */
AcPower ac_power(Phasor v, Phasor i);

/* The capacitor, F, that raises a load taking p > 0 W and q > 0 var at vrms > 0 V and omega > 0 rad/s
 * to the power factor target when it is put in parallel. Returns 0, or -1 when an argument is out of
 * range or the target is not above the present power factor and at most 1. */
int correction_capacitor(double p, double q, double vrms, double omega, double target, double *farad);

#endif
