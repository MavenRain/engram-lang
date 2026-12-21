#include "fri.h"
#include <stdlib.h>

/* The public specialization supplies three multilinear tables.
   The fourth table is the multilinear equality weight at a random
   point. Vanishing of the weighted sum tests every gate at once. */
typedef struct { Ext a, b, c, w; } Row;

static Ext line_at(Ext left, Ext right, Ext t)
{
    return ext_add(left, ext_mul(t, ext_sub(right, left)));
}

static Row restrict_row(Row l, Row r, Ext t)
{
    Row z;
    z.a = line_at(l.a, r.a, t);
    z.b = line_at(l.b, r.b, t);
    z.c = line_at(l.c, r.c, t);
    z.w = line_at(l.w, r.w, t);
    return z;
}

/* Interpolate the two halves in the highest remaining variable.
   Sum w(X) * (a(X) b(X) - c(X)) in the coefficient basis. */
static void accumulate(Ext coeff[4], Row l, Row r)
{
    Ext da = ext_sub(r.a, l.a), db = ext_sub(r.b, l.b);
    Ext dc = ext_sub(r.c, l.c), dw = ext_sub(r.w, l.w);
    Ext p[3];
    unsigned i;
    p[0] = ext_sub(ext_mul(l.a, l.b), l.c);
    p[1] = ext_sub(ext_add(ext_mul(l.a, db), ext_mul(da, l.b)), dc);
    p[2] = ext_mul(da, db);
    for (i = 0; i < 3; ++i) {
        coeff[i] = ext_add(coeff[i], ext_mul(l.w, p[i]));
        coeff[i+1] = ext_add(coeff[i+1], ext_mul(dw, p[i]));
    }
}

static Ext evaluate_cubic(const Ext coeff[4], Ext x)
{
    Ext v = coeff[3];
    int j;
    for (j = 2; j >= 0; --j) v = ext_add(ext_mul(v, x), coeff[j]);
    return v;
}

void reduce_equations(Argument *arg, const Equations *e, Reduced *r)
{
    Ext claim = ext_base(0);
    Row *row;
    unsigned i, n = TRACE_N, half;
    while (n < e->count) n *= 2;
    row = proof_space(n, sizeof *row);
    for (i = 0; i < e->count; ++i) {
        row[i].a = ext_base(e->eq[i].a);
        row[i].b = ext_base(e->eq[i].b);
        row[i].c = ext_base(e->eq[i].c);
    }
    row[0].w = ext_base(1);
    for (half = 1; half < n; half *= 2) {
        Ext t = challenge(arg, "point");
        for (i = 0; i < half; ++i) {
            row[i+half].w = ext_mul(t, row[i].w);
            row[i].w = ext_sub(row[i].w, row[i+half].w);
        }
    }

    while (n > TRACE_N) {
        unsigned j;
        Ext coeff[4] = {0}, t, ends;
        Sha3 s = {{0}, 0};
        Hash h;
        half = n / 2;
        if (arg->random)
            for (i = 0; i < half; ++i) accumulate(coeff, row[i], row[i+half]);
        for (j = 0; j < 4; ++j) {
            coeff[j] = wire_ext(arg, coeff[j]);
            absorb_ext(&s, coeff[j]);
        }
        ends = ext_add(coeff[0], evaluate_cubic(coeff, ext_base(1)));
        require_proof(ext_same(ends, claim), "sumcheck endpoints");
        h = sha3_finish(&s);
        message(arg, "cubic", h.bytes, HASH_BYTES);
        t = challenge(arg, "restrict");
        claim = evaluate_cubic(coeff, t);
        for (i = 0; i < half; ++i) row[i] = restrict_row(row[i], row[i+half], t);
        n = half;
    }
    for (i = 0; i < TRACE_N; ++i) {
        r->a[i] = row[i].a;
        r->b[i] = row[i].b;
        r->c[i] = row[i].c;
        r->w[i] = row[i].w;
    }
    r->mean = ext_scale(claim, fp_pow(TRACE_N, FP_P-2));
    free(row);
}
