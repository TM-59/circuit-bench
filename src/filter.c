/* Sallen-Key low-pass filter (S10-S11 of docs/theory/05-sallen-key.md). Not written yet: the
 * statement and its test come first. */
#include "filter.h"

int sallen_key_design(const SallenKey *f, double *fc, double *q)
{
    (void)f;
    (void)fc;
    (void)q;
    return -1;
}

int sallen_key_response(const SallenKey *f, double freq, Phasor *h)
{
    (void)f;
    (void)freq;
    (void)h;
    return -1;
}

int sallen_key_measure(const SallenKey *f, double *fc, double *q)
{
    (void)f;
    (void)fc;
    (void)q;
    return -1;
}
