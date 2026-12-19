#include "cells.h"

/* There is a unique possible answer along every edge. Install the
   first answer, then compare every other derivation in its own fiber. */
static void agree(Box *x, Box *y, Token *at, int g, int row)
{
    int i;
    location = at;
    require_type(x, y);
    for (i = 0; i < x->width || i < y->width; ++i) {
        Point a = point(x, i);
        if (!same_value(a.type, a.value, point(y, i).value)) {
            if (g < 0)
                fail("REFUSE_DESCENT", "the section disagrees with the seed");
            fail("REFUSE_DESCENT",
                 "generator %d at class %d has incompatible results at vertex %d",
                 g, row, i);
        }
    }
}

static Box *element(Type *t, int row)
{
    return flat(t, member(t, row));
}

/* With a dependent certificate h, the algebra at g,w must take
   B(w) to B(gw). Compare the whole result there, including evidence. */
static Box *indexed(Context c, Expr *e, Box *word, Type *t, Algebra *p)
{
    Box *h = term(c, ARG(2), NULL);
    Box *step = term(c, ARG(0), NULL);
    Box *start = application(h, element(t, p->unit));
    Box *z = term(c, ARG(1), start);
    Box *letters = flat(t->a->a, NULL);
    int g, i;
    agree(start, z, e->at, -1, 0);
    location = ARG(0)->at;
    outer(step, PI);
    require_type(letters, project(step, 0));
    if (!p->letters) {
        /* Generation leaves only the unit. Check the closed step type
           even though there is no letter at which to apply it. */
        Box *edge = make_form(PI, start, start);
        require_type(make_form(PI, letters, make_form(PI, flat(t, NULL), edge)), step);
    }
    for (g = 0; g < p->letters; ++g) {
        Box *f = application(step, element(t->a->a, g));
        for (i = 0; i < p->size; ++i) {
            int to = product(p, p->gen[g], i);
            Box *x = element(t, i);
            Box *here = application(h, x);
            Box *there = application(h, element(t, to));
            Box *edge = application(f, x);
            Box *result;
            location = ARG(0)->at;
            /* Check the whole map B(w) -> B(gw), including inputs
               other than the proposed section value h(w). */
            require_type(make_form(PI, here, there), edge);
            result = application(edge, here);
            agree(there, result, e->at, g, i);
        }
    }
    return application(h, word);
}

typedef struct {
    Type *source;
    Algebra *target;
    Box *zero;
    Box *step[ROWS];
    int image[ROWS];
} Descent;

static Box *advance(Descent *d, int g, Box *x)
{
    if (d->target) {
        Type *t = ROOT(d->zero);
        int y = rank_of(t, x->p[0].value);
        return element(t, product(d->target, d->image[g], y));
    }
    return application(d->step[g], x);
}

/* Check all letters at all classes, even when the caller asks only
   for the empty word. Never use an unfinished table for a judgment. */
static Box *descend(Descent *d, Box *word, Token *at)
{
    Algebra *p = monoid(d->source);
    Box *answers[ROWS] = {NULL};
    int queue[ROWS], i, g, n = 1;
    queue[0] = p->unit;
    answers[p->unit] = d->zero;
    for (i = 0; i < n; ++i) {
        int row = queue[i];
        for (g = 0; g < p->letters; ++g) {
            int to = product(p, p->gen[g], row);
            Box *next = advance(d, g, answers[row]);
            if (!answers[to]) {
                answers[to] = next;
                queue[n++] = to;
            } else {
                agree(answers[to], next, at, g, row);
            }
        }
    }
    if (n != p->size) unknown("incomplete descent table");
    return answers[rank_of(d->source, word->p[0].value)];
}

Box *cell_fold(Context c, Expr *e, Box *want, Box *word)
{
    Descent d = {0};
    Box *letters, *f;
    Algebra *p;
    int g;
    d.source = fixed(word);
    p = monoid(d.source);
    if (e->argc == 4)
        return indexed(c, e, word, d.source, p);
    d.zero = term(c, ARG(1), want);
    letters = flat(d.source->a->a, NULL);
    f = term(c, ARG(0), make_form(PI, letters, make_form(PI, d.zero, d.zero)));
    for (g = 0; g < p->letters; ++g)
        d.step[g] = application(f, element(ROOT(letters), g));
    return descend(&d, word, e->at);
}

Box *substitution(Context c, Expr *e, Box *want)
{
    Descent d = {0};
    int keep = is(head(e), "Bag.eligible"), bind = is(head(e), "bind");
    int g;
    Box *word, *f, *result;
    Type *target, *letters;
    Algebra *p;
    if (!keep && (!want || (KIND(want) != CELL && KIND(want) != CONTEXTS)))
        fail("REFUSE_DESCENT", "annotate a checked target for '%s'", head(e));
    arity(e, 2);
    word = term(c, ARG(1), keep ? want : NULL);
    d.source = fixed(word);
    if (keep && (d.source->kind != CELL || d.source->a->kind != BAG_MODEL))
        fail("TYPE_MISMATCH", "eligibility needs a checked bag");
    target = keep ? d.source : fixed(want);
    p = monoid(d.source);
    d.target = monoid(target);
    d.zero = element(target, d.target->unit);
    letters = d.source->a->a;
    result = flat(keep ? scalar(BOOL) : bind ? target : target->a->a, NULL);
    f = term(c, ARG(0), make_form(PI, flat(letters, NULL), result));
    for (g = 0; g < p->letters; ++g) {
        Value *y = apply(ROOT(f), f->p[0].value, member(letters, g));
        if (keep)
            d.image[g] = position(scalar(BOOL), y) ? p->gen[g] : p->unit;
        else if (bind)
            d.image[g] = rank_of(target, y);
        else
            d.image[g] = d.target->gen[position(target->a->a, y)];
    }
    return descend(&d, word, e->at);
}
