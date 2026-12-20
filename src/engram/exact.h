#ifndef ENGRAM_EXACT_H
#define ENGRAM_EXACT_H

#include "similarity.h"
#include "sha3.h"
#include <stdio.h>

/* A reduced nonnegative number. The large representation is immutable
   and used only when a reduced limb does not fit a Nat. */
typedef struct Large Large;
typedef struct { Nat n, d; const Large *large; } Exact;

extern const Exact q_zero, q_one;

Exact fraction(Nat n, Nat d);
Exact from_count(const Count *v);
int positive(Exact x);
int equal_q(Exact x, Exact y);
Exact plus_q(Exact x, Exact y);
Exact times_q(Exact x, Exact y);
Exact over_q(Exact x, Exact positive_divisor);
void keep_probabilities(size_t mark, Exact *p, unsigned count);
int below_q(Exact boundary, const char *bits, unsigned available, unsigned *used);
void write_q(FILE *stream, Exact x);
void print_q(Exact x);
void commit_q(Sha3 *trace, Exact x);

#endif
