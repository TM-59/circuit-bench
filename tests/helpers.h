/* Helpers shared by the test programs and the figures: short names for elements, an error that keeps
 * NaN, a fixed-seed generator and random networks. */
#ifndef HELPERS_H
#define HELPERS_H

#include "../src/circuit.h"

#include <math.h>

enum { MAXN = 48, MAXE = 128 };

#define R(a, b, ohm) {CIRCUIT_RESISTOR, a, b, ohm}
#define V(a, b, volt) {CIRCUIT_VSOURCE, a, b, volt}
#define I(a, b, amp) {CIRCUIT_ISOURCE, a, b, amp}

/* The larger of m and d, and NaN when either is NaN (fmax would drop it and let a NaN pass). */
static inline double worse(double m, double d)
{
    return (isnan(m) || isnan(d)) ? NAN : (d <= m ? m : d);
}

/* A reproducible uniform number in [0, 1). */
static unsigned long long seed = 20261226ULL;
static inline double uniform(void)
{
    seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return (double)(seed >> 11) / 9007199254740992.0;
}

static inline int pick(int n)
{
    int k = (int)(uniform() * n);
    return k < n ? k : n - 1;
}

/* A random connected network of n nodes (n >= 3): a resistor tree, n / 2 more resistors, a
 * grounded and a floating voltage source and two current sources. Returns the element count. */
static inline int random_network(int n, Element *el)
{
    int count = 0;
    for (int k = 1; k < n; k++) {
        el[count++] = (Element)R(k, pick(k), pow(10, 1 + 4 * uniform()));
    }
    for (int x = 0; x < n / 2; x++) {
        int a = pick(n), b = pick(n - 1);
        b += b >= a;
        el[count++] = (Element)R(a, b, pow(10, 1 + 4 * uniform()));
    }
    el[count++] = (Element)V(1 + pick(n - 1), 0, 40 * uniform() - 20);
    int c = 1 + pick(n - 1), d = 1 + pick(n - 2);
    d += d >= c;
    el[count++] = (Element)V(c, d, 40 * uniform() - 20);
    for (int x = 0; x < 2; x++) {
        int a = pick(n), b = pick(n - 1);
        b += b >= a;
        el[count++] = (Element)I(a, b, 0.02 * uniform() - 0.01);
    }
    return count;
}

#endif
