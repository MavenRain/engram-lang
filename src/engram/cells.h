#ifndef ENGRAM_CELLS_H
#define ENGRAM_CELLS_H
#include "check.h"

/* Entries are ranks in certified enumerations. No rank is a guest Nat. */
struct Algebra {
    int letters, size, unit;
    int *gen;
    int *product;
};

struct History {
    Value *coefficients;
    Algebra *both;
    int states;
    int *right;
    int *act;
    Value **output;
};

int is_model(Kind k);
int is_class(Kind k);
int model_count(Type *t);
Value *model_member(Type *t, int i);
int same_model(Algebra *a, Algebra *b);
Algebra *algebra(int letters, int size);
Algebra *monoid(Type *t);
int product(Algebra *p, int x, int y);
void check_product(Algebra *p, int bag);
Type *fixed(Box *x);
int rank_of(Type *t, Value *v);
Box *substitution(Context c, Expr *e, Box *want);

int series_size(Type *s);
Box *series_type(Context c, Expr *e);
Box *series_term(Context c, Expr *e, Box *want);
Box *history_type(Kind k, Box *s);
Box *history_term(Context c, Expr *e);
Box *observe_state(Box *x);

#endif
