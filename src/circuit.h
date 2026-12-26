/* Linear resistive circuits by modified nodal analysis. */
#ifndef CIRCUIT_H
#define CIRCUIT_H

/* What an element is; its value means a different quantity for each kind. */
typedef enum {
    CIRCUIT_RESISTOR = 0, /* value: the resistance R > 0, ohm */
    CIRCUIT_VSOURCE = 1,  /* value: E = v(a) - v(b), V */
    CIRCUIT_ISOURCE = 2   /* value: the current J driven from a through the source to b, A */
} ElementKind;

typedef struct {
    ElementKind kind;
    int a, b;     /* terminals, nodes 0 .. nodes - 1; node 0 is ground */
    double value; /* R, E or J, see ElementKind */
} Element;

/* Solves Kirchhoff's current law at every node with the voltage law through node voltages and
 * Ohm's law, as the MNA system [G B; B^T 0] [v; j] = [s; e]. Writes the node voltages v[0 .. nodes
 * - 1] (v[0] = 0) and current[k], the current through element k from terminal a to terminal b.
 * Returns 0, or -1 when nodes < 2, count < 0, a terminal is out of range, a kind is unknown, a
 * resistance is not a positive finite number, a source value is not finite, a node is not joined
 * to ground by resistors and voltage sources, the voltage sources form a loop, or a pivot vanishes. */
int mna_solve(int nodes, const Element *elements, int count, double *v, double *current);

#endif
