#include "index.h"

/* This is a type judgment. An unchosen higher-order alternative
   cannot acquire an instance just because the chosen arm is data. */
typedef enum { UNSUPPORTED, ERASED, DATA } Shape;

static Shape shape(Type *t)
{
    Shape a, b;
    int i, count;
    charge();
    switch (t->kind) {
    case UNIT: case BOOL: case NAT: case FIN: case RATIONAL: case COEFF:
        return DATA;
    case PATH: case TRUNC: case EMPTY:
        return ERASED;
    case PROD: case SUM: case DEP_PAIR:
        a = shape(t->a);
        if (a == UNSUPPORTED) return UNSUPPORTED;
        if (t->rows) {
            count = cardinal(t->a);
            if (count < 0) unknown("missing finite instance fibers");
            for (i = 0; i < count; ++i) {
                b = shape(t->rows[i]);
                if (b == UNSUPPORTED) return UNSUPPORTED;
                if (b == DATA) a = DATA;
            }
            return a;
        }
        b = shape(t->b);
        if (b == UNSUPPORTED) return UNSUPPORTED;
        return a == DATA || b == DATA || t->kind == SUM ? DATA : ERASED;
    case PI: case TYPE_PATH: case EQUIV: case UNIVERSE: case DIRECTED:
    case WORD_MODEL: case BAG_MODEL: case CELL: case SERIES: case SUFFIX: case CONTEXTS:
    case KEY: case GRAM: case MEMORY:
        return UNSUPPORTED;
    }
    return UNSUPPORTED;
}

typedef struct {
    Buffer *output;
    Reader *input;
    unsigned nodes;
} Instance;

static void byte(Instance *s, unsigned char n)
{
    if (s->output) append_bytes(s->output, &n, 1);
    else if (*take(s->input, 1).data != n)
        problem("INDEX_VALUE", "wrong instance tag or bit at byte %zu", s->input->pos - 1);
}

static void limb(Instance *s, Nat n)
{
    if (s->output) append64(s->output, n);
    else if (read64(s->input) != n)
        problem("INDEX_VALUE", "wrong instance limb at byte %zu", s->input->pos - 8);
}

static Nat closed(Value *v)
{
    if (!number_known(v) || v->lo != v->hi) unknown("expected a closed scalar");
    return v->lo;
}

static unsigned char bit(Value *v)
{
    Nat n = closed(v);
    if (n > 1) unknown("invalid checked bit");
    return (unsigned char)n;
}

static void fraction(Instance *s, Value *v, int legal)
{
    Nat x, y, a, b;
    if (!v || v->form != FRACTION) unknown("expected a closed fraction");
    a = x = closed(v->x);
    b = y = closed(v->y);
    if (!y || (x && !legal)) unknown("invalid coefficient");
    while (b) {
        Nat r = a % b;
        a = b;
        b = r;
    }
    if (a != 1) unknown("unreduced coefficient");
    limb(s, x);
    limb(s, y);
}

static void observation(Instance *s, Type *t, Value *v)
{
    unsigned char legal;
    charge();
    if (!v || ++s->nodes > RESULT_NODES) unknown("instance observation limit");
    switch (t->kind) {
    case UNIT:
        if (closed(v)) unknown("invalid unit");
        byte(s, 1);
        break;
    case BOOL:
        byte(s, 2);
        byte(s, bit(v));
        break;
    case NAT:
        byte(s, 3);
        limb(s, closed(v));
        break;
    case FIN:
        if (closed(v) >= t->limit) unknown("invalid finite instance");
        byte(s, 4);
        limb(s, t->limit);
        limb(s, closed(v));
        break;
    case RATIONAL:
        byte(s, 5);
        fraction(s, v, 1);
        break;
    case COEFF:
        if (v->form != PAIR) unknown("expected a coefficient");
        byte(s, 6);
        legal = bit(v->x);
        byte(s, legal);
        fraction(s, v->y, legal);
        break;
    case PROD: case DEP_PAIR:
        if (v->form != PAIR) unknown("expected an instance pair");
        byte(s, t->kind == PROD ? 7 : 10);
        observation(s, t->a, v->x);
        observation(s, fiber(t, v->x), v->y);
        break;
    case SUM:
        if (v->form != LEFT && v->form != RIGHT) unknown("missing sum tag");
        byte(s, v->form == LEFT ? 8 : 9);
        observation(s, v->form == LEFT ? t->a : t->b, v->x);
        break;
    case PATH: case TRUNC:
        if (v->form != PROOF) unknown("missing checked evidence");
        break;
    case EMPTY: case PI: case TYPE_PATH: case EQUIV: case UNIVERSE: case DIRECTED:
    case WORD_MODEL: case BAG_MODEL: case CELL: case SERIES: case SUFFIX: case CONTEXTS:
    case KEY: case GRAM: case MEMORY:
        unknown("outside the instance fragment");
    }
}

static void instance(Instance *s, Definition *d)
{
    Point p = d->checked->p[0];
    if (!d->code && shape(p.type) == DATA)
        observation(s, p.type, p.value);
}

void write_instance(Buffer *b, Definition *d)
{
    Instance s = {b, NULL, 0};
    instance(&s, d);
}

void check_instance(Slice bytes, Definition *d)
{
    Reader r = {bytes, 0, "INDEX_VALUE"};
    Instance s = {NULL, &r, 0};
    instance(&s, d);
    if (r.pos != r.bytes.size) problem("INDEX_VALUE", "excess instance data");
}

const char *declaration_kind(Definition *d)
{
    return d->code ? "Type 0" : label(d->checked->p[0].type);
}
