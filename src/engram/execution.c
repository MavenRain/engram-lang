#include "check.h"

/* A twisted prism reverses the old cube in its zero face and keeps it
   in its one face. Joining the two paths orders every directed edge. */
static void prism(int *order, int size)
{
    int i;
    for (i = 0; i < size; ++i)
        order[size + i] = order[i] + size;
    for (i = 0; i < size; ++i)
        order[i] = order[2 * size - 1 - i] - size;
}

static Box *branch(Context c, Expr *e)
{
    Box *src, *dst, *nat = flat(scalar(NAT), NULL);
    Env *d;
    arity(e, 3);
    if (!c.directing)
        fail("DIRECTED_USE", "branch belongs to an execution");
    d = ARG(0)->form == NAME ? lookup(c, head(ARG(0))) : NULL;
    if (!d || d->kind != DIRECTION)
        fail("DIM_SORT", "expected a directed coordinate");
    src = term(c, ARG(1), nat);
    dst = term(c, ARG(2), nat);
    return d->mask ? dst : src;
}

Box *directed(Context c, Expr *e, Box *want)
{
    int order[1 << DIMENSIONS] = {0};
    int i, j, count;
    Nat first = 0, last = 0;
    Type *t;
    if (is(head(e), "branch")) return branch(c, e);
    if (!want || KIND(want) != DIRECTED || c.directing || c.env)
        fail("DIRECTED_USE", "use a top-level Exec judgment");
    t = ROOT(want);
    if (is(head(e), "close")) {
        arity(e, 0);
        if (t->left->lo != t->right->lo)
            fail("EXEC_END", "closing must keep the budget");
    } else {
        if (e->argc > DIMENSIONS)
            fail("BOUND_DIM", "at most %d directed axes", DIMENSIONS);
        count = 1 << e->argc;
        for (i = 1; i < count; i *= 2)
            prism(order, i);
        for (i = 0; i < count; ++i) {
            Context vertex = c;
            Value *v;
            vertex.directing = 1;
            for (j = 0; j < e->argc; ++j)
                vertex = extend(vertex, ARG(j)->at, DIRECTION, NULL, (order[i] >> j) & 1);
            v = term(vertex, e->body, flat(scalar(NAT), NULL))->p[0].value;
            location = e->at;
            if (!number_known(v))
                fail("EXEC_END", "expected a closed budget");
            if (i == 0)
                first = v->lo;
            else if (!last || v->lo != last - 1)
                fail("EXEC_ORDER", "expected one text step at directed vertex %d", order[i]);
            last = v->lo;
        }
        if (first != t->left->lo || last != t->right->lo)
            fail("EXEC_END", "wrong source or target budget");
    }
    return flat(t, value(PROOF, NULL, NULL, NULL));
}
