#include "similarity.h"
#include <float.h>

/* A power-of-two scale is exact on the predictor's binary64 values.
   Check before converting to an integer. Adding 0.5 first can change
   the decision at the largest binary64 value below a half. */
int round_component(double x, unsigned scale, int32_t *out)
{
    double a;
    int32_t magnitude;
    if (!scale || scale > 65536 || !(x >= -DBL_MAX && x <= DBL_MAX)) return 0;
    a = x < 0.0 ? -x : x;
    if (a >= (double)KEY_LIMIT + 0.5) return 0;
    a *= (double)scale;
    if (a >= (double)KEY_LIMIT + 0.5) return 0;
    magnitude = (int32_t)a;
    if (a - (double)magnitude >= 0.5) ++magnitude;
    *out = x < 0.0 ? -magnitude : magnitude;
    return 1;
}

uint32_t squared_norm(const IntegerKey *key)
{
    unsigned i;
    uint32_t result = 0;
    if (!key->dimension || key->dimension > KEY_WIDTH)
        fail("BOUND_KEY", "expected 1 to %u coordinates", KEY_WIDTH);
    for (i = 0; i < key->dimension; ++i) {
        int32_t x = key->part[i];
        if (x < -KEY_LIMIT || x > KEY_LIMIT)
            fail("KEY_RANGE", "coordinate %u exceeds the signed bound", i);
        result += (uint32_t)(x * x);
    }
    return result;
}

void check_ring(unsigned dimension, Nat n)
{
    if (!dimension || dimension > KEY_WIDTH || n < dimension ||
        n > RING_LIMIT || (n & (n - 1u)))
        fail("BOUND_RING", "need a power of two from %u through %u", dimension, RING_LIMIT);
}

/* In ascending degree, star fixes 1 and sends X^j to -X^(n-j)
   for positive j. The product degree is below 2*n. One wrap suffices. */
Monomial times_star(unsigned i, unsigned j, unsigned n)
{
    Monomial m = {i + (j ? n - j : 0), j ? -1 : 1};
    if (m.degree >= n) {
        m.degree -= n;
        m.sign = -m.sign;
    }
    return m;
}

static void compatible(const IntegerKey *x, const IntegerKey *y)
{
    if (x->dimension != y->dimension)
        fail("TYPE_MISMATCH", "the two key dimensions must agree");
    if (!x->norm || !y->norm || squared_norm(x) != x->norm || squared_norm(y) != y->norm)
        fail("GRAM_NORM", "expected two keys with checked positive norms");
}

GramTriple direct_gram(const IntegerKey *x, const IntegerKey *y)
{
    GramTriple g = {0, 0, 0};
    unsigned i;
    compatible(x, y);
    for (i = 0; i < x->dimension; ++i) {
        int32_t u = x->part[i], v = y->part[i];
        g.dot += (int64_t)u * v;
        g.left += (uint32_t)(u * u);
        g.right += (uint32_t)(v * v);
    }
    return g;
}

GramTriple ring_gram(const IntegerKey *x, const IntegerKey *y, unsigned n)
{
    int64_t xy[RING_LIMIT] = {0}, xx[RING_LIMIT] = {0}, yy[RING_LIMIT] = {0};
    unsigned i, j;
    GramTriple ref = direct_gram(x, y);
    check_ring(x->dimension, n);
    /* Missing high coefficients are zero. For fixed i, the map from j
       to reduced degree is injective. Each sum has at most d terms. */
    for (i = 0; i < x->dimension; ++i) {
        for (j = 0; j < y->dimension; ++j) {
            Monomial m = times_star(i, j, n);
            int64_t a = (int64_t)m.sign * x->part[i];
            int64_t b = (int64_t)m.sign * y->part[i];
            xy[m.degree] += a * y->part[j];
            xx[m.degree] += a * x->part[j];
            yy[m.degree] += b * y->part[j];
        }
    }
    if (xy[0] != ref.dot || xx[0] != ref.left || yy[0] != ref.right)
        unknown("constant terms disagree with direct integer products");
    return (GramTriple){xy[0], (uint32_t)xx[0], (uint32_t)yy[0]};
}

Weight kernel_weight(GramTriple g)
{
    uint64_t m, a, b, u, v;
    if (g.dot < -(int64_t)GRAM_LIMIT || g.dot > GRAM_LIMIT ||
        !g.left || g.left > GRAM_LIMIT || !g.right || g.right > GRAM_LIMIT)
        fail("GRAM_NORM", "Gram coordinates outside the checked bounds");
    if (g.dot <= 0) return (Weight){0, 1};
    m = (uint64_t)g.dot;
    a = u = m * m;
    b = v = (uint64_t)g.left * g.right;
    while (v) {
        uint64_t r = u % v;
        u = v;
        v = r;
    }
    return (Weight){a / u, b / u};
}
