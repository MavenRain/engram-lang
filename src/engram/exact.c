#include "limb_witness.h"
#include <inttypes.h>
#include <stdio.h>
const Exact q_zero = {0, 1, NULL}, q_one = {1, 1, NULL};

static void too_big(void)
{
    unknown("decoder arithmetic exceeds 1024 bits");
}

static Nat gcd64(Nat a, Nat b)
{
    while (b) {
        Nat next = a % b;
        a = b;
        b = next;
    }
    return a;
}

Exact fraction(Nat n, Nat d)
{
    Nat g;
    if (!d) unknown("decoder denominator is zero");
    g = gcd64(n, d);
    return (Exact){n / g, d / g, NULL};
}

static Big big(Nat n)
{
    Big x = {0, {0}};
    if (n) {
        x.digit[0] = (uint32_t)n;
        x.size = 1;
        if (n >> 32) {
            x.digit[1] = (uint32_t)(n >> 32);
            x.size = 2;
        }
    }
    return x;
}

static Large limbs(Exact x)
{
    if (x.large) return *x.large;
    return (Large){big(x.n), big(x.d)};
}

static Nat small(const Big *x)
{
    if (x->size > 2) too_big();
    if (x->size < 2) return x->size ? x->digit[0] : 0;
    return ((Nat)x->digit[1] << 32) | x->digit[0];
}

static Exact reduced(const Big *n, const Big *d)
{
    Large *pair_;
    if (!d->size) unknown("decoder denominator is zero");
    if (!n->size) return q_zero;
    if (n->size <= 2 && d->size <= 2) return fraction(small(n), small(d));
    pair_ = allocate(1, sizeof(Large));
    pair_->n = *n;
    pair_->d = *d;
    return (Exact){0, 0, pair_};
}

static int compare(const Big *x, const Big *y)
{
    unsigned i = x->size;
    if (i != y->size) return i > y->size ? 1 : -1;
    while (i) {
        --i;
        if (x->digit[i] != y->digit[i])
            return x->digit[i] > y->digit[i] ? 1 : -1;
    }
    return 0;
}

int positive(Exact x)
{
    return x.large || x.n != 0;
}

int equal_q(Exact x, Exact y)
{
    if (!x.large || !y.large) return x.large == y.large && x.n == y.n && x.d == y.d;
    return !compare(&x.large->n, &y.large->n) && !compare(&x.large->d, &y.large->d);
}

static void trim(Big *x)
{
    while (x->size && !x->digit[x->size-1]) --x->size;
}

static void extend_big(Big *x, uint32_t high)
{
    if (!high) return;
    if (x->size == LIMBS) too_big();
    x->digit[x->size++] = high;
}

static Big add(Big a, const Big *b)
{
    unsigned i;
    Nat carry = 0;
    for (i = 0; i < b->size || (carry && i < a.size); ++i) {
        Nat t = carry + (i < b->size ? b->digit[i] : 0);
        if (i < a.size) t += a.digit[i];
        else ++a.size;
        a.digit[i] = (uint32_t)t;
        carry = t >> 32;
    }
    extend_big(&a, (uint32_t)carry);
    return a;
}

/* One product plus one digit and carry fits exactly in 64 bits. */
static Big product_big(const Big *a, const Big *b)
{
    Big out = {0, {0}};
    unsigned i, j;
    if (!a->size || !b->size) return out;
    if (a->size + b->size > LIMBS + 1) too_big();
    out.size = a->size + b->size - 1;
    for (i = 0; i < a->size; ++i) {
        Nat carry = 0;
        for (j = 0; j < b->size; ++j) {
            Nat t = (Nat)a->digit[i] * b->digit[j] + carry + out.digit[i+j];
            out.digit[i+j] = (uint32_t)t;
            carry = t >> 32;
        }
        if (i + b->size == out.size) extend_big(&out, (uint32_t)carry);
        else out.digit[i+b->size] = (uint32_t)carry;
    }
    trim(&out);
    return out;
}

static void subtract(Big *x, const Big *y)
{
    unsigned i;
    Nat borrow = 0;
    for (i = 0; i < x->size; ++i) {
        Nat a = x->digit[i];
        Nat b = borrow + (i < y->size ? y->digit[i] : 0);
        x->digit[i] = (uint32_t)(a + ((Nat)1 << 32) - b);
        borrow = a < b;
    }
    if (borrow) unknown("decoder subtraction underflow");
    trim(x);
}

/* Compare a binary draw in [0,1) with a cumulative rational. Stop
   as soon as its prefix decides the comparison. A terminating boundary
   is on the right. Form 2*r-d as r-(d-r) to avoid a 1025th bit. */
int below_q(Exact boundary, const char *bits, unsigned available, unsigned *used)
{
    Large x = limbs(boundary);
    unsigned i = 0;
    int order = compare(&x.n, &x.d);
    if (order > 0) unknown("cumulative probability exceeds one");
    if (order == 0) return 1;
    while (x.n.size) {
        Big gap = x.d;
        int digit;
        if (i == available) return -1;
        charge();
        subtract(&gap, &x.n);
        digit = compare(&x.n, &gap) >= 0;
        if (++i > *used) *used = i;
        if (recording) {
            Big remainder = x.n;
            if (digit) subtract(&remainder, &gap);
            else remainder = add(x.n, &x.n);
            if (compare(&remainder, &x.d) >= 0) unknown("CDF remainder out of range");
            boundary_gate(&x.n, &x.d, (unsigned)digit, &remainder);
            event_word(EV_TAPE, (unsigned)(bits[i-1] - '0'));
            x.n = remainder;
        } else {
            if (bits[i-1] - '0' != digit) return digit;
            if (digit) subtract(&x.n, &gap);
            else x.n = add(x.n, &x.n);
            continue;
        }
        if (bits[i-1] - '0' != digit) return digit;
    }
    return 0;
}

static uint32_t div_digit(Big *x, uint32_t d)
{
    unsigned i = x->size;
    Nat rem = 0;
    if (!d) unknown("decoder zero divisor");
    while (i) {
        Nat t = (rem << 32) | x->digit[--i];
        x->digit[i] = (uint32_t)(t / d);
        rem = t % d;
    }
    trim(x);
    return (uint32_t)rem;
}

/* Binary division. Each new partial dividend is a prefix of a,
   hence fits even for a divisor with the top bit set. */
static Big quotient(Big a, const Big *b, Big *remainder)
{
    Big q = {0, {0}}, r = {0, {0}};
    unsigned bit = a.size * 32;
    if (!b->size) unknown("decoder zero divisor");
    if (b->size == 1) {
        *remainder = big(div_digit(&a, b->digit[0]));
        return a;
    }
    q.size = a.size;
    while (bit) {
        Nat carry;
        unsigned i;
        --bit;
        carry = (a.digit[bit / 32] >> (bit % 32)) & 1u;
        for (i = 0; i < r.size; ++i) {
            Nat t = (Nat)r.digit[i] * 2 + carry;
            r.digit[i] = (uint32_t)t;
            carry = t >> 32;
        }
        extend_big(&r, (uint32_t)carry);
        if (compare(&r, b) >= 0) {
            subtract(&r, b);
            q.digit[bit / 32] |= (uint32_t)1 << (bit % 32);
        }
    }
    trim(&q);
    *remainder = r;
    return q;
}

static void cancel(Big *a, Big *b)
{
    Big x = *a, y = *b, r;
    while (y.size) {
        if (x.size <= 2 && y.size <= 2) {
            x = big(gcd64(small(&x), small(&y)));
            break;
        }
        (void)quotient(x, &y, &r);
        x = y;
        y = r;
    }
    if (x.size == 1 && x.digit[0] == 1) return;
    *a = quotient(*a, &x, &r);
    if (r.size) unknown("decoder numerator division");
    *b = quotient(*b, &x, &r);
    if (r.size) unknown("decoder denominator division");
}

/* S6 Count stores reduced digits in base 10^9. */
static Big decimal_limbs(const Natural *x)
{
    Big a = {0, {0}}, base = big(1000000000);
    unsigned i = x->used;
    while (i) {
        Big digit = big(x->digits[--i]);
        a = product_big(&a, &base);
        a = add(a, &digit);
    }
    return a;
}

Exact from_count(const Count *v)
{
    Big n, d;
    if (!v->numerator.used) return q_zero;
    n = decimal_limbs(&v->numerator);
    d = decimal_limbs(&v->denominator);
    return reduced(&n, &d);
}

static Exact add_exact(Exact x, Exact y)
{
    Large a, b;
    Big l, r, n, d;
    if (!positive(x)) return y;
    if (!positive(y)) return x;
    if (!x.large && !y.large) {
        Nat g = gcd64(x.d, y.d), u = x.d / g, v = y.d / g;
        if (x.n <= UINT64_MAX / v && y.n <= UINT64_MAX / u && x.d <= UINT64_MAX / v) {
            Nat m = x.n * v, k = y.n * u;
            if (m <= UINT64_MAX - k) return fraction(m + k, x.d * v);
        }
    }
    a = limbs(x);
    b = limbs(y);
    l = a.d;
    r = b.d;
    cancel(&l, &r);
    d = product_big(&a.d, &r);
    n = product_big(&a.n, &r);
    r = product_big(&b.n, &l);
    n = add(n, &r);
    cancel(&n, &d);
    return reduced(&n, &d);
}

static Exact combine(Exact x, Exact y, int invert)
{
    Large a, b;
    Big n, d;
    if (invert && !positive(y)) unknown("missing positive normalizer");
    if (!positive(x) || !positive(y)) return q_zero;
    if (equal_q(y, q_one)) return x;
    if (!invert && equal_q(x, q_one)) return y;
    if (!x.large && !y.large) {
        Nat num = invert ? y.d : y.n, den = invert ? y.n : y.d;
        Nat g = gcd64(x.n, den), h = gcd64(x.d, num);
        Nat u = x.n / g, v = x.d / h;
        den /= g;
        num /= h;
        if (u <= UINT64_MAX / num && v <= UINT64_MAX / den)
            return (Exact){u * num, v * den, NULL};
    }
    a = limbs(x);
    b = limbs(y);
    if (invert) {
        Big tmp = b.n;
        b.n = b.d;
        b.d = tmp;
    }
    cancel(&a.n, &b.d);
    cancel(&a.d, &b.n);
    n = product_big(&a.n, &b.n);
    d = product_big(&a.d, &b.d);
    return reduced(&n, &d);
}

Exact plus_q(Exact x, Exact y)
{
    Exact z = add_exact(x, y);
    if (recording) rational_gate(1, x, y, z);
    return z;
}

Exact times_q(Exact x, Exact y)
{
    Exact z = combine(x, y, 0);
    if (recording) rational_gate(0, x, y, z);
    return z;
}

Exact over_q(Exact x, Exact y)
{
    Exact z = combine(x, y, 1);
    if (recording) rational_gate(0, z, y, x);
    return z;
}

/* Copy out only the probabilities. No scan temporaries may outlive
   the history that produced them. The array p is caller-owned. */
void keep_probabilities(size_t mark, Exact *p, unsigned count)
{
    Large saved[GG_TOKEN_COUNT];
    unsigned i;
    if (count > GG_TOKEN_COUNT) unknown("too many probabilities");
    for (i = 0; i < count; ++i)
        if (p[i].large) saved[i] = *p[i].large;
    release_since(mark);
    for (i = 0; i < count; ++i)
        if (p[i].large) p[i] = reduced(&saved[i].n, &saved[i].d);
}

static void print_big(FILE *stream, Big x)
{
    char digits[10 * LIMBS + 1];
    unsigned n = 0;
    do {
        digits[n++] = (char)('0' + div_digit(&x, 10));
    } while (x.size);
    while (n) fputc(digits[--n], stream);
}

void write_q(FILE *stream, Exact x)
{
    if (!x.large) fprintf(stream, "%" PRIu64 "/%" PRIu64, x.n, x.d);
    else {
        print_big(stream, x.large->n);
        fputc('/', stream);
        print_big(stream, x.large->d);
    }
}

void print_q(Exact x)
{
    write_q(stdout, x);
}

static void commit_big(Sha3 *trace, const Big *x)
{
    unsigned i;
    hash_word(trace, x->size);
    for (i = 0; i < x->size; ++i) hash_word(trace, x->digit[i]);
}

void commit_q(Sha3 *trace, Exact x)
{
    Large a = limbs(x);
    commit_big(trace, &a.n);
    commit_big(trace, &a.d);
}
