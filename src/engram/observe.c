#include "check.h"
#include <inttypes.h>

typedef struct {
    const char *name;
    Operation op;
    Kind input;
    Kind output;
    int args;
} Primitive;

static const Primitive primitives[] = {
    {"natAdd", ADD, NAT, NAT, 2},
    {"natMul", MUL, NAT, NAT, 2},
    {"natSub", SUB, NAT, NAT, 2},
    {"natEq", EQUALS, NAT, BOOL, 2},
    {"natLe", LE, NAT, BOOL, 2},
    {"rat", RAT, NAT, RATIONAL, 2},
    {"gate", GATE, BOOL, COEFF, 1},
    {"score", SCORE, RATIONAL, COEFF, 1},
    {"add", PLUS, COEFF, COEFF, 2},
    {"multiply", TIMES, COEFF, COEFF, 2},
    {"ok", OK, COEFF, BOOL, 1},
    {"mass", MASS, COEFF, RATIONAL, 1}
};

static Box *choice(Context c, Expr *e, Box *want)
{
    Box *test, *x, *y, *out = box(c.width);
    int i;
    arity(e, 3);
    test = term(c, ARG(0), flat(scalar(BOOL), NULL));
    x = term(c, ARG(1), want);
    y = term(c, ARG(2), x);
    for (i = 0; i < c.width; ++i) {
        out->p[i] = point(x, i);
        out->p[i].value = compute(SELECT, point(test, i).value,
                                  point(x, i).value, point(y, i).value);
    }
    return out;
}

Box *numeric(Context c, Expr *e, Box *want)
{
    const char *s = head(e);
    size_t i;
    if (e->form == NUMBER) {
        Nat n = e->at->number;
        Type *t = want && KIND(want) == FIN ? ROOT(want) : scalar(NAT);
        if (t->kind == FIN && n >= t->limit)
            fail("INDEX_RANGE", "%" PRIu64 " is outside Fin %" PRIu64, n, t->limit);
        return flat(t, number(n));
    }
    if (is(s, "unit") || is(s, "true") || is(s, "false")) {
        arity(e, 0);
        return flat(scalar(is(s, "unit") ? UNIT : BOOL), number(is(s, "true") ? 1u : 0u));
    }
    if (is(s, "boolIf"))
        return choice(c, e, want);
    if (is(s, "index")) {
        Box *x;
        arity(e, 1);
        x = term(c, ARG(0), NULL);
        outer(x, FIN);
        require_type(flat(ROOT(x), NULL), x);
        return flat(scalar(NAT), x->p[0].value);
    }
    for (i = 0; i < sizeof(primitives) / sizeof(primitives[0]); ++i) {
        const Primitive *p = &primitives[i];
        if (is(s, p->name)) {
            Box *a = flat(scalar(p->input), NULL);
            Value *x, *y = NULL;
            arity(e, p->args);
            x = term(c, ARG(0), a)->p[0].value;
            if (p->args == 2)
                y = term(c, ARG(1), a)->p[0].value;
            location = e->at;
            return flat(scalar(p->output), compute(p->op, x, y, NULL));
        }
    }
    return NULL;
}

static Box *tuple(Context c, Expr *e, Box *want, Kind k)
{
    Box *a, *b, *out = box(c.width);
    int i;
    arity(e, 2);
    if (want || k == DEP_PAIR)
        outer(want, k);
    a = term(c, ARG(0), want ? project(want, 0) : NULL);
    b = term(c, ARG(1), want ? result_type(want, a) : NULL);
    if (!want)
        want = make_form(k, a, b);
    for (i = 0; i < c.width; ++i)
        out->p[i].value = pair(point(a, i).value, point(b, i).value);
    return relabel(out, want);
}

static Box *field(Box *x, Kind k, int side)
{
    Box *a, *b;
    int i;
    outer(x, k);
    a = project(x, 0);
    for (i = 0; i < x->width; ++i)
        a->p[i].value = x->p[i].value->x;
    section(a);
    if (!side)
        return a;
    b = result_type(x, a);
    for (i = 0; i < x->width; ++i)
        b->p[i].value = x->p[i].value->y;
    section(b);
    return b;
}

static Box *inject(Context c, Expr *e, Box *want, int side)
{
    int i;
    Box *v, *out = box(c.width);
    arity(e, 1);
    outer(want, SUM);
    v = term(c, ARG(0), project(want, side));
    for (i = 0; i < c.width; ++i)
        out->p[i].value = value(side ? RIGHT : LEFT, point(v, i).value, NULL, NULL);
    return relabel(out, want);
}

static Box *either_term(Context c, Expr *e, Box *want)
{
    Box *x, *l, *r, *a, *b, *arg;
    int side;
    arity(e, 3);
    if (!want)
        fail("TYPE_EXPECT", "give the common result type of either");
    x = term(c, ARG(2), NULL);
    outer(x, SUM);
    a = project(x, 0);
    b = project(x, 1);
    l = term(c, ARG(0), make_form(PI, a, want));
    r = term(c, ARG(1), make_form(PI, b, want));
    side = x->p[0].value->form == RIGHT;
    arg = section_from(side ? b : a, x->p[0].value->x);
    return application(side ? r : l, arg);
}

/* Nat was the sole count type in version 1. An unannotated either
   still needs that expected type. Choices and nested folds pass
   their expected result to the first arm or seed, respectively. */
static Box *count_hint(Expr *e)
{
    while (e->argc == 3 && (is(head(e), "boolIf") || is(head(e), "fold"))) {
        charge();
        e = ARG(1);
    }
    return is(head(e), "either") ? flat(scalar(NAT), NULL) : NULL;
}

static Box *iterate(Context c, Expr *e, Box *want)
{
    Box *n, *acc, *step;
    Value *count;
    Nat i;
    arity(e, 3);
    n = term(c, ARG(2), count_hint(ARG(2)));
    if (KIND(n) == CELL || KIND(n) == CONTEXTS)
        return cell_fold(c, e, want, n);
    require_type(flat(scalar(NAT), NULL), n);
    count = n->p[0].value;
    if (!number_known(count) || count->lo > STEPS)
        fail("BOUND_FOLD", "fold needs a checked count from 0 to %d", STEPS);
    acc = term(c, ARG(1), want);
    step = term(c, ARG(0), make_form(PI, acc, acc));
    for (i = count->lo; i > 0; --i)
        acc = application(step, acc);
    return acc;
}

/* D6 presents a dual by X -> E * (V -> X). Observe one finite word. */
static Box *observe(Context c, Expr *e)
{
    Box *word, *indices, *alphabet, *state, *obs, *step, *node;
    Nat i, limit;
    arity(e, 3);
    word = term(c, ARG(2), NULL);
    outer(word, PI);
    indices = project(word, 0);
    outer(indices, FIN);
    require_type(flat(ROOT(indices), NULL), indices);
    limit = ROOT(indices)->limit;
    if (limit > STEPS)
        fail("BOUND_UNFOLD", "word length exceeds %d", STEPS);
    if (ROOT(word)->rows || ROOT(word)->var)
        fail("BOUND_UNFOLD", "annotate the word with a fixed alphabet");
    alphabet = project(word, 1);
    state = term(c, ARG(1), NULL);
    obs = make_form(PROD, flat(scalar(COEFF), NULL), make_form(PI, alphabet, state));
    step = term(c, ARG(0), make_form(PI, state, obs));
    node = application(step, state);
    for (i = 0; i < limit; ++i) {
        Box *token = application(word, section_from(indices, number(i)));
        state = application(field(node, PROD, 1), token);
        node = application(step, state);
    }
    return field(node, PROD, 0);
}

static Box *squash(Context c, Expr *e, Box *want)
{
    Box *x, *out = box(c.width);
    int i;
    arity(e, 1);
    if (want) outer(want, TRUNC);
    x = term(c, ARG(0), want ? project(want, 0) : NULL);
    if (!want) want = make_form(TRUNC, x, NULL);
    for (i = 0; i < c.width; ++i)
        out->p[i].value = value(PROOF, point(x, i).value, NULL, NULL);
    return relabel(out, want);
}

static Box *trunc_rec(Context c, Expr *e, Box *want)
{
    Box *input, *a, *f;
    int i;
    arity(e, 2);
    if (!want)
        fail("TRUNC_ELIM", "annotate a proposition as the result");
    for (i = 0; i < want->width; ++i)
        if (!proposition(want->p[i].type))
            fail("TRUNC_ELIM", "cannot recover %s from truncated evidence",
                 label(want->p[i].type));
    input = term(c, ARG(1), NULL);
    outer(input, TRUNC);
    a = project(input, 0);
    f = term(c, ARG(0), make_form(PI, a, want));
    return application(f, section_from(a, input->p[0].value->x));
}

Box *eliminate(Context c, Expr *e, Box *want)
{
    const char *s = head(e);
    if (is(s, "pair") || is(s, "pack"))
        return tuple(c, e, want, is(s, "pack") ? DEP_PAIR : PROD);
    if (is(s, "first") || is(s, "second") || is(s, "witness") || is(s, "payload")) {
        arity(e, 1);
        return field(term(c, ARG(0), NULL), is(s, "first") || is(s, "second") ? PROD : DEP_PAIR,
                     is(s, "second") || is(s, "payload"));
    }
    if (is(s, "inl") || is(s, "inr"))
        return inject(c, e, want, is(s, "inr"));
    if (is(s, "either"))
        return either_term(c, e, want);
    if (is(s, "absurd")) {
        int i;
        arity(e, 0);
        outer(want, PI);
        for (i = 0; i < want->width; ++i)
            if (cardinal(want->p[i].type->a) != 0)
                fail("EMPTY_DOMAIN", "absurd needs a provably empty domain");
        return section_from(want, table(0));
    }
    if (is(s, "fold"))
        return iterate(c, e, want);
    if (is(s, "unfold"))
        return observe(c, e);
    if (is(s, "squash"))
        return squash(c, e, want);
    if (is(s, "truncRec"))
        return trunc_rec(c, e, want);
    return NULL;
}
