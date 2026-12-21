#include "fri.h"
#include <stdlib.h>
#include <string.h>

static Fp fp_inverse(Fp a)
{
    if (!a) unknown("zero proof divisor");
    return fp_pow(a, FP_P - 2);
}

static Fp root(unsigned n)
{
    return fp_pow(FP_GEN, (FP_P - 1) / n);
}

static void transform(Ext *v, unsigned n, int invert)
{
    unsigned i, j = 0, size;
    for (i = 1; i < n; ++i) {
        unsigned bit = n >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j) {
            Ext x = v[i];
            v[i] = v[j];
            v[j] = x;
        }
    }
    for (size = 2; size <= n; size *= 2) {
        Fp step = root(size);
        unsigned half = size/2;
        if (invert) step = fp_inverse(step);
        for (i = 0; i < n; i += size) {
            Fp omega = 1;
            for (j = 0; j < half; ++j) {
                Ext u = v[i+j], t = ext_scale(v[i+j+half], omega);
                v[i+j] = ext_add(u, t);
                v[i+j+half] = ext_sub(u, t);
                omega = fp_mul(omega, step);
            }
        }
    }
    if (invert) {
        Fp factor = fp_inverse(n);
        for (i = 0; i < n; ++i) v[i] = ext_scale(v[i], factor);
    }
}

static void shifted(Ext *coeff, unsigned count)
{
    unsigned i;
    Fp shift = 1;
    for (i = 0; i < count; ++i) {
        coeff[i] = ext_scale(coeff[i], shift);
        shift = fp_mul(shift, FP_GEN);
    }
    memset(coeff + count, 0, (DOMAIN-count) * sizeof *coeff);
    transform(coeff, DOMAIN, 0);
}

static void public_column(Ext *v)
{
    transform(v, TRACE_N, 1);
    shifted(v, TRACE_N);
}

static Ext increment(const Reduced *r, unsigned i)
{
    Ext product = ext_mul(r->a[i], r->b[i]);
    return ext_sub(ext_mul(r->w[i], ext_sub(product, r->c[i])), r->mean);
}

static void witness(Argument *arg, const Reduced *r, Openings *o)
{
    Ext total = random_ext(arg);
    unsigned i;
    for (i = 0; i < TRACE_N; ++i) {
        o->state[i] = total;
        total = ext_add(total, increment(r, i));
    }
    require_proof(ext_same(total, o->state[0]), "accumulator does not close");
    transform(o->state, TRACE_N, 1);
    /* S = interpolated state + (X^n - 1)R. B is independent. */
    for (i = 0; i < TRACE_N; ++i) {
        Ext z = random_ext(arg);
        o->state[i] = ext_sub(o->state[i], z);
        o->state[i+TRACE_N] = z;
    }
    for (i = 0; i < 2*TRACE_N; ++i) o->blind[i] = random_ext(arg);
    shifted(o->state, 2*TRACE_N);
    shifted(o->blind, 2*TRACE_N);
}

typedef struct {
    Ext alpha, beta;
    Fp reciprocal[STRIDE];
} Combination;

static Ext combination(const Reduced *r, const Openings *o, const Combination *c, unsigned i)
{
    Ext s = o->state[i], next = o->state[(i + STRIDE) % DOMAIN];
    Ext delta = ext_sub(ext_sub(next, s), increment(r, i));
    Ext quotient = ext_scale(delta, c->reciprocal[i % STRIDE]);
    Ext mixed = ext_add(ext_mul(c->alpha, s), ext_mul(c->beta, o->blind[i]));
    return ext_add(quotient, mixed);
}

/* Exhaustive binary FRI. Each complete layer is fixed before the
   challenge. The next layer is on the squared coset, in natural order. */
static void fold_layers(Argument *arg, const Ext *word)
{
    Ext *layer = proof_space(DOMAIN, sizeof *layer);
    unsigned i, n = DOMAIN;
    Fp offset = FP_GEN, half = fp_inverse(2);
    memcpy(layer, word, DOMAIN * sizeof *layer);
    for (;;) {
        Sha3 s = {{0}, 0};
        Ext t;
        Fp factor, step;
        hash_word(&s, n);
        for (i = 0; i < n; ++i) absorb_ext(&s, layer[i]);
        expect_hash(arg, "fri-layer", sha3_finish(&s));
        if (n == RATE_INV) break;
        t = challenge(arg, "fri-fold");
        factor = fp_mul(half, fp_inverse(offset));
        step = fp_inverse(root(n));
        n /= 2;
        for (i = 0; i < n; ++i) {
            Ext a = layer[i], b = layer[i+n];
            Ext even = ext_scale(ext_add(a, b), half);
            Ext odd = ext_scale(ext_sub(a, b), factor);
            layer[i] = ext_add(even, ext_mul(t, odd));
            factor = fp_mul(factor, step);
        }
        offset = fp_mul(offset, offset);
    }
    for (i = 1; i < n; ++i)
        require_proof(ext_same(layer[0], layer[i]), "FRI final degree");
    free(layer);
}

void argument_fri(Argument *arg, Reduced *r)
{
    Openings *o = proof_space(1, sizeof *o);
    Ext *word = proof_space(DOMAIN, sizeof *word);
    Combination c;
    unsigned i;
    Fp zn = fp_pow(FP_GEN, TRACE_N);
    if (fp_pow(FP_GEN, (FP_P-1)/2) != FP_P-1 ||
        fp_pow(root(DOMAIN), DOMAIN/2) != FP_P-1)
        unknown("invalid proof field or domain");
    if (arg->random) witness(arg, r, o);
    commit_rows(arg, o);
    c.alpha = challenge(arg, "trace-weight");
    c.beta = challenge(arg, "blind-weight");
    require_proof(!ext_same(c.beta, ext_base(0)), "zero blind weight");
    for (i = 0; i < STRIDE; ++i) {
        c.reciprocal[i] = fp_inverse(fp_sub(zn, 1));
        zn = fp_mul(zn, root(STRIDE));
    }
    public_column(r->a);
    public_column(r->b);
    public_column(r->c);
    public_column(r->w);
    for (i = 0; i < DOMAIN; ++i) {
        if (arg->random) word[i] = combination(r, o, &c, i);
        word[i] = wire_ext(arg, word[i]);
    }
    fold_layers(arg, word);
    open_rows(arg, o);
    for (i = 0; i < PROBES; ++i) {
        unsigned j = o->query[i];
        require_proof(ext_same(word[j], combination(r, o, &c, j)), "AIR transition");
    }
    free(word);
    free(o);
}
