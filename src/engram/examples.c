#include "cells.h"
#include "similarity.h"

/* The toy vocabulary has room for one extra closing action in
   the bounded function table. Project, revision and occurrence
   coordinates are finite names supplied by the toy instance. */
static Type *origin(void)
{
    Type *id = fin(65536);
    return type(PROD, id, type(PROD, id, id));
}

static Type *descriptor(void)
{
    return type(PROD, fin(ROWS), scalar(BOOL));
}

static Type *actions(unsigned vocabulary)
{
    return type(SUM, fin(vocabulary), scalar(UNIT));
}

static Type *counts(unsigned vocabulary)
{
    return type(PI, actions(vocabulary), scalar(RATIONAL));
}

static unsigned vocabulary_size(Context c, Expr *e)
{
    return fixed_extent(c, e, ROWS - 1, "BOUND_VOCAB");
}

Box *example_type(Context c, Expr *e)
{
    const char *s = head(e);
    Type *key, *item, *bag;
    unsigned vocabulary;
    if (is(s, "Origin") || is(s, "Descriptor")) {
        arity(e, 0);
        return flat(is(s, "Origin") ? origin() : descriptor(), NULL);
    }
    if (is(s, "Counts")) {
        arity(e, 1);
        return flat(counts(vocabulary_size(c, ARG(0))), NULL);
    }
    if (!is(s, "Example") && !is(s, "Memory")) return NULL;
    arity(e, 2);
    key = key_space(fixed_extent(c, ARG(0), KEY_WIDTH, "BOUND_KEY"));
    vocabulary = vocabulary_size(c, ARG(1));
    item = type(PROD, origin(), type(PROD, descriptor(), type(PROD, key, actions(vocabulary))));
    if (is(s, "Example")) return flat(item, NULL);
    bag = type(MEMORY, item, key);
    bag->limit = vocabulary;
    return flat(bag, NULL);
}

static int origin_order(Value *x, Value *y)
{
    if (x->x->lo != y->x->lo) return x->x->lo < y->x->lo ? -1 : 1;
    if (x->y->x->lo != y->y->x->lo)
        fail("MEMORY_REVISION", "two revisions selected for one project");
    return (x->y->y->lo > y->y->y->lo) - (x->y->y->lo < y->y->y->lo);
}

/* Sort the finite presentation by origin. Replaying an origin must
   give exactly the same example. Equal keys do not identify origins. */
static Box *bag_literal(Context c, Expr *e, Box *want)
{
    Type *t = fixed(want);
    Value *rows[MAX_ARGS], *bag;
    int i, size = 0;
    for (i = 0; i < e->argc; ++i) {
        int at = 0, j;
        Value *x = term(c, ARG(i), flat(t->a, NULL))->p[0].value;
        if (!constant(x)) fail("BOUND_DOMAIN", "expected a closed memory occurrence");
        while (at < size && origin_order(rows[at]->x, x->x) < 0) ++at;
        if (at < size && !origin_order(rows[at]->x, x->x)) {
            if (!same_value(t->a, rows[at], x))
                fail("MEMORY_ORIGIN", "conflicting labels, sites or keys for one origin");
            continue;
        }
        for (j = size; j > at; --j) rows[j] = rows[j - 1];
        rows[at] = x;
        ++size;
    }
    bag = table(size);
    for (i = 0; i < size; ++i) set_row(bag, i, rows[i]);
    return flat(t, bag);
}

static Box *lookup_term(Context c, Expr *e)
{
    Box *memory;
    Type *t, *site;
    Value *k, *bag, *required, *query, *out;
    IntegerKey x, keys[MAX_ARGS];
    Neighbor eligible[MAX_ARGS];
    unsigned n = 0, i, ring = 1, vocabulary;
    Scan scan;
    arity(e, 4);
    k = term(c, ARG(0), flat(scalar(NAT), NULL))->p[0].value;
    memory = term(c, ARG(1), NULL);
    outer(memory, MEMORY);
    t = fixed(memory);
    site = descriptor();
    required = term(c, ARG(2), flat(site, NULL))->p[0].value;
    query = term(c, ARG(3), flat(type(SUM, scalar(UNIT), t->b), NULL))->p[0].value;
    bag = memory->p[0].value;
    if (!number_known(k) || !constant(required) || !constant(query) || !constant(bag))
        fail("BOUND_DOMAIN", "expected a closed finite lookup");
    if (query->form == RIGHT) read_guest_key(query->x, &x);
    for (i = 0; i < (unsigned)bag->count; ++i) {
        Value *row = bag->row[i]->y, *label_ = row->y->y;
        Action action = {1, 0};
        if (!required->y->lo || !same_value(site, required, row->x)) continue;
        if (label_->form == LEFT) {
            action.end = 0;
            action.token = (unsigned)label_->x->lo;
        }
        read_guest_key(row->y->x, &keys[n]);
        eligible[n] = (Neighbor){&keys[n], action, i, {0, 0, 0}};
        ++n;
    }
    while (ring < t->b->limit) ring *= 2;
    vocabulary = (unsigned)t->limit;
    scan = lookup_exact(query->form == RIGHT ? &x : NULL, ring, k->lo,
                        eligible, n, vocabulary);
    out = table((int)vocabulary + 1);
    for (i = 0; i <= vocabulary; ++i)
        set_row(out, (int)i, guest_count(&scan.votes[i]));
    return flat(counts(vocabulary), out);
}

Box *example_term(Context c, Expr *e, Box *want)
{
    const char *s = head(e);
    if (is(s, "pack") && want && KIND(want) == MEMORY)
        return bag_literal(c, e, want);
    if (is(s, "lookup")) return lookup_term(c, e);
    return NULL;
}
