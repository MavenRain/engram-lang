#include "kernel.h"

Map *mapping(MapKind k, Type *from, Type *to)
{
    Map *m = allocate(1, sizeof(Map));
    m->kind = k;
    m->source = from;
    m->target = to;
    m->depth = 1;
    return m;
}

static void include(Map *m, Map *child)
{
    if (child && m->depth <= child->depth) {
        if (child->depth >= VALUE_DEPTH)
            unknown("transport composition limit reached");
        m->depth = child->depth + 1;
    }
}

Map *inverse(Map *a)
{
    Map *m;
    if (!a) return NULL;
    if (a->kind == INVERSE) return a->a;
    m = mapping(INVERSE, a->target, a->source);
    include(m, a);
    m->a = a;
    return m;
}

/* Composition is written in traversal order. */
Map *compose(Map *first, Map *second)
{
    Map *m;
    if (!first) return second;
    if (!second) return first;
    if ((second->kind == INVERSE && second->a == first) ||
        (first->kind == INVERSE && first->a == second))
        return NULL;
    m = mapping(COMPOSE, first->source, second->target);
    include(m, first);
    include(m, second);
    m->a = first;
    m->b = second;
    return m;
}

Map *structure(Type *from, Type *to, Map *a, Map *b, Map **rows)
{
    Map *m;
    int i, n = rows ? cardinal(from->a) : 0;
    if (!a && !b) {
        for (i = 0; i < n && !rows[i]; ++i) {}
        if (i == n) return NULL;
    }
    m = mapping(STRUCTURE, from, to);
    m->a = a;
    m->b = b;
    m->rows = rows;
    include(m, a);
    include(m, b);
    for (i = 0; i < n; ++i)
        include(m, rows[i]);
    return m;
}

Value *iso(Map *map)
{
    Value *v = value(ISO, NULL, NULL, NULL);
    v->map = map;
    return v;
}

static int inverse_law(Type *src, Type *dst, Value *f, Value *g)
{
    Type *p = type(PI, src, dst), *q = type(PI, dst, src);
    int i, n = cardinal(src), identity = same_type(src, dst);
    for (i = 0; i < (n < 0 ? 1 : n); ++i) {
        Value *x = n < 0 ? symbol(src) : member(src, i);
        Value *y = apply(p, f, x);
        if (!same_value(src, x, apply(q, g, y)))
            fail("EQUIV_INVERSE", "round trip fails on %s input %d", label(src), i);
        if (identity && !same_value(src, x, y))
            identity = 0;
    }
    return identity;
}

Map *bijection(Type *from, Type *to, Value *f, Value *g)
{
    Map *m;
    int left = inverse_law(from, to, f, g);
    int right = inverse_law(to, from, g, f);
    if (left && right)
        return NULL;
    if (cardinal(from) < 0 || cardinal(to) < 0 || !constant(f) || !constant(g))
        fail("BOUND_DOMAIN", "need a closed permutation or a proved identity");
    m = mapping(BIJECTION, from, to);
    m->forward = f;
    m->backward = g;
    return m;
}

static Value *travel(Map *m, Value *x, int back);

static Map *row_map(Map *m, Value *origin)
{
    return m->rows ? m->rows[position(m->source->a, origin)] : m->b;
}

/* Pull the argument back. Push its result forward in the right fiber. */
static Value *map_function(Map *m, Value *x, int back)
{
    Type *from = back ? m->target : m->source;
    Type *to = back ? m->source : m->target;
    int i, n = cardinal(to->a);
    Value *tab = n < 0 ? NULL : table(n);
    for (i = 0; i < (n < 0 ? 1 : n); ++i) {
        Value *arg = n < 0 ? symbol(to->a) : member(to->a, i);
        Value *old = travel(m->a, arg, !back);
        Value *v = apply(from, x, old);
        v = travel(row_map(m, back ? arg : old), v, back);
        if (n < 0)
            return abstract_value(to->a, arg, v);
        set_row(tab, i, v);
    }
    return tab;
}

static Value *travel(Map *m, Value *x, int back)
{
    Kind k;
    charge();
    if (!m) return x;
    if (m->kind == INVERSE)
        return travel(m->a, x, !back);
    if (m->kind == COMPOSE)
        return back ? travel(m->a, travel(m->b, x, 1), 1)
                    : travel(m->b, travel(m->a, x, 0), 0);
    if (m->kind == BIJECTION) {
        Type *t = type(PI, back ? m->target : m->source, NULL);
        return apply(t, back ? m->backward : m->forward, x);
    }
    k = m->source->kind;
    if (k == PROD || k == DEP_PAIR) {
        Value *a = travel(m->a, x->x, back);
        return pair(a, travel(row_map(m, back ? a : x->x), x->y, back));
    }
    if (k == SUM)
        return value(x->form, travel(x->form == LEFT ? m->a : m->b, x->x, back), NULL, NULL);
    if (k == PI)
        return map_function(m, x, back);
    if (k == TRUNC)
        return value(PROOF, travel(m->a, x->x, back), NULL, NULL);
    if (k == PATH)
        return x;
    if (k == TYPE_PATH || k == EQUIV) {
        Map *pre = back ? m->a : inverse(m->a);
        Map *post = back ? inverse(m->b) : m->b;
        return iso(compose(compose(pre, x->map), post));
    }
    unknown("missing structural transport");
    return NULL;
}

Value *move(Map *m, Value *x)
{
    return travel(m, x, 0);
}

int same_map(Type *source, Map *a, Map *b)
{
    int n, i;
    charge();
    if (a == b) return 1;
    if (!source)
        unknown("missing transport domain");
    n = cardinal(source);
    if (n >= 0) {
        for (i = 0; i < n; ++i) {
            Value *v = member(source, i);
            Type *target = a ? a->target : b->target;
            if (!same_value(target, move(a, v), move(b, v)))
                return 0;
        }
        return 1;
    }
    if ((!a || a->kind == STRUCTURE) && (!b || b->kind == STRUCTURE)) {
        if (!same_map(source->a, a ? a->a : NULL, b ? b->a : NULL))
            return 0;
        if (source->rows || (a && a->rows) || (b && b->rows)) {
            n = cardinal(source->a);
            if (n < 0) return 0;
            for (i = 0; i < n; ++i) {
                Value *x = member(source->a, i);
                if (!same_map(fiber(source, x), a ? row_map(a, x) : NULL,
                              b ? row_map(b, x) : NULL))
                    return 0;
            }
            return 1;
        }
        return same_map(source->b, a ? a->b : NULL, b ? b->b : NULL);
    }
    return 0;
}
