#ifndef ENGRAM_LAW_H
#define ENGRAM_LAW_H

#include "exact.h"

typedef struct { int legal; Exact mass; } Coefficient;
typedef enum { NO_COMPLETION, UNSUPPORTED, CERTIFIED } Verdict;

/* Breadth order. An edge stores its text probability, weighted
   observation and conditional choice. End belongs to the vertex. */
typedef struct {
    Exact incoming, choice, end_choice;
    Coefficient close, total, branch;
    Coefficient word;
    Exact emitted;
} Vertex;

typedef struct {
    unsigned letters, count;
    Vertex *v;
} Language;

typedef struct { Exact prior, normalizer; } Mixture;
Mixture mixture(Exact alpha, const Exact *votes, unsigned size);
Exact mixed(Mixture mix, Exact base, Exact votes);
Coefficient exclude(void);
Coefficient scale_e(Exact factor, Coefficient x);
Coefficient sum_e(Coefficient a, Coefficient b);
Verdict verdict(Coefficient total);
Language language(unsigned letters, unsigned count);
void condition(Language tree);
Box *decode_term(Context c, Expr *e, Box *want);

#endif
