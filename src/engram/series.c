#include "cells.h"

/* Breadth order has root 0 and child i*k+1+t. Reserve one further
   row for the zero derivative of every word longer than the bound. */
int series_size(Type *s)
{
    int k = cardinal(s->a), n = 1;
    Nat i;
    if (k < 0 || s->limit > STEPS)
        fail("BOUND_SERIES", "need a finite alphabet and a budget up to %d", STEPS);
    if (!k) return n;
    for (i = 0; i < s->limit; ++i) {
        charge();
        if (n > (ROWS - 2) / k)
            fail("BOUND_SERIES", "the word table plus the dead row exceeds %d", ROWS);
        n = 1 + k * n;
    }
    return n;
}

Box *series_type(Context c, Expr *e)
{
    int action = is(head(e), "A");
    Type *letters, *t;
    Box *bound;
    arity(e, action ? 1 : 2);
    letters = fixed(read_type(c, ARG(0)));
    if (cardinal(letters) < 0)
        fail("BOUND_SERIES", "the alphabet needs an exact enumeration");
    if (action) return flat(type(SUM, letters, scalar(UNIT)), NULL);
    bound = term(c, ARG(1), flat(scalar(NAT), NULL));
    if (!number_known(bound->p[0].value))
        fail("BOUND_SERIES", "expected a closed budget");
    t = type(SERIES, letters, NULL);
    t->limit = bound->p[0].value->lo;
    location = e->at;
    (void)series_size(t);
    return flat(t, NULL);
}

static Type *child_type(Type *t)
{
    Type *child = type(SERIES, t->a, NULL);
    child->limit = t->limit ? t->limit - 1 : 0;
    return child;
}

static Type *observation(Type *letters, Type *child)
{
    return type(PROD, scalar(COEFF), type(PI, letters, child));
}

static Value *zero(void)
{
    return compute(GATE, number(0), NULL, NULL);
}

/* Prefix t to a word in a child table. The parent extent has already
   been checked. A positive budget and an actual token are required. */
static int prefix(int k, int token, int i)
{
    int n, power = 1;
    for (n = i; n; n = (n - 1) / k) {
        charge();
        power *= k;
    }
    return i + (1 + token) * power;
}

static Box *observe_series(Box *x)
{
    Type *t = fixed(x), *child = child_type(t);
    Value *s = x->p[0].value;
    int i, g, k = cardinal(t->a), count = series_size(child);
    Value *children = table(k);
    for (g = 0; g < k; ++g) {
        Value *v = table(count);
        for (i = 0; i < count; ++i)
            set_row(v, i, t->limit ? s->row[prefix(k, g, i)] : zero());
        set_row(children, g, v);
    }
    return flat(observation(t->a, child), pair(s->row[0], children));
}

static Box *assemble(Context c, Expr *e, Box *want)
{
    Box *root, *children;
    Type *t, *child, *f;
    Value *s;
    int k, g, i, count;
    arity(e, 2);
    outer(want, SERIES);
    t = fixed(want);
    k = cardinal(t->a);
    child = child_type(t);
    count = series_size(child);
    f = type(PI, t->a, child);
    root = term(c, ARG(0), flat(scalar(COEFF), NULL));
    children = term(c, ARG(1), flat(f, NULL));
    s = table(series_size(t));
    set_row(s, 0, root->p[0].value);
    for (g = 0; g < k; ++g) {
        Value *v = apply(f, children->p[0].value, member(t->a, g));
        for (i = 0; i < count; ++i) {
            if (t->limit)
                set_row(s, prefix(k, g, i), v->row[i]);
            else if (!same_value(scalar(COEFF), v->row[i], zero()))
                fail("SERIES_BOUNDARY", "a derivative at budget zero must vanish");
        }
    }
    return flat(t, s);
}

static Box *unroll(Context c, Expr *e, Box *want)
{
    Box *seed, *step;
    Type *t, *a, *obs, *f;
    Value *s, *nodes[ROWS];
    int i, k;
    arity(e, 2);
    outer(want, SERIES);
    t = fixed(want);
    k = cardinal(t->a);
    seed = term(c, ARG(1), NULL);
    a = fixed(seed);
    if (cardinal(a) < 1)
        fail("BOUND_UNFOLD", "the machine needs an inhabited finite state space");
    obs = observation(t->a, a);
    f = type(PI, a, obs);
    step = term(c, ARG(0), flat(f, NULL));
    s = table(series_size(t));
    for (i = 0; i < s->count; ++i) {
        Value *state = seed->p[0].value;
        if (i) {
            int parent = (i - 1) / k;
            Value *letter = member(t->a, (i - 1) % k);
            state = apply(obs->b, nodes[parent]->y, letter);
        }
        nodes[i] = apply(f, step->p[0].value, state);
        set_row(s, i, nodes[i]->x);
    }
    return flat(t, s);
}

static Box *coefficient(Context c, Expr *e)
{
    Box *x, *word, *indices;
    Type *s, *domain, *w;
    Nat i;
    int index = 0, k;
    arity(e, 2);
    x = term(c, ARG(0), NULL);
    outer(x, SERIES);
    s = fixed(x);
    word = term(c, ARG(1), NULL);
    outer(word, PI);
    indices = project(word, 0);
    outer(indices, FIN);
    domain = fixed(indices);
    w = type(PI, domain, s->a);
    require_type(flat(w, NULL), word);
    if (domain->limit > STEPS)
        fail("BOUND_UNFOLD", "word length exceeds %d", STEPS);
    if (domain->limit > s->limit)
        return flat(scalar(COEFF), zero());
    k = cardinal(s->a);
    for (i = 0; i < domain->limit; ++i) {
        Value *token = apply(w, word->p[0].value, number(i));
        index = index * k + 1 + position(s->a, token);
    }
    return flat(scalar(COEFF), x->p[0].value->row[index]);
}

Box *series_term(Context c, Expr *e, Box *want)
{
    const char *name = head(e);
    Box *x;
    if (is(name, "end")) {
        arity(e, 0);
        outer(want, SUM);
        require_type(flat(scalar(UNIT), NULL), project(want, 1));
        if (cardinal(fixed(project(want, 0))) < 0)
            fail("BOUND_SERIES", "end needs a finite alphabet");
        return section_from(want, value(RIGHT, number(0), NULL, NULL));
    }
    if (is(name, "Series.at")) return coefficient(c, e);
    if (is(name, "in")) return assemble(c, e, want);
    if (is(name, "unfold")) return unroll(c, e, want);
    arity(e, 1);
    x = term(c, ARG(0), NULL);
    if (KIND(x) == SUFFIX) return observe_state(x);
    outer(x, SERIES);
    return observe_series(x);
}
