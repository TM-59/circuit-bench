/* Power delivered to a load, and the load that takes the most. */
#ifndef POWER_H
#define POWER_H

#include "circuit.h"

/* The power that a resistor of the given ohms between a and b takes from the circuit, W. Returns 0, or
 * -1 when the resistance is not a positive finite number or mna_solve refuses the loaded circuit. */
int load_power(int nodes, const Element *elements, int count, int a, int b, double ohm, double *watt);

/* The load between a and b that takes the most power, found by sweeping the load over the decades from
 * 1 mohm to 1 Gohm and refining the best one, without using the Thevenin equivalent. Returns 0, or -1
 * when a load is refused, no load takes power or the peak lies at an end of the sweep. */
int peak_load(int nodes, const Element *elements, int count, int a, int b, double *ohm, double *watt);

#endif
