/* Transients by the trapezoidal rule (S04-S05 of docs/theory/02-transients.md). */
#include "transient.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* The working memory of a run. */
typedef struct {
    Element *el;                            /* elements, companion resistors, companion sources */
    double *v, *current, *report, *vs, *is; /* vs, is: voltage and current of every store */
} Work;

static void release(Work *w)
{
    free(w->el);
    free(w->v);
    free(w->current);
    free(w->report);
    free(w->vs);
    free(w->is);
}

/* Solves the circuit with the stores as they stand in w->el[count ...] and passes the result on. */
static int solve(const Transient *c, Work *w, double t, int companions)
{
    if (c->sources) {
        c->sources(t, w->el, c->context);
    }
    if (mna_solve(c->nodes, w->el, c->count + companions, w->v, w->current) != 0) {
        return -1;
    }
    memcpy(w->report, w->current, (size_t)c->count * sizeof *w->report);
    for (int k = 0; k < c->store_count; k++) {
        const Store *s = &c->stores[k];
        w->vs[k] = w->v[s->a] - w->v[s->b];
        w->is[k] = w->current[c->count + k];
        if (companions > c->store_count) {
            w->is[k] += w->current[c->count + c->store_count + k]; /* resistor and source together */
        }
        w->report[c->count + k] = w->is[k];
    }
    c->observe(t, w->v, w->report, c->context);
    return 0;
}

static int run(const Transient *c, Work *w, double duration, int steps)
{
    int m = c->store_count;
    Element *r = w->el + c->count, *j = r + m;
    double h = duration / steps;
    memcpy(w->el, c->elements, (size_t)c->count * sizeof *w->el);
    /* t = 0: capacitors hold their voltage and inductors their current. */
    for (int k = 0; k < m; k++) {
        const Store *s = &c->stores[k];
        r[k] = (Element){s->kind == STORE_CAPACITOR ? CIRCUIT_VSOURCE : CIRCUIT_ISOURCE, s->a, s->b,
                         s->initial};
    }
    if (solve(c, w, 0, m) != 0) {
        return -1;
    }
    for (int n = 1; n <= steps; n++) {
        for (int k = 0; k < m; k++) {
            const Store *s = &c->stores[k];
            int capacitor = s->kind == STORE_CAPACITOR;
            double ohm = capacitor ? h / (2 * s->value) : 2 * s->value / h;
            double old = capacitor ? -(w->vs[k] / ohm + w->is[k]) : w->vs[k] / ohm + w->is[k];
            r[k] = (Element){CIRCUIT_RESISTOR, s->a, s->b, ohm};
            j[k] = (Element){CIRCUIT_ISOURCE, s->a, s->b, old};
        }
        if (solve(c, w, duration * n / steps, 2 * m) != 0) {
            return -1;
        }
    }
    return 0;
}

int transient_run(const Transient *circuit, double duration, int steps)
{
    const Transient *c = circuit;
    if (!(duration > 0) || !isfinite(duration) || steps < 1 || c->nodes < 2 || c->count < 0 ||
        c->store_count < 0) {
        return -1;
    }
    for (int k = 0; k < c->store_count; k++) {
        const Store *s = &c->stores[k];
        if ((s->kind != STORE_CAPACITOR && s->kind != STORE_INDUCTOR) || !(s->value > 0) ||
            !isfinite(s->value) || !isfinite(s->initial)) {
            return -1;
        }
    }
    size_t all = (size_t)(c->count + 2 * c->store_count) + 1, stores = (size_t)c->store_count + 1;
    Work w = {calloc(all, sizeof *w.el),        calloc((size_t)c->nodes, sizeof *w.v),
              calloc(all, sizeof *w.current),   calloc(all, sizeof *w.report),
              calloc(stores, sizeof *w.vs),     calloc(stores, sizeof *w.is)};
    int rc = -1;
    if (w.el && w.v && w.current && w.report && w.vs && w.is) {
        rc = run(c, &w, duration, steps);
    }
    release(&w);
    return rc;
}
