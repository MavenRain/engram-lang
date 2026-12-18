#include "kernel.h"
#include <inttypes.h>

static int max(int a, int b)
{
    return a > b ? a : b;
}

Box *box(int width)
{
    Box *b = allocate(1, sizeof(Box));
    if (width < 1 || width > (1 << DIMENSIONS) || (width & (width - 1)))
        unknown("invalid cube width");
    b->width = width;
    b->p = allocate((size_t)width, sizeof(Point));
    return b;
}

Box *flat(Type *t, Value *v)
{
    Box *b = box(1);
    b->p[0].type = t;
    b->p[0].value = v;
    return b;
}

Point point(Box *b, int vertex)
{
    return b->p[vertex & (b->width - 1)];
}

Box *section_from(Box *b, Value *v)
{
    Box *out = box(b->width);
    int i;
    for (i = 0; i < out->width; ++i) {
        out->p[i] = b->p[i];
        out->p[i].value = move(b->p[i].edge, v);
    }
    return out;
}

Box *make_form(Kind k, Box *a, Box *b)
{
    int i;
    Box *out = box(max(a->width, b ? b->width : 1));
    for (i = 0; i < out->width; ++i) {
        Point l = point(a, i);
        Type *t = type(k, l.type, b ? point(b, i).type : NULL);
        out->p[i].type = t;
        out->p[i].edge = structure(out->p[0].type, t, l.edge,
                                    b ? point(b, i).edge : NULL, NULL);
    }
    return out;
}

static Map *component(Map *m, int side, Value *x)
{
    Map *first, *second;
    charge();
    if (!m) return NULL;
    if (m->kind == INVERSE) {
        if (x)
            x = move(inverse(component(m->a, 0, NULL)), x);
        return inverse(component(m->a, side, x));
    }
    if (m->kind == COMPOSE) {
        first = component(m->a, side, x);
        if (x)
            x = move(component(m->a, 0, NULL), x);
        second = component(m->b, side, x);
        return compose(first, second);
    }
    if (m->kind != STRUCTURE)
        fail("PATH_FAMILY", "unglue before eliminating a varying presentation");
    if (!side) return m->a;
    if (!m->rows) return m->b;
    if (!x) unknown("missing fiber coordinate");
    return m->rows[position(m->source->a, x)];
}

static Box *part(Box *t, int side, Box *arg)
{
    int i, n = max(t->width, arg ? arg->width : 1);
    Box *out = box(n);
    for (i = 0; i < n; ++i) {
        Point v = point(t, i);
        Type *a = v.type;
        if (a->kind != t->p[0].type->kind)
            fail("PATH_FAMILY", "expected a uniform outer constructor");
        out->p[i].type = arg ? fiber(a, point(arg, i).value) : side ? a->b : a->a;
        if (!out->p[i].type)
            unknown("missing component type");
        out->p[i].edge = component(v.edge, side, arg ? arg->p[0].value : NULL);
        if (a->kind == PATH)
            out->p[i].value = side ? a->right : a->left;
    }
    return out;
}

Box *project(Box *t, int side)
{
    return part(t, side, NULL);
}

Box *result_type(Box *f, Box *argument)
{
    return part(f, 1, argument);
}

Box *application(Box *f, Box *argument)
{
    int i;
    Box *out;
    if (f->p[0].type->kind != PI)
        fail("TYPE_FUNCTION", "expected a map, got %s", label(f->p[0].type));
    require_type(project(f, 0), argument);
    out = result_type(f, argument);
    for (i = 0; i < out->width; ++i) {
        Point fn = point(f, i);
        out->p[i].value = apply(fn.type, fn.value, point(argument, i).value);
    }
    section(out);
    return out;
}

int same_family(Box *a, Box *b)
{
    int i, n;
    if (a == b) return 1;
    n = max(a->width, b->width);
    for (i = 0; i < n; ++i) {
        Point x = point(a, i), y = point(b, i);
        if (!same_type(x.type, y.type) || !same_map(a->p[0].type, x.edge, y.edge))
            return 0;
    }
    return 1;
}

void require_type(Box *want, Box *got)
{
    int i, n;
    if (!want || want == got) return;
    n = max(want->width, got->width);
    for (i = 0; i < n; ++i) {
        Point x = point(want, i), y = point(got, i);
        if (!same_type(x.type, y.type)) {
            if (x.type->kind == FIN && y.type->kind == FIN)
                fail("TYPE_MISMATCH", "expected Fin %" PRIu64 ", got Fin %" PRIu64,
                     x.type->limit, y.type->limit);
            if (x.type->kind == DIRECTED || y.type->kind == DIRECTED)
                fail("DIRECTED_USE", "execution evidence is not a path");
            fail("TYPE_MISMATCH", "expected %s, got incompatible %s at vertex %d",
                 label(x.type), label(y.type), i);
        }
        if (!same_map(want->p[0].type, x.edge, y.edge))
            fail("PATH_FAMILY", "transport differs at vertex %d", i);
    }
}

void section(Box *b)
{
    int i;
    for (i = 1; i < b->width; ++i) {
        Point p = b->p[i];
        if (!same_value(p.type, move(p.edge, b->p[0].value), p.value))
            fail("PATH_FAMILY", "term does not commute with transport to vertex %d", i);
    }
}

static int bit(Nat mask, int i)
{
    return (int)((mask >> i) & 1);
}

/* Pull back along a Dedekind dimension. Rebase all frames at the
   new vertex zero. The other coordinates may be duplicated or dropped. */
Box *restrict_to(Box *b, int width, Nat mask)
{
    int i;
    Box *out;
    Map *start;
    if (b->width <= width)
        return b;
    out = box(width);
    start = inverse(point(b, bit(mask, 0) * width).edge);
    for (i = 0; i < width; ++i) {
        Point p = point(b, i + bit(mask, i) * width);
        out->p[i] = p;
        out->p[i].edge = i ? compose(start, p.edge) : NULL;
    }
    return out;
}

Box *path_type(int width, Box *line, Box *x, Box *y)
{
    int i;
    Box *out = box(width);
    require_type(restrict_to(line, width, 0), x);
    require_type(restrict_to(line, width, UINT64_MAX), y);
    for (i = 0; i < width; ++i) {
        Point a = point(x, i), b = point(y, i);
        Type *p = type(PATH, a.type, b.type);
        p->left = a.value;
        p->right = b.value;
        p->across = compose(inverse(point(line, i).edge), point(line, i + width).edge);
        out->p[i].type = p;
        out->p[i].edge = structure(out->p[0].type, p, a.edge, b.edge, NULL);
    }
    return out;
}

/* The i0 face carries e : A ~= B and i1 carries the identity on B.
   Each comparison goes from the visible fiber into the common base. */
void finish_glue(Box *out)
{
    int i;
    for (i = 0; i < out->width; ++i) {
        Map *via = compose(out->comparison[0], point(out->base, i).edge);
        out->p[i].edge = i ? compose(via, inverse(out->comparison[i])) : NULL;
    }
}

Box *type_line(Box *p, int width, Nat mask)
{
    int i;
    Box *a = project(p, 0), *b = project(p, 1), *out = box(width);
    out->base = b;
    out->comparison = allocate((size_t)width, sizeof(Map *));
    for (i = 0; i < width; ++i) {
        if (bit(mask, i)) {
            out->p[i].type = point(b, i).type;
        } else {
            out->p[i].type = point(a, i).type;
            out->comparison[i] = point(p, i).value->map;
        }
    }
    finish_glue(out);
    return out;
}

Box *line_type(Box *p, int width, Nat mask)
{
    Box *out = box(width), *start = project(p, 0), *end = project(p, 1);
    int i;
    Map *back = bit(mask, 0) ? inverse(p->p[0].type->across) : NULL;
    for (i = 0; i < width; ++i) {
        int last = bit(mask, i);
        Map *to = compose(back, point(start, i).edge);
        out->p[i] = point(last ? end : start, i);
        if (last)
            to = compose(to, point(p, i).type->across);
        out->p[i].edge = i ? to : NULL;
    }
    return out;
}

Box *abstraction(Box *path, Box *body, int width)
{
    Box *a = project(path, 0), *b = project(path, 1), *out = box(width);
    int i;
    if (!same_family(a, restrict_to(body, width, 0)) ||
        !same_family(b, restrict_to(body, width, UINT64_MAX)))
        fail("PATH_END", "line has the wrong endpoint type or transport");
    for (i = 0; i < width; ++i) {
        Point left = point(body, i), right = point(body, i + width);
        Point x = point(a, i), y = point(b, i);
        out->p[i] = point(path, i);
        if (out->p[i].type->kind == TYPE_PATH) {
            out->p[i].value = iso(compose(inverse(left.edge), right.edge));
        } else {
            if (!same_value(x.type, x.value, left.value))
                fail("PATH_END", "line differs at i0, vertex %d", i);
            if (!same_value(y.type, y.value, right.value))
                fail("PATH_END", "line differs at i1, vertex %d", i);
            out->p[i].value = value(PROOF, NULL, NULL, NULL);
        }
    }
    section(out);
    return out;
}

static Box *path_action(Box *x, Box *y)
{
    int i;
    Box *a = project(x, y ? 0 : 1);
    Box *b = y ? project(y, 1) : project(x, 0);
    Kind k = x->p[0].type->kind;
    Box *out = box(max(a->width, b->width));
    if (y) {
        Box *end = project(x, 1), *start = project(y, 0);
        require_type(end, start);
        if (k == PATH && !same_value(end->p[0].type, end->p[0].value, start->p[0].value))
            fail("PATH_END", "middle values must agree for composition");
    }
    for (i = 0; i < out->width; ++i) {
        Point l = point(a, i), r = point(b, i), f = point(x, i);
        Type *p = type(k, l.type, r.type);
        if (k == TYPE_PATH) {
            Map *m = f.value->map;
            out->p[i].value = iso(y ? compose(m, point(y, i).value->map) : inverse(m));
        } else {
            Map *m = f.type->across;
            p->left = l.value;
            p->right = r.value;
            p->across = y ? compose(m, point(y, i).type->across) : inverse(m);
            out->p[i].value = value(PROOF, NULL, NULL, NULL);
        }
        out->p[i].type = p;
        out->p[i].edge = structure(out->p[0].type, p, l.edge, r.edge, NULL);
    }
    section(out);
    return out;
}

Box *compose_paths(Box *x, Box *y)
{
    if (x->p[0].type->kind != y->p[0].type->kind)
        fail("TYPE_MISMATCH", "compose paths at the same level");
    return path_action(x, y);
}

Box *reverse_path(Box *x)
{
    return path_action(x, NULL);
}
