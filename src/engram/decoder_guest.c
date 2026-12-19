#include "cells.h"
#include "law.h"

/* Closed kernel observations of the same finite decoder used for GGUF.
   The alphabet needs one more row for the closing action. */
static Type *actions(Type *letters)
{
    int count = cardinal(letters);
    if (count < 0 || count >= ROWS)
        fail("BOUND_VOCAB", "need a finite alphabet with room for end");
    return type(SUM, letters, scalar(UNIT));
}

static Type *weights(Type *letters)
{
    return type(PI, actions(letters), scalar(RATIONAL));
}

static Exact read_q(Value *x)
{
    if (x->form != FRACTION || !number_known(x->x) || !number_known(x->y))
        fail("BOUND_DOMAIN", "expected a closed rational observation");
    return fraction(x->x->lo, x->y->lo);
}

static Value *as_q(Exact x)
{
    if (x.large) fail("BOUND_DECODE", "exact result exceeds the guest Q limb");
    return compute(RAT, number(x.n), number(x.d), NULL);
}

static Value *as_e(Coefficient x)
{
    return pair(number((Nat)x.legal), as_q(x.mass));
}

static void read_counts(Type *t, Value *v, Exact *out, int normalize)
{
    int i, n = cardinal(t->a);
    Exact total = q_zero;
    for (i = 0; i < n; ++i) {
        out[i] = read_q(apply(t, v, member(t->a, i)));
        if (normalize) total = plus_q(total, out[i]);
    }
    if (normalize && !equal_q(total, q_one))
        fail("DISTRIBUTION", "action masses must sum to one including end");
}

static Box *interpolate(Context c, Expr *e)
{
    Exact alpha, base[ROWS], votes[ROWS], total = q_zero;
    Type *t, *f;
    Box *b, *v;
    Mixture mix;
    Value *out;
    int i, n;
    arity(e, 3);
    alpha = read_q(term(c, ARG(0), flat(scalar(RATIONAL), NULL))->p[0].value);
    b = term(c, ARG(1), NULL);
    t = fixed(b);
    if (t->kind != PI || t->a->kind != SUM)
        fail("TYPE_MISMATCH", "expected a distribution on text and end");
    f = weights(t->a->a);
    require_type(flat(f, NULL), b);
    v = term(c, ARG(2), flat(f, NULL));
    n = cardinal(f->a);
    read_counts(f, b->p[0].value, base, 1);
    read_counts(f, v->p[0].value, votes, 0);
    mix = mixture(alpha, votes, (unsigned)n);
    out = table(n);
    for (i = 0; i < n; ++i) {
        Exact p = mixed(mix, base[i], votes[i]);
        total = plus_q(total, p);
        set_row(out, i, as_q(p));
    }
    if (!equal_q(total, q_one)) unknown("mixture normalization failed");
    return flat(f, out);
}

static Box *as_series(Type *t, Language tree, int emit)
{
    unsigned i;
    Value *s = table((int)tree.count);
    if (emit && verdict(tree.v[0].total) != CERTIFIED)
        fail("NO_SUPPORT", "emission needs a positive total mass");
    for (i = 0; i < tree.count; ++i) {
        Coefficient x = tree.v[i].word;
        if (emit) x.mass = tree.v[i].emitted;
        set_row(s, (int)i, as_e(x));
    }
    return flat(t, s);
}

/* The finite machine supplies the exact decision for the completed
   word, its normalized forecast and the transition on text. Each
   history gets its own product even at a repeated machine state. */
static Box *words(Context c, Expr *e, Box *want)
{
    Box *seed, *machine;
    Type *t, *a, *forecasts, *transition, *f;
    int states, i, j, k;
    Language tree;
    Value *at[ROWS];
    Exact *p;
    arity(e, 2);
    outer(want, SERIES);
    t = fixed(want);
    k = cardinal(t->a);
    seed = term(c, ARG(1), NULL);
    a = fixed(seed);
    states = cardinal(a);
    if (states < 1 || !constant(seed->p[0].value))
        fail("BOUND_DOMAIN", "expected a closed finite predictor state");
    forecasts = weights(t->a);
    transition = type(PI, t->a, a);
    f = type(PI, a, type(PROD, scalar(BOOL), type(PROD, forecasts, transition)));
    machine = term(c, ARG(0), flat(f, NULL));
    if (!constant(machine->p[0].value))
        fail("BOUND_DOMAIN", "expected a closed prediction machine");
    p = allocate((size_t)states * (size_t)(k+1), sizeof(Exact));
    for (i = 0; i < states; ++i) {
        Value *row = apply(f, machine->p[0].value, member(a, i));
        read_counts(forecasts, row->y->x, p + i * (k+1), 1);
    }
    tree = language((unsigned)k, (unsigned)series_size(t));
    at[0] = seed->p[0].value;
    for (i = 0; i < (int)tree.count; ++i) {
        Value *row = apply(f, machine->p[0].value, at[i]);
        Exact *dist = p + position(a, at[i]) * (k+1);
        if (!number_known(row->x)) fail("BOUND_DOMAIN", "open membership decision");
        tree.v[i].close = row->x->lo ? (Coefficient){1, dist[k]} : exclude();
        if (1 + i*k >= (int)tree.count) continue;
        for (j = 0; j < k; ++j) {
            int child = 1 + i*k + j;
            at[child] = apply(transition, row->y->y, member(t->a, j));
            tree.v[child].incoming = dist[j];
        }
    }
    condition(tree);
    return as_series(t, tree, 0);
}

/* Observe J on the full action type. Its first projection is exactly
   Live. The certified mass function extends by zero outside Live. */
static Box *report(Type *t, Language tree)
{
    Type *act = actions(t->a), *unit = scalar(UNIT);
    Type *branches = type(PI, act, scalar(COEFF));
    Type *cases = type(SUM, unit, type(SUM, unit, weights(t->a)));
    int i, k = (int)tree.letters;
    Value *j = table(k+1), *q = table(k+1), *answer = NULL;
    Vertex *v = tree.v;
    for (i = 0; i < k; ++i) {
        set_row(j, i, as_e(t->limit ? v[i+1].branch : exclude()));
        set_row(q, i, as_q(t->limit ? v[i+1].choice : q_zero));
    }
    set_row(j, k, as_e(v->close));
    set_row(q, k, as_q(v->end_choice));
    switch (verdict(v->total)) {
    case NO_COMPLETION: answer = value(LEFT, number(0), NULL, NULL); break;
    case UNSUPPORTED:
        answer = value(RIGHT, value(LEFT, number(0), NULL, NULL), NULL, NULL);
        break;
    case CERTIFIED: answer = value(RIGHT, value(RIGHT, q, NULL, NULL), NULL, NULL); break;
    }
    return flat(type(PROD, branches, cases), pair(j, answer));
}

Box *decode_term(Context c, Expr *e, Box *want)
{
    const char *s = head(e);
    Type *t;
    Box *arg;
    Value *v;
    Language tree;
    unsigned i;
    if (is(s, "mix")) return interpolate(c, e);
    if (is(s, "words")) return words(c, e, want);
    if (!is(s, "tot") && !is(s, "step") && !is(s, "emit")) return NULL;
    arity(e, 1);
    arg = term(c, ARG(0), NULL);
    outer(arg, SERIES);
    t = fixed(arg);
    v = arg->p[0].value;
    if (!constant(v)) fail("BOUND_DOMAIN", "expected a closed bounded series");
    tree = language((unsigned)cardinal(t->a), (unsigned)series_size(t));
    for (i = 0; i < tree.count; ++i) {
        Value *x = v->row[i];
        tree.v[i].incoming = q_one;
        tree.v[i].close = (Coefficient){x->x->lo != 0, read_q(x->y)};
    }
    condition(tree);
    if (is(s, "tot")) return flat(scalar(COEFF), as_e(tree.v->total));
    if (is(s, "emit")) return as_series(t, tree, 1);
    return report(t, tree);
}
