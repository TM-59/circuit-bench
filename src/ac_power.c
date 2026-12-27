/* Power of phasors (S12-S13 of docs/theory/06-ac-power.md). */
#include "ac_power.h"

#include <math.h>

AcPower ac_power(Phasor v, Phasor i)
{
    /* p + jq = v conj(i) / 2 */
    AcPower r = {(v.re * i.re + v.im * i.im) / 2, (v.im * i.re - v.re * i.im) / 2, 0, 0};
    r.s = phasor_abs(v) * phasor_abs(i) / 2;
    r.pf = r.s > 0 ? r.p / r.s : 0;
    return r;
}

int correction_capacitor(double p, double q, double vrms, double omega, double target, double *farad)
{
    if (!(p > 0) || !(q > 0) || !(vrms > 0) || !(omega > 0) || !(target > 0) || !(target <= 1) ||
        !isfinite(p) || !isfinite(q) || !isfinite(vrms) || !isfinite(omega)) {
        return -1;
    }
    double kept = p * sqrt(1 - target * target) / target; /* reactive power left at the target */
    if (!(kept < q)) {
        return -1;
    }
    *farad = (q - kept) / (omega * vrms * vrms);
    return 0;
}
