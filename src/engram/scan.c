#include "similarity.h"
#include <stdio.h>
#include <string.h>

/* Each factor is below 2^31. Four little-endian limbs suffice.
   The maximum limb times a factor plus the carry is below 2^63. */
typedef struct { uint32_t limb[4]; } Product;

static Product cross(GramTriple x, GramTriple y)
{
    uint32_t m = (uint32_t)(x.dot < 0 ? -x.dot : x.dot);
    uint32_t factors[4] = {m, m, y.left, y.right};
    Product p = {{1, 0, 0, 0}};
    unsigned i, j;
    for (i = 0; i < 4; ++i) {
        uint64_t carry = 0;
        for (j = 0; j < 4; ++j) {
            uint64_t value_ = (uint64_t)p.limb[j] * factors[i] + carry;
            p.limb[j] = (uint32_t)value_;
            carry = value_ >> 32;
        }
        if (carry) unknown("Gram comparison exceeds four limbs");
    }
    return p;
}

/* Positive means x is the better neighbor. Keep equality independent
   of traversal order, source, project and token identity. */
static int compare(GramTriple x, GramTriple y)
{
    int sx = (x.dot > 0) - (x.dot < 0), sy = (y.dot > 0) - (y.dot < 0);
    Product a, b;
    int i;
    if (sx != sy) return sx - sy;
    if (!sx) return 0;
    a = cross(x, y);
    b = cross(y, x);
    for (i = 3; i >= 0; --i)
        if (a.limb[i] != b.limb[i])
            return a.limb[i] > b.limb[i] ? sx : -sx;
    return 0;
}

static void order(Neighbor *rows, Neighbor *tmp, unsigned n)
{
    unsigned mid = n / 2, i = 0, j = mid, k;
    if (n < 2) return;
    order(rows, tmp, mid);
    order(rows + mid, tmp + mid, n - mid);
    for (k = 0; k < n; ++k) {
        if (j == n || (i < mid && compare(rows[i].gram, rows[j].gram) >= 0))
            tmp[k] = rows[i++];
        else
            tmp[k] = rows[j++];
    }
    memcpy(rows, tmp, n * sizeof(Neighbor));
}

/* A scan can have many relatively prime denominators. Accumulate
   sum(m^2/b) per action. Divide by the common query norm a once.
   Only products and divisions by a single bounded word are needed. */
#define RADIX 1000000000u

static Natural natural(unsigned rows, unsigned first)
{
    Natural x;
    if (rows > MEMORY_LIMIT) unknown("count extent");
    x.capacity = 2 * rows + 5;
    x.digits = allocate(x.capacity, sizeof(uint32_t));
    x.digits[0] = first;
    x.used = 1;
    return x;
}

static void more_digits(Natural *x, uint64_t carry)
{
    while (carry) {
        if (x->used == x->capacity) unknown("count storage bound");
        x->digits[x->used++] = (uint32_t)(carry % RADIX);
        carry /= RADIX;
    }
}

static void multiply_word(Natural *x, uint32_t factor)
{
    uint64_t carry = 0;
    unsigned i;
    for (i = 0; i < x->used; ++i) {
        carry += (uint64_t)x->digits[i] * factor;
        x->digits[i] = (uint32_t)(carry % RADIX);
        carry /= RADIX;
    }
    more_digits(x, carry);
}

static void add_product(Natural *x, const Natural *y, uint32_t factor)
{
    uint64_t carry = 0;
    unsigned i;
    if (!factor) return;
    if (x->capacity < y->used) unknown("count storage bound");
    for (i = 0; i < x->used || i < y->used; ++i) {
        if (i < x->used) carry += x->digits[i];
        if (i < y->used) carry += (uint64_t)y->digits[i] * factor;
        x->digits[i] = (uint32_t)(carry % RADIX);
        carry /= RADIX;
    }
    x->used = i;
    more_digits(x, carry);
}

static uint32_t gcd32(uint32_t a, uint32_t b)
{
    while (b) {
        uint32_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

static uint32_t common(const Natural *x, uint32_t divisor)
{
    unsigned i = x->used;
    uint64_t r = 0;
    if (!divisor) unknown("zero count divisor");
    while (i) r = (r * RADIX + x->digits[--i]) % divisor;
    return gcd32((uint32_t)r, divisor);
}

static void divide_exact(Natural *x, uint32_t divisor)
{
    unsigned i = x->used;
    uint64_t r = 0;
    if (!divisor) unknown("zero count divisor");
    if (divisor == 1) return;
    while (i) {
        r = r * RADIX + x->digits[--i];
        x->digits[i] = (uint32_t)(r / divisor);
        r %= divisor;
    }
    if (r) unknown("count reduction left a remainder");
    while (x->used > 1 && !x->digits[x->used - 1]) --x->used;
}

static void vote(Count *q, GramTriple g)
{
    uint64_t m, square;
    uint32_t b = g.right, whole, rem, div, shared;
    Natural *num = &q->numerator, *den = &q->denominator;
    if (g.dot <= 0) return;
    m = (uint64_t)g.dot;
    square = m * m;
    if (square > (uint64_t)g.left * b) unknown("inconsistent Gram bounds");
    whole = (uint32_t)(square / b);
    rem = (uint32_t)(square % b);
    add_product(num, den, whole);
    if (!rem) return;
    div = gcd32(rem, b);
    rem /= div;
    b /= div;
    /* N/D + rem/b has denominator (D/shared)*b. Both fractions
       are reduced, so only a factor of shared can cancel. */
    shared = common(den, b);
    multiply_word(num, b / shared);
    divide_exact(den, shared);
    add_product(num, den, rem);
    div = common(num, shared);
    divide_exact(num, div);
    multiply_word(den, b / div);
}

static unsigned bucket(Action action, unsigned vocabulary)
{
    if (action.end > 1 || (action.end ? action.token != 0 : action.token >= vocabulary))
        unknown("unchecked action in memory");
    return action.end ? vocabulary : action.token;
}

Scan lookup_exact(const IntegerKey *key, unsigned ring, Nat k,
                  Neighbor *eligible, unsigned size, unsigned vocabulary)
{
    Scan scan = {0, NULL};
    unsigned *sizes;
    unsigned i;
    if (!vocabulary || vocabulary > 264 || size > MEMORY_LIMIT)
        fail("BOUND_MEMORY", "unsupported number of actions or rows");
    scan.votes = allocate(vocabulary + 1, sizeof(Count));
    if (!key || !k || !size) return scan;
    for (i = 0; i < size; ++i) {
        charge();
        eligible[i].gram = ring_gram(key, eligible[i].key, ring);
    }
    order(eligible, allocate(size, sizeof(Neighbor)), size);
    scan.selected = k < size ? (unsigned)k : size;
    while (scan.selected < size &&
           !compare(eligible[scan.selected-1].gram, eligible[scan.selected].gram))
        ++scan.selected;
    sizes = allocate(vocabulary + 1, sizeof(unsigned));
    for (i = 0; i < scan.selected; ++i)
        ++sizes[bucket(eligible[i].action, vocabulary)];
    for (i = 0; i <= vocabulary; ++i) {
        if (!sizes[i]) continue;
        scan.votes[i].numerator = natural(sizes[i], 0);
        scan.votes[i].denominator = natural(sizes[i], 1);
    }
    for (i = 0; i < scan.selected; ++i)
        vote(&scan.votes[bucket(eligible[i].action, vocabulary)], eligible[i].gram);
    for (i = 0; i <= vocabulary; ++i) {
        Count *q = &scan.votes[i];
        if (sizes[i]) {
            uint32_t div = common(&q->numerator, key->norm);
            divide_exact(&q->numerator, div);
            multiply_word(&q->denominator, key->norm / div);
        }
    }
    return scan;
}

static Nat narrow(const Natural *x)
{
    Nat n = 0;
    unsigned i = x->used;
    while (i) {
        uint32_t digit = x->digits[--i];
        if (n > (UINT64_MAX - digit) / RADIX)
            fail("BOUND_VOTE", "exact count exceeds the guest Q limb");
        n = n * RADIX + digit;
    }
    return n;
}

Value *guest_count(const Count *q)
{
    Nat n = narrow(&q->numerator);
    Nat d = q->denominator.used ? narrow(&q->denominator) : 1;
    return compute(RAT, number(n), number(d), NULL);
}

static void print_natural(const Natural *x)
{
    unsigned i = x->used;
    printf("%u", (unsigned)x->digits[--i]);
    while (i) printf("%09u", (unsigned)x->digits[--i]);
}

void print_count(const Count *q)
{
    if (!q->denominator.used) {
        fputs("0/1", stdout);
    } else {
        print_natural(&q->numerator);
        putchar('/');
        print_natural(&q->denominator);
    }
}
