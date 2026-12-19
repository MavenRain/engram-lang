#ifndef ENGRAM_SIMILARITY_H
#define ENGRAM_SIMILARITY_H

#include "kernel.h"

#define KEY_WIDTH 32u
#define KEY_LIMIT 8191
#define GRAM_LIMIT (KEY_WIDTH * KEY_LIMIT * KEY_LIMIT)
#define RING_LIMIT 64u
#define MEMORY_LIMIT 4096u

typedef struct {
    unsigned dimension;
    int32_t part[KEY_WIDTH];
    uint32_t norm;
} IntegerKey;

typedef struct {
    int64_t dot;
    uint32_t left, right;
} GramTriple;

typedef struct { uint64_t numerator, denominator; } Weight;
typedef struct { unsigned degree; int sign; } Monomial;

int round_component(double x, unsigned scale, int32_t *out);
uint32_t squared_norm(const IntegerKey *key);
void check_ring(unsigned dimension, Nat n);
Monomial times_star(unsigned i, unsigned j, unsigned n);
GramTriple ring_gram(const IntegerKey *x, const IntegerKey *y, unsigned n);
GramTriple direct_gram(const IntegerKey *x, const IntegerKey *y);
Weight kernel_weight(GramTriple g);

/* An action is tagged even when the token is zero. */
typedef struct { unsigned end, token; } Action;
typedef struct {
    const IntegerKey *key;
    Action action;
    unsigned origin;
    GramTriple gram;
} Neighbor;

typedef struct {
    unsigned used, capacity;
    uint32_t *digits;
} Natural;

typedef struct { Natural numerator, denominator; } Count;
typedef struct { unsigned selected; Count *votes; } Scan;

Scan lookup_exact(const IntegerKey *key, unsigned ring, Nat k,
                  Neighbor *eligible, unsigned size, unsigned vocabulary);
Value *guest_count(const Count *q);
void print_count(const Count *q);
void read_guest_key(Value *v, IntegerKey *key);
Box *metric_type(Context c, Expr *e);
Box *metric_term(Context c, Expr *e, Box *want);
Box *example_type(Context c, Expr *e);
Box *example_term(Context c, Expr *e, Box *want);
unsigned fixed_extent(Context c, Expr *e, unsigned limit, const char *code);
Type *key_space(unsigned dimension);

#endif
