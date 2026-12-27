/* Shared by the figure generators (tests/theory_figs.c and tests/figs_*.c). */
#ifndef FIGS_H
#define FIGS_H

#include <stdio.h>

/* docs/theory/figures/values.md, open while the figures are written. */
extern FILE *values;

/* The path of a file in the figure directory; valid until the next call. */
const char *fig_path(const char *name);

/* One per model, in tests/figs_<model>.c. Returns 0 when every figure was written. */
int figs_transient(void);
int figs_equivalent(void);
int figs_power(void);
int figs_filter(void);
int figs_ac_power(void);

#endif
