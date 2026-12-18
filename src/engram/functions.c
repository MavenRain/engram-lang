#include "check.h"

static int occurs(Expr *e, const char *name)
{
    int i;
    charge();
    if (!e) return 0;
    if (e->form == NAME && is(e->at->text, name))
        return 1;
    if (occurs(e->head, name) || occurs(e->body, name))
        return 1;
    for (i = 0; i < e->argc; ++i)
        if (occurs(e->args[i], name)) return 1;
    return 0;
}

/* A table is indexed by the domain presentation at that vertex.
   The map between rows is indexed by the original presentation. */
typedef struct {
    Box *result;
    Map ***change;
    int count;
} Family;

static Family start_family(Kind k, Box *domain, int width, int n)
{
    int i;
    Family f;
    f.result = box(width);
    f.change = allocate((size_t)width, sizeof(Map **));
    f.count = n;
    for (i = 0; i < width; ++i) {
        Point p = point(domain, i);
        Type *t = type(k, p.type, NULL);
        if (cardinal(p.type) != n)
            fail("BOUND_DOMAIN", "fiber enumeration changes along a path");
        f.result->p[i].type = t;
        if (n >= 0) {
            t->rows = allocate((size_t)n, sizeof(Type *));
            f.change[i] = allocate((size_t)n, sizeof(Map *));
        } else if (p.edge) {
            fail("BOUND_DOMAIN", "symbolic domain must have a fixed representation");
        }
    }
    return f;
}

static void record(Family f, int row, Box *arg, Box *cod)
{
    int i;
    for (i = 0; i < f.result->width; ++i) {
        Type *t = f.result->p[i].type;
        Point x = point(arg, i), b = point(cod, i);
        if (f.count < 0) {
            Type *symbolic = type(t->kind, t->a, b.type);
            if (b.edge)
                fail("BOUND_DOMAIN", "symbolic dependency needs fixed fibers");
            symbolic->var = x.value;
            f.result->p[i].type = symbolic;
        } else {
            set_fiber(t, position(t->a, x.value), b.type);
            f.change[i][row] = b.edge;
        }
    }
}

static Box *finish(Family f, Box *domain)
{
    int i;
    for (i = 0; i < f.result->width; ++i) {
        Point *p = &f.result->p[i];
        p->edge = structure(ROOT(f.result), p->type, point(domain, i).edge,
                            NULL, f.change[i]);
    }
    return f.result;
}

static Box *argument_at(Box *a, int n, int row)
{
    Value *x = n < 0 ? symbol(ROOT(a)) : member(ROOT(a), row);
    return section_from(a, x);
}

Box *maps(Context c, Expr *e)
{
    Kind k = e->form == ARROW ? PI : DEP_PAIR;
    Box *a = read_type(c, e->head);
    int row, n;
    Family f;
    if (!e->binder)
        return make_form(k, a, read_type(c, e->body));
    if (!occurs(e->body, e->binder->text)) {
        /* Even a constant family introduces a name in the source. */
        Context inner = extend(c, e->binder, UNUSED, NULL, 0);
        return make_form(k, a, read_type(inner, e->body));
    }
    n = cardinal(ROOT(a));
    if (!n)
        fail("EMPTY_DOMAIN", "use a closed codomain for an empty domain");
    f = start_family(k, a, c.width, n);
    for (row = 0; row < (n < 0 ? 1 : n); ++row) {
        Box *x = argument_at(a, n, row);
        Context inner = extend(c, e->binder, PARAMETER, x, 0);
        record(f, row, x, read_type(inner, e->body));
    }
    return finish(f, a);
}

Box *function_body(Context c, Expr *e, Box *want)
{
    Box *domain = read_type(c, e->head), *out = box(c.width);
    Family inferred;
    int row, i, n;
    if (want) {
        outer(want, PI);
        require_type(project(want, 0), domain);
    }
    n = cardinal(ROOT(domain));
    if (!n)
        fail("EMPTY_DOMAIN", "use absurd for an empty domain");
    if (!want)
        inferred = start_family(PI, domain, c.width, n);
    for (i = 0; i < c.width; ++i) {
        Point p = point(domain, i);
        if (n < 0 && p.edge)
            fail("BOUND_DOMAIN", "cannot tabulate this varying domain");
        if (n >= 0)
            out->p[i].value = table(n);
    }
    for (row = 0; row < (n < 0 ? 1 : n); ++row) {
        Box *x = argument_at(domain, n, row);
        Context inner = extend(c, e->binder, PARAMETER, x, 0);
        Box *ret = want ? result_type(want, x) : NULL;
        Box *y = term(inner, e->body, ret);
        if (!want)
            record(inferred, row, x, y);
        for (i = 0; i < c.width; ++i) {
            Value *arg = point(x, i).value, *v = point(y, i).value;
            Type *a = point(domain, i).type;
            if (n < 0)
                out->p[i].value = abstract_value(a, arg, v);
            else
                set_row(out->p[i].value, position(a, arg), v);
        }
    }
    if (!want)
        want = finish(inferred, domain);
    return relabel(out, want);
}
