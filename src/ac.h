/* Linear circuits driven at one frequency, by modified nodal analysis with phasors. */
#ifndef AC_H
#define AC_H

/* A sinusoid x(t) = re cos(omega t) - im sin(omega t), or a complex ratio of two of them. */
typedef struct {
    double re, im;
} Phasor;

typedef enum {
    AC_RESISTOR = 0,  /* value: R > 0, ohm */
    AC_CAPACITOR = 1, /* value: C > 0, F */
    AC_INDUCTOR = 2,  /* value: L > 0, H */
    AC_VSOURCE = 3,   /* value: amplitude of v(a) - v(b), V, with zero phase */
    AC_ISOURCE = 4,   /* value: amplitude of the current from a through the source to b, A */
    AC_OPAMP = 5      /* ideal, non-inverting input a, inverting input b, output out; value unused */
} AcKind;

typedef struct {
    AcKind kind;
    int a, b;     /* terminals, nodes 0 .. nodes - 1; node 0 is ground */
    double value; /* see AcKind */
    int out;      /* the output node of an AC_OPAMP, unused otherwise */
} AcElement;

/* Solves the circuit in the steady state at omega rad/s. Writes the node voltages v[0 .. nodes - 1]
 * and current[k], the current through element k from a to b, for an op-amp the current into its
 * output. Returns 0, or -1 when nodes < 2, count < 0, omega is not a positive finite number, a
 * terminal is out of range, a kind is unknown, a value is out of the range of its kind, a node is not
 * joined to ground, or a pivot vanishes. */
int ac_solve(int nodes, const AcElement *elements, int count, double omega, Phasor *v, Phasor *current);

double phasor_abs(Phasor p);
double phasor_arg(Phasor p); /* rad, in (-pi, pi] */

#endif
