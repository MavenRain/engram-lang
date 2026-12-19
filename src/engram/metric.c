#include "cells.h"
#include "similarity.h"

unsigned fixed_extent(Context c, Expr *e, unsigned limit, const char *code)
{
    Value *v = term(c, e, flat(scalar(NAT), NULL))->p[0].value;
    if (!number_known(v) || !v->lo || v->lo > limit)
        fail(code, "expected a closed extent from 1 to %u", limit);
    return (unsigned)v->lo;
}

Type *key_space(unsigned dimension)
{
    Type *t = type(KEY, NULL, NULL);
    t->limit = dimension;
    return t;
}

static Type *integer(void)
{
    return type(SUM, fin(GRAM_LIMIT + 1u), fin(GRAM_LIMIT));
}

Box *metric_type(Context c, Expr *e)
{
    const char *s = head(e);
    if (is(s, "Key")) {
        arity(e, 1);
        return flat(key_space(fixed_extent(c, ARG(0), KEY_WIDTH, "BOUND_KEY")), NULL);
    }
    if (is(s, "Gram") || is(s, "Z")) {
        arity(e, 0);
        return flat(is(s, "Gram") ? scalar(GRAM) : integer(), NULL);
    }
    return example_type(c, e);
}

static Nat known(Value *v)
{
    if (!number_known(v))
        fail("BOUND_DOMAIN", "expected a closed integer observation");
    return v->lo;
}

/* Both injections are canonical. The right payload is the predecessor
   of a strictly positive magnitude. Zero has one representation. */
static int64_t signed_value(Value *v)
{
    int64_t n = (int64_t)known(v->x);
    return v->form == LEFT ? n : -1 - n;
}

static Value *key_value(const IntegerKey *key)
{
    unsigned i;
    Value *v = table((int)key->dimension);
    for (i = 0; i < key->dimension; ++i)
        set_row(v, (int)i, number((Nat)(key->part[i] + KEY_LIMIT)));
    return v;
}

void read_guest_key(Value *v, IntegerKey *key)
{
    int i;
    if (v->form != TABLE || v->count < 1 || v->count > (int)KEY_WIDTH)
        unknown("missing key coordinates");
    key->dimension = (unsigned)v->count;
    for (i = 0; i < v->count; ++i) {
        Nat p = known(v->row[i]);
        if (p > 2u * KEY_LIMIT) fail("KEY_RANGE", "invalid signed coordinate");
        key->part[i] = (int32_t)p - KEY_LIMIT;
    }
    key->norm = squared_norm(key);
    if (!key->norm) fail("KEY_ZERO", "a key requires a positive norm");
}

static Box *key_literal(Context c, Expr *e, Box *want)
{
    Type *t = fixed(want);
    IntegerKey key = {0};
    Value *v;
    unsigned i;
    arity(e, 1);
    key.dimension = (unsigned)t->limit;
    v = term(c, ARG(0), flat(type(PI, fin(t->limit), integer()), NULL))->p[0].value;
    for (i = 0; i < key.dimension; ++i) {
        int64_t p = signed_value(v->row[i]);
        if (p < -KEY_LIMIT || p > KEY_LIMIT)
            fail("KEY_RANGE", "coordinate %u exceeds the signed bound", i);
        key.part[i] = (int32_t)p;
    }
    key.norm = squared_norm(&key);
    if (!key.norm) fail("KEY_ZERO", "a zero vector is an absent key");
    return flat(t, key_value(&key));
}

static Box *rounded(Context c, Expr *e)
{
    IntegerKey key = {0};
    unsigned i, scale;
    Type *t, *q = scalar(RATIONAL);
    Value *v;
    arity(e, 3);
    key.dimension = fixed_extent(c, ARG(0), KEY_WIDTH, "BOUND_KEY");
    scale = fixed_extent(c, ARG(1), 65536, "KEY_SCALE");
    t = type(PI, fin(key.dimension), type(SUM, q, q));
    v = term(c, ARG(2), flat(t, NULL))->p[0].value;
    for (i = 0; i < key.dimension; ++i) {
        Value *entry = v->row[i], *m = entry->x;
        Nat a = known(m->x), b = known(m->y);
        double p;
        if (a > (UINT64_C(1) << 32) || b > (UINT64_C(1) << 32) || !b || (b & (b-1u)))
            fail("KEY_DYADIC", "expected a small binary fraction");
        p = (double)a / (double)b;
        if (!round_component(entry->form == LEFT ? p : -p, scale, &key.part[i]))
            fail("KEY_RANGE", "rounded coordinate %u exceeds the signed bound", i);
    }
    key.norm = squared_norm(&key);
    t = type(SUM, scalar(UNIT), key_space(key.dimension));
    return flat(t, key.norm ? value(RIGHT, key_value(&key), NULL, NULL)
                            : value(LEFT, number(0), NULL, NULL));
}

static Value *triple(int64_t dot, Nat a, Nat b)
{
    if (!a || !b || a > GRAM_LIMIT || b > GRAM_LIMIT)
        fail("GRAM_NORM", "expected two positive bounded norms");
    return pair(number((Nat)(dot + GRAM_LIMIT)), pair(number(a), number(b)));
}

static Box *gram_literal(Context c, Expr *e)
{
    int64_t m;
    Nat a, b;
    Box *nat = flat(scalar(NAT), NULL);
    arity(e, 3);
    m = signed_value(term(c, ARG(0), flat(integer(), NULL))->p[0].value);
    a = known(term(c, ARG(1), nat)->p[0].value);
    b = known(term(c, ARG(2), nat)->p[0].value);
    return flat(scalar(GRAM), triple(m, a, b));
}

/* Normalize the open law in the same bounded Nat language as the
   rest of the kernel. For u=x+B and v=y+B, the signed product is
   uv+B^2 minus B(u+v). Balance the sums before taking the difference.
   The bias for a dot is the largest absolute dot. For a square it
   is zero. In either case the subtraction is exact. */
static Value *sum(Value **v, unsigned size)
{
    unsigned half;
    if (!size) return number(0);
    if (size == 1) return v[0];
    half = size / 2;
    return compute(ADD, sum(v, half), sum(v + half, size - half), NULL);
}

static Value *bilinear(Value *x, Value *y, unsigned ring, Nat bias)
{
    Value *positive[KEY_WIDTH], *negative[KEY_WIDTH];
    unsigned i, j, count = 0, d = (unsigned)x->count;
    for (i = 0; i < d; ++i) {
        for (j = 0; j < d; ++j) {
            Value *u, *v, *a, *b;
            Monomial term_ij = {i == j ? 0u : 1u, 1};
            if (ring) term_ij = times_star(i, j, ring);
            if (term_ij.degree) continue;
            if (count >= d) unknown("too many constant terms");
            u = x->row[i];
            v = y->row[j];
            a = compute(ADD, compute(MUL, u, v, NULL), number(KEY_LIMIT * KEY_LIMIT), NULL);
            b = compute(MUL, number(KEY_LIMIT), compute(ADD, u, v, NULL), NULL);
            positive[count] = term_ij.sign > 0 ? a : b;
            negative[count++] = term_ij.sign > 0 ? b : a;
        }
    }
    return compute(SUB, compute(ADD, number(bias), sum(positive, count), NULL),
                   sum(negative, count), NULL);
}

static Box *gram_term(Context c, Expr *e, int ring)
{
    Box *a;
    Value *x, *y, *result;
    unsigned n = 0;
    arity(e, 2 + ring);
    a = term(c, ARG(ring), NULL);
    outer(a, KEY);
    (void)fixed(a);
    x = a->p[0].value;
    y = term(c, ARG(ring + 1), a)->p[0].value;
    if (ring) {
        n = fixed_extent(c, ARG(0), RING_LIMIT, "BOUND_RING");
        check_ring((unsigned)ROOT(a)->limit, n);
    }
    if (constant(x) && constant(y)) {
        IntegerKey u, v;
        GramTriple g;
        read_guest_key(x, &u);
        read_guest_key(y, &v);
        g = ring ? ring_gram(&u, &v, n) : direct_gram(&u, &v);
        result = triple(g.dot, g.left, g.right);
    } else {
        Value *m = bilinear(x, y, n, GRAM_LIMIT);
        Value *u = bilinear(x, x, n, 0);
        Value *v = bilinear(y, y, n, 0);
        result = pair(m, pair(u, v));
    }
    return flat(scalar(GRAM), result);
}

static Box *kernel_term(Context c, Expr *e)
{
    Value *v;
    GramTriple g;
    Weight q;
    arity(e, 1);
    v = term(c, ARG(0), flat(scalar(GRAM), NULL))->p[0].value;
    g.dot = (int64_t)known(v->x) - GRAM_LIMIT;
    g.left = (uint32_t)known(v->y->x);
    g.right = (uint32_t)known(v->y->y);
    q = kernel_weight(g);
    return flat(scalar(RATIONAL), compute(RAT, number(q.numerator), number(q.denominator), NULL));
}

Box *metric_term(Context c, Expr *e, Box *want)
{
    const char *s = head(e);
    if (is(s, "pack") && want && KIND(want) == KEY)
        return key_literal(c, e, want);
    if (is(s, "pack") && want && KIND(want) == GRAM)
        return gram_literal(c, e);
    if (is(s, "Key.round")) return rounded(c, e);
    if (is(s, "gram")) return gram_term(c, e, 1);
    if (is(s, "Gram.direct")) return gram_term(c, e, 0);
    if (is(s, "kernel")) return kernel_term(c, e);
    return example_term(c, e, want);
}
