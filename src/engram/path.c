#include "check.h"

/* Truth tables give exact equality of bounded distributive lattice
   expressions. An axis uses one bit of the vertex index. There is no
   complement in the dimension grammar. */
Nat axis(int width)
{
    int i;
    Nat mask = 0;
    for (i = 0; i < 64; ++i)
        if (i & width) mask |= UINT64_C(1) << i;
    return mask;
}

static int has(Nat mask, int i)
{
    return (int)((mask >> i) & 1);
}

Nat dimension(Context c, Expr *e)
{
    const char *s = head(e);
    Env *b;
    location = e->at;
    charge();
    if (is(s, "i0") || is(s, "i1")) {
        arity(e, 0);
        return is(s, "i1") ? UINT64_MAX : 0;
    }
    if (is(s, "meet") || is(s, "join")) {
        Nat l, r;
        arity(e, 2);
        l = dimension(c, ARG(0));
        r = dimension(c, ARG(1));
        return is(s, "meet") ? l & r : l | r;
    }
    if (e->form != NAME || reserved(s))
        fail("DIM_FORM", "expected i0, i1, a path dimension, meet or join");
    b = lookup(c, s);
    if (!b) fail("DIM_SCOPE", "unbound path dimension '%s'", s);
    if (b->kind != DIMENSION)
        fail("DIM_SORT", "'%s' is not a Dedekind dimension", s);
    return b->mask;
}

Context with_dimension(Context c, Expr *line)
{
    location = line->at;
    if (line->form != LINE)
        fail("PATH_BINDER", "expected line i => body");
    if (c.width >= (1 << DIMENSIONS))
        fail("BOUND_DIM", "at most %d active path dimensions", DIMENSIONS);
    c = extend(c, line->binder, DIMENSION, NULL, axis(c.width));
    c.width *= 2;
    return c;
}

Box *family(Context c, Expr *line)
{
    Context inner = with_dimension(c, line);
    return read_type(inner, line->body);
}

static Nat face(Context c, Expr *e)
{
    const char *s = head(e);
    Nat d;
    if (!is(s, "face0") && !is(s, "face1"))
        fail("GLUE_FACE", "expected an endpoint equation");
    arity(e, 1);
    d = dimension(c, ARG(0));
    /* This is a predicate on vertices. It is never a dimension. */
    return is(s, "face0") ? ~d : d;
}

/* Each patch is exhibited by a total family of equivalences, restricted
   to a face. On an intersection the full comparisons must agree. */
static Box *glue_type(Context c, Expr *e)
{
    int j, i;
    Nat covered = 0;
    Box *out = box(c.width);
    if (e->argc < 3 || !(e->argc & 1))
        fail("GLUE_FACE", "give a base and face/equivalence pairs");
    out->base = read_type(c, ARG(0));
    out->comparison = allocate((size_t)c.width, sizeof(Map *));
    for (i = 0; i < c.width; ++i)
        out->p[i].type = point(out->base, i).type;
    for (j = 1; j < e->argc; j += 2) {
        Nat mask = face(c, ARG(j));
        Box *eq = term(c, ARG(j + 1), NULL);
        Box *src;
        outer(eq, EQUIV);
        src = project(eq, 0);
        if (!same_family(out->base, project(eq, 1)))
            fail("GLUE_BASE", "equivalence must land in the base family");
        for (i = 0; i < c.width; ++i) {
            Type *t = point(src, i).type;
            Map *m = point(eq, i).value->map;
            if (!has(mask, i)) continue;
            if (has(covered, i) &&
                (!same_type(t, out->p[i].type) || !same_map(t, m, out->comparison[i])))
                fail("GLUE_OVERLAP", "incompatible patches at vertex %d", i);
            out->p[i].type = t;
            out->comparison[i] = m;
        }
        covered |= mask;
    }
    finish_glue(out);
    return out;
}

Box *formation(Context c, Expr *e)
{
    Box *p;
    Nat d;
    if (is(head(e), "Glue")) return glue_type(c, e);
    arity(e, 2);
    p = term(c, ARG(0), NULL);
    d = dimension(c, ARG(1));
    outer(p, TYPE_PATH);
    return type_line(p, c.width, d);
}

static Box *glue_element(Context c, Expr *e, int unglue)
{
    Box *t, *x, *out = box(c.width), *target;
    int i;
    arity(e, 2);
    t = read_type(c, ARG(0));
    if (!t->base)
        fail("GLUE_TYPE", "expected Glue or an applied universe path");
    x = term(c, ARG(1), unglue ? t : t->base);
    target = unglue ? t->base : t;
    for (i = 0; i < c.width; ++i) {
        Map *m = t->comparison[i & (t->width - 1)];
        out->p[i] = point(target, i);
        out->p[i].value = move(unglue ? m : inverse(m), point(x, i).value);
    }
    return out;
}

static void expect_path(Box *p)
{
    if (!p || (KIND(p) != PATH && KIND(p) != TYPE_PATH))
        fail("TYPE_PATH", "a computational path is required");
    outer(p, KIND(p));
}

static Box *reflexive(Box *p)
{
    Box *a, *b;
    int i;
    expect_path(p);
    a = project(p, 0);
    b = project(p, 1);
    if (!same_family(a, b))
        fail("PATH_END", "refl needs the same endpoint type");
    if (KIND(p) == TYPE_PATH)
        return section_from(p, iso(NULL));
    for (i = 0; i < p->width; ++i) {
        Type *t = p->p[i].type;
        if (!same_map(t->a, t->across, NULL))
            fail("PATH_FAMILY", "use a line for a nonconstant family");
        if (!same_value(t->a, t->left, t->right))
            fail("PATH_END", "refl has unequal %s endpoints at vertex %d", label(t->a), i);
    }
    return section_from(p, value(PROOF, NULL, NULL, NULL));
}

static Box *line_term(Context c, Expr *e, Box *want)
{
    Box *body;
    Context inner = with_dimension(c, e);
    expect_path(want);
    if (KIND(want) == TYPE_PATH) {
        body = read_type(inner, e->body);
    } else {
        Box *at = line_type(want, inner.width, axis(c.width));
        body = term(inner, e->body, at);
    }
    location = e->at;
    return abstraction(want, body, c.width);
}

static Box *coerce(Context c, Expr *e)
{
    Box *line, *x, *out = box(c.width);
    Nat start, end;
    int i;
    arity(e, 4);
    line = family(c, ARG(0));
    start = dimension(c, ARG(1));
    end = dimension(c, ARG(2));
    x = term(c, ARG(3), restrict_to(line, c.width, start));
    for (i = 0; i < c.width; ++i) {
        Map *a = point(line, i + c.width * has(start, i)).edge;
        Map *b = point(line, i + c.width * has(end, i)).edge;
        out->p[i].value = move(compose(inverse(a), b), point(x, i).value);
    }
    return relabel(out, restrict_to(line, c.width, end));
}

static Box *transport(Context c, Expr *e)
{
    Box *p, *x, *out = box(c.width);
    int i;
    arity(e, 2);
    p = term(c, ARG(0), NULL);
    outer(p, TYPE_PATH);
    x = term(c, ARG(1), project(p, 0));
    for (i = 0; i < c.width; ++i)
        out->p[i].value = move(point(p, i).value->map, point(x, i).value);
    return relabel(out, project(p, 1));
}

static Box *equivalence(Context c, Expr *e, Box *want)
{
    Box *a, *b, *f, *g, *out = box(c.width);
    int i;
    arity(e, 2);
    outer(want, EQUIV);
    a = project(want, 0);
    b = project(want, 1);
    f = term(c, ARG(0), make_form(PI, a, b));
    g = term(c, ARG(1), make_form(PI, b, a));
    location = e->at;
    for (i = 0; i < c.width; ++i)
        out->p[i].value = iso(bijection(point(a, i).type, point(b, i).type,
                                        point(f, i).value, point(g, i).value));
    return relabel(out, want);
}

Box *cubical(Context c, Expr *e, Box *want)
{
    const char *s = head(e);
    Box *p, *q;
    if (e->form == LINE)
        return line_term(c, e, want);
    if (is(s, "refl")) {
        arity(e, 0);
        return reflexive(want);
    }
    if (is(s, "at")) {
        Nat d;
        arity(e, 2);
        d = dimension(c, ARG(1));
        p = term(c, ARG(0), NULL);
        outer(p, PATH);
        return line_type(p, c.width, d);
    }
    if (is(s, "coe"))
        return coerce(c, e);
    if (is(s, "equiv"))
        return equivalence(c, e, want);
    if (is(s, "transport"))
        return transport(c, e);
    if (is(s, "glue") || is(s, "unglue"))
        return glue_element(c, e, is(s, "unglue"));
    if (is(s, "ua") || is(s, "pathEquiv")) {
        int ua = is(s, "ua");
        arity(e, 1);
        p = term(c, ARG(0), NULL);
        outer(p, ua ? EQUIV : TYPE_PATH);
        return relabel(p, make_form(ua ? TYPE_PATH : EQUIV, project(p, 0), project(p, 1)));
    }
    if (is(s, "inv") || is(s, "compose")) {
        arity(e, is(s, "inv") ? 1 : 2);
        p = term(c, ARG(0), NULL);
        expect_path(p);
        if (e->argc == 1) return reverse_path(p);
        q = term(c, ARG(1), NULL);
        expect_path(q);
        return compose_paths(p, q);
    }
    return NULL;
}
