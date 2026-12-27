/* Thevenin and Norton equivalents of a resistive circuit seen from two of its nodes. */
#ifndef EQUIVALENT_H
#define EQUIVALENT_H

#include "circuit.h"

/* The voltage source vth in series with the resistance rth that the circuit is equivalent to between
 * a and b: vth is the open-circuit voltage v(a) - v(b), rth the resistance between a and b with every
 * source set to zero (0 when only voltage sources join them). Returns 0, or -1 when a = b, a node is
 * out of range or mna_solve refuses the circuit. */
int thevenin_equivalent(int nodes, const Element *elements, int count, int a, int b, double *vth,
                        double *rth);

/* The current source in, driving current out of a through the load to b, in parallel with the
 * resistance rn: in is the current from a to b through a short circuit. Returns as
 * thevenin_equivalent, and -1 when voltage sources alone join a and b, so that no short is possible. */
int norton_equivalent(int nodes, const Element *elements, int count, int a, int b, double *in,
                      double *rn);

#endif
