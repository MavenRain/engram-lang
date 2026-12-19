#include "cells.h"

/* Words are in breadth order. Index n is the absorbing extra row.
   Concatenation on these indices is private to the decision procedure. */
typedef struct {
    int n, last;
    int join[ROWS][ROWS];
    int coefficient[ROWS];
    int suffix[ROWS];
    int both[ROWS];
} Contexts;

static void words(Contexts *c, Type *s, Value *v, Value *zero)
{
    int i, j, k = cardinal(s->a), n = series_size(s);
    c->n = n;
    c->last = k ? n : 0;
    for (i = 0; i <= n; ++i) {
        Value *x = i == n ? zero : v->row[i];
        c->join[i][0] = i;
        c->join[i][n] = n;
        for (j = 1; j < n; ++j) {
            int prefix = c->join[i][(j - 1) / k];
            int next = 1 + k * prefix + (j - 1) % k;
            charge();
            c->join[i][j] = next < n ? next : n;
        }
        for (j = 0; j < i; ++j)
            if (same_value(scalar(COEFF), x, v->row[j])) break;
        c->coefficient[i] = j;
    }
}

/* First compare S(xr) for every suffix r. Then compare those complete
   rows for every l at lx. This includes every pair (l,r). All longer
   contexts already agree at zero. No hash or samples decide a path. */
static int equal_row(Contexts *c, int x, int y, int two)
{
    int i;
    for (i = 0; i < c->n; ++i) {
        charge();
        if (two) {
            if (c->suffix[c->join[i][x]] != c->suffix[c->join[i][y]]) return 0;
        } else if (c->coefficient[c->join[x][i]] != c->coefficient[c->join[y][i]]) {
            return 0;
        }
    }
    return 1;
}

static int partition(Contexts *c, int two)
{
    int i, j, n = 0;
    int *classes = two ? c->both : c->suffix;
    for (i = 0; i <= c->last; ++i) {
        for (j = 0; j < i; ++j)
            if (equal_row(c, i, j, two)) break;
        classes[i] = j == i ? n++ : classes[j];
    }
    return n;
}

static int *slots(int n)
{
    int i, *v = allocate((size_t)n, sizeof(int));
    for (i = 0; i < n; ++i) v[i] = -1;
    return v;
}

static void install(int *slot, int index)
{
    charge();
    if (*slot >= 0 && *slot != index) unknown("inconsistent history congruence");
    *slot = index;
}

static int act(History *h, int x, int y)
{
    charge();
    if (x < 0 || x >= h->states || y < 0 || y >= h->both->size)
        unknown("missing context action");
    return h->act[x * h->both->size + y];
}

static void check_actions(History *h)
{
    Algebra *p = h->both;
    int i, j, k;
    check_product(p, 0);
    for (i = 0; i < p->size; ++i)
        for (j = 0; j < p->size; ++j)
            if (h->right[product(p, i, j)] != act(h, h->right[i], j))
                unknown("right projection disagrees with multiplication");
    for (i = 0; i < h->states; ++i)
        if (act(h, i, p->unit) != i)
            unknown("empty action changed a residual");
    /* The product row is independent of the state. The first action
       is independent of k. Still check every triple on both passes. */
    for (j = 0; j < p->size; ++j) {
        int row[ROWS];
        for (k = 0; k < p->size; ++k) row[k] = product(p, j, k);
        for (i = 0; i < h->states; ++i) {
            int after = act(h, i, j);
            for (k = 0; k < p->size; ++k)
                if (act(h, after, k) != act(h, i, row[k]))
                    unknown("right action disagrees with composition");
        }
    }
}

/* Every pair of representatives must give the same class product and
   the same action on the right state. The empty suffix fixes output. */
static History *histories(Type *s, Value *v)
{
    Contexts *c = allocate(1, sizeof(Contexts));
    History *h = allocate(1, sizeof(History));
    Algebra *p;
    Value *zero = compute(GATE, number(0), NULL, NULL);
    int i, j, k = cardinal(s->a);
    if (!constant(v))
        fail("BOUND_SERIES", "history equality needs closed coefficients");
    words(c, s, v, zero);
    h->states = partition(c, 0);
    h->both = p = algebra(k, partition(c, 1));
    h->right = slots(p->size);
    h->act = slots(h->states * p->size);
    h->output = allocate((size_t)h->states, sizeof(Value *));
    p->unit = c->both[0];
    for (i = 0; i < k; ++i)
        p->gen[i] = c->both[c->n == 1 ? c->n : 1 + i];
    for (i = 0; i < p->size * p->size; ++i)
        p->product[i] = -1;
    for (i = 0; i <= c->last; ++i) {
        int x = c->both[i], r = c->suffix[i];
        Value *e = i == c->n ? zero : v->row[i];
        install(&h->right[x], r);
        if (h->output[r] && !same_value(scalar(COEFF), h->output[r], e))
            unknown("empty observation changed within a right state");
        h->output[r] = e;
        for (j = 0; j <= c->last; ++j) {
            int y = c->both[j], z = c->join[i][j];
            install(&p->product[x * p->size + y], c->both[z]);
            install(&h->act[r * p->size + y], c->suffix[z]);
        }
    }
    check_actions(h);
    h->coefficients = v;
    return h;
}

static Type *classes(Kind kind, Type *series, Value *v, History *h)
{
    Type *t = type(kind, series, NULL);
    t->left = v;
    t->history = h;
    t->limit = (Nat)(kind == SUFFIX ? h->states : h->both->size);
    return t;
}

Box *history_type(Kind k, Box *s)
{
    Type *t;
    Value *v;
    outer(s, SERIES);
    t = fixed(s);
    v = s->p[0].value;
    /* The exact type fixes the alphabet and budget. Reuse only the
       same immutable value in this arena, after every check finished.
       An earlier class retains its own table if the cache changes. */
    if (!t->history || t->history->coefficients != v)
        t->history = histories(t, v);
    return flat(classes(k, t, v, t->history), NULL);
}

Box *observe_state(Box *x)
{
    Type *t = fixed(x);
    History *h = t->history;
    Algebra *p = h->both;
    int i, r = rank_of(t, x->p[0].value);
    Value *next = table(p->letters);
    Type *obs = type(PROD, scalar(COEFF), type(PI, t->a->a, t));
    for (i = 0; i < p->letters; ++i)
        set_row(next, i, number((Nat)act(h, r, p->gen[i])));
    return flat(obs, pair(h->output[r], next));
}

Box *history_term(Context c, Expr *e)
{
    const char *s = head(e);
    Box *x, *y;
    Type *t, *r;
    History *h;
    int row;
    arity(e, is(s, "State.act") ? 2 : 1);
    x = term(c, ARG(0), NULL);
    if (is(s, "State.start")) {
        r = ROOT(history_type(SUFFIX, x));
        h = r->history;
        return flat(r, number((Nat)h->right[h->both->unit]));
    }
    if (is(s, "State.right")) {
        outer(x, CONTEXTS);
        t = fixed(x);
        h = t->history;
        r = classes(SUFFIX, t->a, t->left, h);
        row = h->right[rank_of(t, x->p[0].value)];
    } else {
        outer(x, SUFFIX);
        r = fixed(x);
        h = r->history;
        t = classes(CONTEXTS, r->a, r->left, h);
        y = term(c, ARG(1), flat(t, NULL));
        row = act(h, rank_of(r, x->p[0].value), rank_of(t, y->p[0].value));
    }
    return flat(r, number((Nat)row));
}
