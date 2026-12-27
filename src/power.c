/* Maximum power transfer (S08-S09 of docs/theory/04-maximum-power.md). Not written yet: the statement
 * and its test come first. */
#include "power.h"

int load_power(int nodes, const Element *elements, int count, int a, int b, double ohm, double *watt)
{
    (void)nodes;
    (void)elements;
    (void)count;
    (void)a;
    (void)b;
    (void)ohm;
    (void)watt;
    return -1;
}

int peak_load(int nodes, const Element *elements, int count, int a, int b, double *ohm, double *watt)
{
    (void)nodes;
    (void)elements;
    (void)count;
    (void)a;
    (void)b;
    (void)ohm;
    (void)watt;
    return -1;
}
