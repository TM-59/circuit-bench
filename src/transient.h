/* Transients of linear circuits with capacitors and inductors by the trapezoidal rule. */
#ifndef TRANSIENT_H
#define TRANSIENT_H

#include "circuit.h"

typedef enum {
    STORE_CAPACITOR = 0, /* value: C > 0, F; initial: the voltage v(a) - v(b) at t = 0, V */
    STORE_INDUCTOR = 1   /* value: L > 0, H; initial: the current from a to b at t = 0, A */
} StoreKind;

typedef struct {
    StoreKind kind;
    int a, b; /* terminals */
    double value, initial;
} Store;

typedef struct {
    int nodes;               /* as for mna_solve */
    const Element *elements; /* resistors and sources */
    int count;
    const Store *stores;
    int store_count;
    /* When not NULL, called before every solve to set the source values at time t in a copy of the
     * elements; the resistances must not change. */
    void (*sources)(double t, Element *elements, void *context);
    /* Called at t = 0 and after every step with the node voltages and the currents from a to b, first
     * of the elements, then of the stores. */
    void (*observe)(double t, const double *v, const double *current, void *context);
    void *context; /* passed to both */
} Transient;

/* Runs the circuit from its initial capacitor voltages and inductor currents over the duration in the
 * given number of steps. Every capacitor and inductor becomes a resistor with a current source
 * (its trapezoidal companion model) and mna_solve does the rest. Returns 0, or -1 when a store has a
 * value that is not a positive finite number, an initial value that is not finite, the duration is not
 * positive and finite, steps < 1, or mna_solve refuses the circuit: at t = 0 capacitors count as
 * voltage sources and inductors as current sources. */
int transient_run(const Transient *circuit, double duration, int steps);

#endif
