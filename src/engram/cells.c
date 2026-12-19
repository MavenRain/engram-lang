#include "cells.h"

int is_model(Kind k)
{
    return k == WORD_MODEL || k == BAG_MODEL;
}

int is_class(Kind k)
{
    return k == CELL || k == CONTEXTS || k == SUFFIX;
}

/* Operations use the displayed presentation. A change of coordinates
   must first go through its checked comparison, as for other projections. */
Type *fixed(Box *x)
{
    if (!x) fail("TYPE_EXPECT", "annotate the presentation");
    require_type(flat(ROOT(x), NULL), x);
    return ROOT(x);
}

int rank_of(Type *t, Value *v)
{
    if (!is_class(t->kind) || !number_known(v) || v->lo >= t->limit)
        fail("BOUND_CELL", "need a known class of a checked presentation");
    return (int)v->lo;
}

Algebra *algebra(int letters, int size)
{
    Algebra *p = allocate(1, sizeof(Algebra));
    if (letters < 0 || letters > ROWS || size < 1 || size > ROWS)
        unknown("invalid finite algebra extent");
    p->letters = letters;
    p->size = size;
    p->gen = allocate((size_t)letters, sizeof(int));
    p->product = allocate((size_t)size, (size_t)size * sizeof(int));
    return p;
}

Algebra *monoid(Type *t)
{
    if (t->kind == CELL) return t->left->algebra;
    if (t->kind == CONTEXTS) return t->history->both;
    fail("TYPE_MISMATCH", "expected a two-sided monoid, got %s", label(t));
    return NULL;
}

int product(Algebra *p, int x, int y)
{
    charge();
    if (x < 0 || y < 0 || x >= p->size || y >= p->size)
        unknown("product outside the checked range");
    return p->product[x * p->size + y];
}

int same_model(Algebra *a, Algebra *b)
{
    int i;
    if (a == b) return 1;
    if (a->size != b->size || a->letters != b->letters || a->unit != b->unit)
        return 0;
    for (i = 0; i < a->letters; ++i) {
        charge();
        if (a->gen[i] != b->gen[i]) return 0;
    }
    for (i = 0; i < a->size * a->size; ++i) {
        charge();
        if (a->product[i] != b->product[i]) return 0;
    }
    return 1;
}

/* The unit and the prefix edges present every class. The order of a
   search is immaterial. Descent checks all edges, including revisits. */
static int generated(Algebra *p)
{
    int seen[ROWS] = {0}, queue[ROWS], i, g, n = 1;
    queue[0] = p->unit;
    seen[p->unit] = 1;
    for (i = 0; i < n; ++i) {
        for (g = 0; g < p->letters; ++g) {
            int y = product(p, p->gen[g], queue[i]);
            if (!seen[y]) {
                seen[y] = 1;
                queue[n++] = y;
            }
        }
    }
    return n == p->size;
}

static const char *violation(Algebra *p, int bag)
{
    int x, y, z;
    for (x = 0; x < p->size; ++x) {
        if (product(p, p->unit, x) != x || product(p, x, p->unit) != x)
            return "CELL_UNIT";
        for (y = 0; y < p->size; ++y) {
            int xy = product(p, x, y);
            if (bag && xy != product(p, y, x)) return "CELL_COMMUTE";
            for (z = 0; z < p->size; ++z)
                if (product(p, xy, z) != product(p, x, product(p, y, z)))
                    return "CELL_ASSOC";
        }
    }
    return generated(p) ? NULL : "CELL_RANGE";
}

void check_product(Algebra *p, int bag)
{
    const char *bad = violation(p, bag);
    if (bad)
        fail(bad, "%s", is(bad, "CELL_UNIT") ? "both unit equations are required" :
             is(bad, "CELL_COMMUTE") ? "bag multiplication must commute" :
             is(bad, "CELL_ASSOC") ? "multiplication must associate" :
             "the generators do not reach the declared observation range");
}

static Value *present(Algebra *p)
{
    Value *v = value(PRESENTATION, NULL, NULL, NULL);
    v->algebra = p;
    return v;
}

/* Small presentation spaces can be arguments to dependent functions.
   Enumerate all units, generator assignments and non-unit products.
   Decisions are forced. A large search space has unknown cardinality. */
struct Models {
    int count;
    Value *items[ROWS];
};

static int digit_of(int *code, int radix)
{
    int digit = *code % radix;
    *code /= radix;
    return digit;
}

static Models *enumerate(Type *t)
{
    Models *m = allocate(1, sizeof(Models));
    int g = cardinal(t->a), n = cardinal(t->b);
    int fields = 1 + g + (n - 1) * (n - 1), count = 1, i;
    for (i = 0; i < fields; ++i) {
        charge();
        if (count > STEPS / n) {
            m->count = -1;
            return m;
        }
        count *= n;
    }
    for (i = 0; i < count; ++i) {
        int j, x, y, code = i;
        Algebra *p = algebra(g, n);
        p->unit = digit_of(&code, n);
        for (j = 0; j < g; ++j)
            p->gen[j] = digit_of(&code, n);
        for (x = 0; x < n; ++x)
            for (y = 0; y < n; ++y)
                p->product[x * n + y] = x == p->unit ? y :
                    y == p->unit ? x : digit_of(&code, n);
        if (violation(p, t->kind == BAG_MODEL)) continue;
        if (m->count == ROWS) {
            m->count = -1;
            return m;
        }
        m->items[m->count++] = present(p);
    }
    return m;
}

int model_count(Type *t)
{
    if (!t->models) t->models = enumerate(t);
    return t->models->count;
}

Value *model_member(Type *t, int i)
{
    if (i < 0 || i >= model_count(t)) unknown("model index outside finite space");
    return t->models->items[i];
}

static Box *specification(Context c, Expr *e, Kind k)
{
    Type *g, *o;
    arity(e, 2);
    g = fixed(read_type(c, ARG(0)));
    o = fixed(read_type(c, ARG(1)));
    if (cardinal(g) < 0 || cardinal(o) <= 0) {
        location = e->at;
        fail("BOUND_CELL", "need finite generators and a nonempty range of at most %d", ROWS);
    }
    return flat(type(k, g, o), NULL);
}

Box *cell_type(Context c, Expr *e)
{
    const char *s = head(e);
    Box *p;
    Type *a, *t;
    if (is(s, "FreeMon") || is(s, "Bag"))
        return specification(c, e, is(s, "Bag") ? BAG_MODEL : WORD_MODEL);
    if (is(s, "Series") || is(s, "A")) return series_type(c, e);
    if (!is(s, "W") && !is(s, "State")) return NULL;
    arity(e, 1);
    p = term(c, ARG(0), NULL);
    a = fixed(p);
    if (is(s, "State")) return history_type(SUFFIX, p);
    if (a->kind == SERIES) return history_type(CONTEXTS, p);
    if (!is_model(a->kind))
        fail("TYPE_MISMATCH", "W needs a cell presentation or a bounded series");
    t = type(CELL, a, NULL);
    t->left = p->p[0].value;
    t->limit = (Nat)t->left->algebra->size;
    return flat(t, NULL);
}

static Box *pack_model(Context c, Expr *e, Box *want)
{
    Type *t = fixed(want);
    Box *g = flat(t->a, NULL), *o = flat(t->b, NULL);
    Box *op = make_form(PI, o, make_form(PI, o, o));
    Box *eq = make_form(PI, o, make_form(PI, o, flat(scalar(BOOL), NULL)));
    Box *z, *gen, *mul, *dec;
    Algebra *p = algebra(cardinal(t->a), cardinal(t->b));
    int x, y;
    arity(e, 4);
    z = term(c, ARG(0), o);
    gen = term(c, ARG(1), make_form(PI, g, o));
    mul = term(c, ARG(2), op);
    dec = term(c, ARG(3), eq);
    location = ARG(0)->at;
    p->unit = position(t->b, z->p[0].value);
    location = ARG(1)->at;
    for (x = 0; x < p->letters; ++x)
        p->gen[x] = position(t->b, apply(ROOT(gen), gen->p[0].value, member(t->a, x)));
    for (x = 0; x < p->size; ++x) {
        Value *a = member(t->b, x);
        Value *row = apply(ROOT(op), mul->p[0].value, a);
        Value *test = apply(ROOT(eq), dec->p[0].value, a);
        for (y = 0; y < p->size; ++y) {
            Value *b = member(t->b, y);
            Value *answer = apply(ROOT(eq)->b, test, b);
            location = ARG(3)->at;
            if (!number_known(answer) || answer->lo != (Nat)(x == y) ||
                (x == y) != same_value(t->b, a, b))
                fail("CELL_DECISION", "wrong equality at observations %d and %d", x, y);
            location = ARG(2)->at;
            p->product[x * p->size + y] = position(t->b, apply(ROOT(op)->b, row, b));
        }
    }
    location = e->at;
    check_product(p, t->kind == BAG_MODEL);
    return flat(t, present(p));
}

static Box *introduce(Context c, Expr *e, Box *want)
{
    Type *t;
    Algebra *p;
    int index;
    if (!want || (KIND(want) != CELL && KIND(want) != CONTEXTS))
        fail("REFUSE_DESCENT", "annotate a checked monoid for '%s'", head(e));
    t = fixed(want);
    p = monoid(t);
    index = p->unit;
    if (is(head(e), "pure")) {
        Type *letters = t->a->a;
        Box *v;
        arity(e, 1);
        v = term(c, ARG(0), flat(letters, NULL));
        index = p->gen[position(letters, v->p[0].value)];
    } else {
        arity(e, 0);
    }
    return flat(t, number((Nat)index));
}

static Box *binary(Context c, Expr *e, Box *want)
{
    int eq = is(head(e), "W.eq"), x, y;
    Box *a, *b;
    Type *t;
    arity(e, 2);
    a = term(c, ARG(0), eq ? NULL : want);
    t = fixed(a);
    if (!is_class(t->kind))
        fail("TYPE_MISMATCH", "expected a checked class");
    b = term(c, ARG(1), a);
    x = rank_of(t, a->p[0].value);
    y = rank_of(t, b->p[0].value);
    if (eq) return flat(scalar(BOOL), number((Nat)(x == y)));
    return flat(t, number((Nat)product(monoid(t), x, y)));
}

Box *cell_term(Context c, Expr *e, Box *want)
{
    const char *s = head(e);
    if (is(s, "pack") && want && is_model(KIND(want)))
        return pack_model(c, e, want);
    if (is(s, "W.empty") || is(s, "pure"))
        return introduce(c, e, want);
    if (is(s, "W.mul") || is(s, "W.eq"))
        return binary(c, e, want);
    if (is(s, "W.obs")) {
        Box *x;
        Type *t;
        arity(e, 1);
        x = term(c, ARG(0), NULL);
        outer(x, CELL);
        t = fixed(x);
        return flat(t->a->b, member(t->a->b, rank_of(t, x->p[0].value)));
    }
    if (is(s, "map") || is(s, "bind") || is(s, "Bag.eligible"))
        return substitution(c, e, want);
    if (is(s, "fold") && e->argc == 4)
        return cell_fold(c, e, want, term(c, ARG(3), NULL));
    if (is(s, "State.start") || is(s, "State.right") || is(s, "State.act"))
        return history_term(c, e);
    if (is(s, "in") || is(s, "out") || is(s, "Series.at") || is(s, "end") ||
        (is(s, "unfold") && e->argc == 2))
        return series_term(c, e, want);
    return NULL;
}
