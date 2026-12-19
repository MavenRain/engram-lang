#ifndef ENGRAM_CHECK_H
#define ENGRAM_CHECK_H
#include "kernel.h"

#define ARG(n) (e->args[n])
#define ROOT(b) ((b)->p[0].type)
#define KIND(b) (ROOT(b)->kind)

const char *head(Expr *e);
void arity(Expr *e, int n);
void outer(Box *b, Kind k);
Context extend(Context c, Token *name, Binding k, Box *b, Nat mask);
Env *lookup(Context c, const char *name);
Box *resolve(Context c, Expr *e, int code);
Nat dimension(Context c, Expr *e);
Context with_dimension(Context c, Expr *line);
Nat axis(int width);
Box *family(Context c, Expr *line);
Box *maps(Context c, Expr *e);
Box *cubical(Context c, Expr *e, Box *want);
Box *formation(Context c, Expr *e);
Box *directed(Context c, Expr *e, Box *want);
Box *eliminate(Context c, Expr *e, Box *want);
Box *relabel(Box *b, Box *t);
Box *function_body(Context c, Expr *e, Box *want);
Box *numeric(Context c, Expr *e, Box *want);
Box *cell_type(Context c, Expr *e);
Box *cell_term(Context c, Expr *e, Box *want);
Box *cell_fold(Context c, Expr *e, Box *want, Box *word);

#endif
