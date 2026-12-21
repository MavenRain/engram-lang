#include "check.h"
#include "evidence.h"
#include "law.h"
#include "report.h"
#include "similarity.h"
#include <inttypes.h>
#include <stdio.h>

static int current;

/* A head is a whole token. A nested application goes through the map rule. */
const char *head(Expr *e)
{
    if (e->form == NAME)
        return e->at->text;
    if (e->form == CALL && e->head->form == NAME)
        return e->head->at->text;
    return "";
}

void arity(Expr *e, int n)
{
    if (e->argc != n) {
        location = e->at;
        fail(is(head(e), "either") || is(head(e), "boolIf") ? "COVERAGE" : "ARITY",
             "'%s' needs %d arguments, got %d", head(e), n, e->argc);
    }
}

void outer(Box *b, Kind k)
{
    int i;
    if (!b)
        fail("TYPE_EXPECT", "a %s annotation is required", label(scalar(k)));
    for (i = 0; i < b->width; ++i) {
        if (b->p[i].type->kind != k)
            fail("TYPE_MISMATCH", "expected %s, got %s", label(scalar(k)), label(b->p[i].type));
    }
}

Env *lookup(Context c, const char *name)
{
    Env *b;
    for (b = c.env; b; b = b->rest)
        if (is(b->name->text, name)) return b;
    return NULL;
}

Context extend(Context c, Token *name, Binding k, Box *b, Nat mask)
{
    Env *p = allocate(1, sizeof(Env));
    if (lookup(c, name->text)) {
        location = name;
        fail("REFUSE_NAME", "duplicate local name '%s'", name->text);
    }
    p->name = name;
    p->kind = k;
    p->term = b;
    p->mask = mask;
    p->rest = c.env;
    c.env = p;
    return c;
}

Box *resolve(Context c, Expr *e, int code)
{
    const char *name = e->at->text;
    Env *b = lookup(c, name);
    int k;
    location = e->at;
    if (b) {
        if (b->kind == UNUSED)
            unknown("occurrence in a supposedly constant family");
        if (b->kind != PARAMETER)
            fail("DIM_SORT", "a dimension cannot be used as a data term");
        if (code)
            fail("UNIVERSE", "a data observation is not a type");
        return b->term;
    }
    if (e->resolved) {
        Definition *d = e->resolved;
        if (!d->checked)
            fail("REFUSE_REC", "dependency has no checked value");
        if (d->code != code)
            fail("UNIVERSE", "dependency is %s", code ? "a term" : "a type");
        return d->checked;
    }
    k = definition(name);
    if (k >= current)
        fail("REFUSE_REC", "'%s' needs an earlier definition", name);
    if (k < 0) {
        if (is(name, "map") || is(name, "pure") || is(name, "bind"))
            fail("REFUSE_DESCENT", "'%s' needs a checked presentation and descent", name);
        if (reserved(name))
            fail("REFUSE_FORMER", "'%s' is unavailable in this role", name);
        fail("NAME_UNKNOWN", "unbound name '%s'", name);
    }
    if (defs[k].code != code)
        fail("UNIVERSE", "'%s' is %s", name, code ? "a term" : "a type");
    return defs[k].checked;
}

/* Reuse a value only after a conversion check or an explicit
   introduction rule. Never mutate the family on the context stack. */
Box *relabel(Box *b, Box *t)
{
    int i;
    Box *out = box(b->width > t->width ? b->width : t->width);
    for (i = 0; i < out->width; ++i) {
        out->p[i] = point(t, i);
        out->p[i].value = point(b, i).value;
    }
    section(out);
    return out;
}

static int universe(Expr *e)
{
    if (!is(head(e), "Type"))
        return 0;
    arity(e, 1);
    if (ARG(0)->form != NUMBER || ARG(0)->at->number)
        fail("UNIVERSE", "only the small universe Type 0 can be named");
    return 1;
}

static Box *small(Expr *e)
{
    const char *name = head(e);
    Kind k;
    if (is(name, "Nat")) k = NAT;
    else if (is(name, "Bool")) k = BOOL;
    else if (is(name, "Unit")) k = UNIT;
    else if (is(name, "Empty")) k = EMPTY;
    else if (is(name, "Q")) k = RATIONAL;
    else if (is(name, "E")) k = COEFF;
    else return NULL;
    arity(e, 0);
    return flat(scalar(k), NULL);
}

static Box *ordinary_type(Context c, Expr *e)
{
    const char *s = head(e);
    Box *a, *b, *n;
    if (e->form == ARROW || e->form == SIGMA)
        return maps(c, e);
    if (universe(e))
        fail("UNIVERSE", "Type 0 is a classifier, not an element of itself");
    a = small(e);
    if (a) return a;
    if (is(s, "Fin")) {
        arity(e, 1);
        n = term(c, ARG(0), flat(scalar(NAT), NULL));
        if (!number_known(n->p[0].value))
            fail("BOUND_INDEX", "need a checked finite extent");
        return flat(fin(n->p[0].value->lo), NULL);
    }
    if (is(s, "Prod") || is(s, "Sum") || is(s, "Equiv")) {
        arity(e, 2);
        a = read_type(c, ARG(0));
        b = read_type(c, ARG(1));
        return make_form(is(s, "Prod") ? PROD : is(s, "Sum") ? SUM : EQUIV, a, b);
    }
    if (is(s, "Trunc")) {
        arity(e, 1);
        return make_form(TRUNC, read_type(c, ARG(0)), NULL);
    }
    if (is(s, "Path") || is(s, "PathP")) {
        int dep = is(s, "PathP");
        Expr *dom;
        arity(e, 3);
        if (dep && ARG(0)->form != LINE)
            fail("PATH_BINDER", "PathP needs a line of types");
        dom = dep ? ARG(0)->body : ARG(0);
        if (universe(dom)) {
            if (dep)
                (void)with_dimension(c, ARG(0));
            a = read_type(c, ARG(1));
            b = read_type(c, ARG(2));
            return make_form(TYPE_PATH, a, b);
        }
        n = dep ? family(c, ARG(0)) : read_type(c, ARG(0));
        a = term(c, ARG(1), restrict_to(n, c.width, 0));
        b = term(c, ARG(2), restrict_to(n, c.width, UINT64_MAX));
        return path_type(c.width, n, a, b);
    }
    if (is(s, "Exec"))
        fail("DIRECTED_USE", "Exec is a top-level judgment only");
    if (is(s, "Glue") || is(s, "at"))
        return formation(c, e);
    a = metric_type(c, e);
    if (a) return a;
    a = cell_type(c, e);
    if (a) return a;
    if (e->form == NAME)
        return resolve(c, e, 1);
    if (reserved(s))
        fail("REFUSE_FORMER", "type former '%s' is unavailable", s);
    fail("TYPE_EXPECT", "expected a small type");
    return NULL;
}

Box *read_type(Context c, Expr *e)
{
    Box *r;
    charge();
    location = e->at;
    r = ordinary_type(c, e);
    location = e->at;
    return r;
}

static Box *infer(Context c, Expr *e, Box *want)
{
    const char *s = head(e);
    Box *a;
    int i;
    if (e->form == LAMBDA)
        return function_body(c, e, want);
    if (e->form == EXECUTION || is(s, "close") || is(s, "branch"))
        return directed(c, e, want);
    a = numeric(c, e, want);
    if (a) return a;
    a = cubical(c, e, want);
    if (a) return a;
    a = metric_term(c, e, want);
    if (a) return a;
    a = decode_term(c, e, want);
    if (a) return a;
    a = cell_term(c, e, want);
    if (a) return a;
    a = eliminate(c, e, want);
    if (a) return a;
    if (e->form == NAME)
        return resolve(c, e, 0);
    if (e->form == CALL) {
        a = term(c, e->head, NULL);
        for (i = 0; i < e->argc; ++i) {
            Box *arg;
            location = ARG(i)->at;
            if (KIND(a) != PI)
                fail("TYPE_FUNCTION", "cannot apply %s", label(ROOT(a)));
            arg = term(c, ARG(i), project(a, 0));
            a = application(a, arg);
        }
        return a;
    }
    fail("TYPE_EXPECT", "expected a term");
    return NULL;
}

Box *term(Context c, Expr *e, Box *want)
{
    Box *v;
    charge();
    location = e->at;
    v = infer(c, e, want);
    location = e->at;
    require_type(want, v);
    section(v);
    return v;
}

static Box *execution_type(Context c, Expr *e)
{
    Type *t = type(DIRECTED, NULL, NULL);
    Box *nat = flat(scalar(NAT), NULL);
    arity(e, 2);
    t->left = term(c, ARG(0), nat)->p[0].value;
    t->right = term(c, ARG(1), nat)->p[0].value;
    if (!number_known(t->left) || !number_known(t->right))
        fail("EXEC_END", "expected closed source and target budgets");
    return flat(t, NULL);
}

Box *check_signature(Expr *e)
{
    Context c = {NULL, 1, 0};
    location = e->at;
    if (universe(e)) return NULL;
    return is(head(e), "Exec") ? execution_type(c, e) : read_type(c, e);
}

/* A supplied signature has already been checked in this arena
   against precisely the same resolved type dependencies. */
void check_definition(Definition *d, Box *signature)
{
    Context c = {NULL, 1, 0};
    def_name = d->name->text;
    location = d->type->at;
    if (!signature) signature = check_signature(d->type);
    if (!signature) {
        d->checked = read_type(c, d->body);
        d->code = 1;
        if (recording) record_definition(d);
        return;
    }
    d->signature = signature;
    d->checked = term(c, d->body, signature);
    d->entry = prepare_entry(ROOT(d->checked), d->checked->p[0].value);
    if (recording) record_definition(d);
}

void check_program(void)
{
    for (current = 0; current < def_count; ++current) {
        Definition *d = &defs[current];
        check_definition(d, NULL);
        if (progress) {
            ++progress->typed;
            if (d->signature && ROOT(d->signature)->path_result) ++progress->laws;
        }
    }
}
