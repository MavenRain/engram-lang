#include "limb_witness.h"

/* Three 1024-bit factors and an addition fit in 258 radix-4096
   digits. No column of the school product has over 86 summands.
   Even with its incoming carry the coefficient is below p. */
#define RAD 4096u
#define WIDTH 260u

typedef struct { unsigned n; Fp limb[WIDTH]; } Digits;

static void push_limb(Digits *d, Fp v)
{
    if (d->n == WIDTH || v >= RAD) unknown("execution digit bound");
    d->limb[d->n++] = v;
}

static void clean_digits(Digits *a)
{
    while (a->n && !a->limb[a->n-1]) --a->n;
}

static void unpack_digits(Digits *d, const Big *x, Nat small)
{
    unsigned i, bits = 0, n = x ? x->size : 2;
    uint64_t acc = 0;
    d->n = 0;
    if (n > LIMBS) unknown("execution limb count");
    for (i = 0; i < n; ++i) {
        uint32_t w = x ? x->digit[i] : (uint32_t)(small >> (32*i));
        acc |= (uint64_t)w << bits;
        bits += 32;
        while (bits >= 12) {
            push_limb(d, (Fp)(acc % RAD));
            acc >>= 12;
            bits -= 12;
        }
    }
    if (bits) push_limb(d, (Fp)acc);
    clean_digits(d);
}

static void split_q(Exact x, Digits *n, Digits *d)
{
    unpack_digits(n, x.large ? &x.large->n : NULL, x.n);
    unpack_digits(d, x.large ? &x.large->d : NULL, x.d);
    if (!d->n) unknown("execution denominator");
}

static void equal_digits(const Digits *a, const Digits *b)
{
    unsigned i;
    require_number(a->n, b->n);
    for (i = 0; i < a->n && i < b->n; ++i)
        equation(&recording->gates, a->limb[i], 1, b->limb[i]);
}

static void multiply_digits(Digits *out, const Digits *a, const Digits *b)
{
    unsigned i, j;
    Fp carry = 0;
    if (a->n + b->n > WIDTH || b->n > 86) unknown("execution multiply bound");
    out->n = 0;
    if (!a->n || !b->n) return;
    for (i = 0; i < a->n + b->n; ++i) {
        Fp col = carry;
        for (j = 0; j <= i && j < b->n; ++j) {
            Fp x, y, value_;
            if (i-j >= a->n) continue;
            x = a->limb[i-j];
            y = b->limb[j];
            value_ = x * y;
            equation(&recording->gates, x, y, value_);
            col += value_;
        }
        carry = col / RAD;
        push_limb(out, col % RAD);
        equation(&recording->gates, carry, RAD, col - out->limb[i]);
    }
    if (carry) unknown("execution multiply carry");
    clean_digits(out);
}

static void sum_digits(Digits *out, const Digits *a, const Digits *b)
{
    unsigned i;
    Fp carry = 0;
    out->n = 0;
    for (i = 0; i < a->n || i < b->n; ++i) {
        Fp col = carry;
        if (i < a->n) col += a->limb[i];
        if (i < b->n) col += b->limb[i];
        carry = col / RAD;
        push_limb(out, col % RAD);
        equation(&recording->gates, carry, RAD, col - out->limb[i]);
    }
    if (carry) push_limb(out, carry);
}

/* X = a/b, Y = c/d, Z = e/f. In either operation the right
   cross-product is b*d*e. Do not invert a rational in the field. */
void rational_gate(int sum, Exact x, Exact y, Exact z)
{
    Digits a, b, c, d, e, f, t, u, v, left, right;
    if (!positive(x) || !positive(y)) {
        Exact expected = sum ? (positive(x) ? x : y) : q_zero;
        if (!equal_q(expected, z)) unknown("arithmetic zero law");
        return;
    }
    if (!sum && (equal_q(x, q_one) || equal_q(y, q_one))) {
        if (!equal_q(equal_q(x, q_one) ? y : x, z)) unknown("arithmetic unit law");
        return;
    }
    event_word(EV_RATIONAL, (unsigned)sum);
    split_q(x, &a, &b);
    split_q(y, &c, &d);
    split_q(z, &e, &f);
    if (sum) {
        multiply_digits(&t, &a, &d);
        multiply_digits(&u, &c, &b);
        sum_digits(&v, &t, &u);
    } else multiply_digits(&v, &a, &c);
    multiply_digits(&left, &v, &f);
    multiply_digits(&t, &b, &d);
    multiply_digits(&right, &t, &e);
    equal_digits(&left, &right);
}

/* Long division in the CDF. 2*n = bit*d + remainder. */
void boundary_gate(const Big *num, const Big *den, unsigned digit, const Big *rest)
{
    Digits n, d, rem, twice, expect;
    unpack_digits(&n, num, 0);
    unpack_digits(&d, den, 0);
    unpack_digits(&rem, rest, 0);
    sum_digits(&twice, &n, &n);
    equation(&recording->gates, digit, digit, digit);
    if (digit) {
        sum_digits(&expect, &rem, &d);
        equal_digits(&twice, &expect);
    } else equal_digits(&twice, &rem);
}
