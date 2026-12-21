#include "cells.h"
#include "similarity.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static int deeper(int x, int y)
{
    int n = x > y ? x : y;
    if (n >= VALUE_DEPTH)
        unknown("normalized expression is too deep");
    return n + 1;
}

Type *type(Kind k, Type *a, Type *b)
{
    Type *t = allocate(1, sizeof(Type));
    t->kind = k;
    t->a = a;
    t->b = b;
    t->path_result = k == PATH || k == TYPE_PATH ||
                     (k == PI && (!b || b->path_result));
    t->depth = deeper(a ? a->depth : 0, b ? b->depth : 0);
    return t;
}

static Type *atoms[DIRECTED + 1];
static Value *small[256];

void reset_values(void)
{
    memset(atoms, 0, sizeof atoms);
    memset(small, 0, sizeof small);
}

Type *scalar(Kind k)
{
    if (!atoms[k])
        atoms[k] = type(k, NULL, NULL);
    return atoms[k];
}

Type *fin(Nat bound)
{
    Type *t = type(FIN, NULL, NULL);
    t->limit = bound;
    return t;
}

const char *label(Type *t)
{
    static const char *const names[] = {
        "Nat", "Fin", "Bool", "Unit", "Empty", "Q", "E", "Prod", "Sum",
        "Pi", "Sigma", "Trunc", "PathP", "Path (Type 0)", "Equiv",
        "FreeMon", "Bag", "W", "Series", "State", "W (Series)",
        "Key", "Gram", "Memory", "Type 0", "Exec"
    };
    return names[t->kind];
}

Value *value(Form k, Value *x, Value *y, Value *z)
{
    Value *v = allocate(1, sizeof(Value));
    v->form = k;
    v->x = x;
    v->y = y;
    v->z = z;
    v->depth = deeper(x ? x->depth : 0, y ? y->depth : 0);
    if (z && v->depth <= z->depth)
        v->depth = deeper(z->depth, 0);
    return v;
}

Value *number(Nat n)
{
    Value *v;
    if (n < 256 && small[n])
        return small[n];
    v = value(NUMBER_VALUE, NULL, NULL, NULL);
    v->lo = v->hi = n;
    if (n < 256)
        small[n] = v;
    return v;
}

Value *pair(Value *x, Value *y)
{
    return value(PAIR, x, y, NULL);
}

Value *table(int count)
{
    Value *v = value(TABLE, NULL, NULL, NULL);
    if (count < 0 || count > ROWS)
        unknown("invalid observation table width");
    v->count = count;
    v->row = allocate((size_t)count, sizeof(Value *));
    return v;
}

void set_row(Value *tab, int index, Value *entry)
{
    if (index < 0 || index >= tab->count || tab->row[index])
        unknown("inconsistent table permutation");
    tab->row[index] = entry;
    if (tab->depth <= entry->depth)
        tab->depth = deeper(entry->depth, 0);
}

void set_fiber(Type *t, int i, Type *b)
{
    if (!t->rows || i < 0 || i >= cardinal(t->a) || t->rows[i])
        unknown("inconsistent index in a family");
    t->rows[i] = b;
    if (!b->path_result) t->path_result = 0;
    if (t->depth <= b->depth)
        t->depth = deeper(b->depth, 0);
}

static Value *variable(Nat lo, Nat hi)
{
    Value *v = value(VARIABLE, NULL, NULL, NULL);
    v->lo = lo;
    v->hi = hi;
    return v;
}

Value *symbol(Type *t)
{
    if (t->kind == NAT)
        return variable(0, UINT64_MAX);
    if (t->kind == FIN && t->limit)
        return variable(0, t->limit - 1);
    if (t->kind == BOOL)
        return variable(0, 1);
    if (t->kind == RATIONAL)
        return value(FRACTION, variable(0, UINT64_MAX), variable(1, UINT64_MAX), NULL);
    if (t->kind == COEFF)
        return pair(symbol(scalar(BOOL)), symbol(scalar(RATIONAL)));
    if (t->kind == KEY) {
        int i;
        Value *v = table((int)t->limit);
        for (i = 0; i < v->count; ++i)
            set_row(v, i, variable(0, 2u * KEY_LIMIT));
        return v;
    }
    if (t->kind == SERIES) {
        int i;
        Value *v = table(series_size(t));
        for (i = 0; i < v->count; ++i)
            set_row(v, i, symbol(scalar(COEFF)));
        return v;
    }
    if (t->kind == PROD)
        return pair(symbol(t->a), symbol(t->b));
    if (t->kind == UNIT)
        return number(0);
    fail("BOUND_DOMAIN", "need at most %d observable inputs for %s", ROWS, label(t));
    return NULL;
}

int number_known(Value *v)
{
    return v && v->form == NUMBER_VALUE;
}

int constant(Value *v)
{
    int i;
    charge();
    if (!v)
        return 1;
    if (v->form == VARIABLE || v->form == OP)
        return 0;
    for (i = 0; i < v->count; ++i)
        if (!constant(v->row[i]))
            return 0;
    return constant(v->x) && constant(v->y) && constant(v->z);
}

static Nat checked_add(Nat x, Nat y)
{
    if (x > UINT64_MAX - y)
        fail("ARITH_ADD", "upper bound %" PRIu64 " + %" PRIu64 " exceeds Nat", x, y);
    return x + y;
}

static Nat checked_mul(Nat x, Nat y)
{
    if (y && x > UINT64_MAX / y)
        fail("ARITH_MUL", "upper bound %" PRIu64 " * %" PRIu64 " exceeds Nat", x, y);
    return x * y;
}

static Nat sub(Nat x, Nat y)
{
    return x >= y ? x - y : 0;
}

static Nat gcd(Nat a, Nat b)
{
    while (b) {
        Nat r = a % b;
        a = b;
        b = r;
    }
    return a;
}

static Value *residual(Operation op, Value *x, Value *y, Value *z, Nat lo, Nat hi)
{
    Value *v;
    if (lo == hi)
        return number(lo);
    v = value(OP, x, y, z);
    v->op = op;
    v->lo = lo;
    v->hi = hi;
    return v;
}

static Value *rational(Value *x, Value *y)
{
    Nat d;
    if (!y->lo)
        fail("DENOMINATOR", "a denominator can be zero");
    if (!x->hi)
        return value(FRACTION, number(0), number(1), NULL);
    if (number_known(x) && number_known(y)) {
        d = gcd(x->lo, y->lo);
        return value(FRACTION, number(x->lo / d), number(y->lo / d), NULL);
    }
    return value(FRACTION, x, y, NULL);
}

/* For an open rational the unreduced pair is a conservative bound.
   Substitution recomputes normalization before exposing the result. */
static Value *weight(Operation op, Value *x, Value *y)
{
    Value *den = compute(MUL, x->y, y->y, NULL);
    Value *num;
    if (op == TIMES)
        num = compute(MUL, x->x, y->x, NULL);
    else
        num = compute(ADD, compute(MUL, x->x, y->y, NULL),
                      compute(MUL, y->x, x->y, NULL), NULL);
    return rational(num, den);
}

static Value *select_value(Value *test, Value *yes, Value *no)
{
    Nat lo, hi;
    if (number_known(test))
        return test->lo ? yes : no;
    if (yes == no)
        return yes;
    if ((yes->form == PAIR || yes->form == FRACTION) && yes->form == no->form) {
        Value *a = select_value(test, yes->x, no->x);
        Value *b = select_value(test, yes->y, no->y);
        if (yes->form == FRACTION)
            return rational(a, b);
        return pair(a, b);
    }
    if ((yes->form != NUMBER_VALUE && yes->form != VARIABLE && yes->form != OP) ||
        (no->form != NUMBER_VALUE && no->form != VARIABLE && no->form != OP))
        fail("BOUND_DOMAIN", "symbolic choice needs scalar observations");
    lo = yes->lo < no->lo ? yes->lo : no->lo;
    hi = yes->hi > no->hi ? yes->hi : no->hi;
    return residual(SELECT, test, yes, no, lo, hi);
}

Value *compute(Operation op, Value *x, Value *y, Value *z)
{
    charge();
    switch (op) {
    case ADD:
        if (!x->hi) return y;
        if (!y->hi) return x;
        return residual(op, x, y, NULL, checked_add(x->lo, y->lo), checked_add(x->hi, y->hi));
    case MUL:
        if (x->lo == 1 && x->hi == 1) return y;
        if (y->lo == 1 && y->hi == 1) return x;
        return residual(op, x, y, NULL, checked_mul(x->lo, y->lo), checked_mul(x->hi, y->hi));
    case SUB:
        if (!y->hi) return x;
        if (x == y) return number(0);
        return residual(op, x, y, NULL, sub(x->lo, y->hi), sub(x->hi, y->lo));
    case EQUALS:
        if (x == y || (x->lo == x->hi && x->lo == y->lo && y->lo == y->hi))
            return number(1);
        if (x->hi < y->lo || y->hi < x->lo)
            return number(0);
        return residual(op, x, y, NULL, 0, 1);
    case LE:
        if (x == y || x->hi <= y->lo) return number(1);
        if (x->lo > y->hi) return number(0);
        return residual(op, x, y, NULL, 0, 1);
    case SELECT:
        return select_value(x, y, z);
    case RAT:
        return rational(x, y);
    case GATE:
        return pair(x, rational(x, number(1)));
    case SCORE:
        return pair(number(1), x);
    case PLUS:
        return pair(select_value(x->x, number(1), y->x), weight(op, x->y, y->y));
    case TIMES:
        return pair(select_value(x->x, y->x, number(0)), weight(op, x->y, y->y));
    case OK:
        return x->x;
    case MASS:
        return x->y;
    }
    unknown("unclassified operation");
    return NULL;
}

static Value *substitute(Value *v, Value *var, Value *x)
{
    int i;
    Value *a, *b, *c, *tab;
    charge();
    if (!v || v->form == NUMBER_VALUE)
        return v;
    if (var->form == TABLE) {
        if (x->form != TABLE || x->count != var->count)
            unknown("inconsistent series substitution");
        for (i = 0; i < var->count; ++i)
            v = substitute(v, var->row[i], x->row[i]);
        return v;
    }
    if (var->form == PAIR || var->form == FRACTION) {
        if (x->form != var->form)
            unknown("invalid scalar substitution");
        return substitute(substitute(v, var->x, x->x), var->y, x->y);
    }
    if (v == var)
        return x;
    if (v->form == VARIABLE || v->form == ISO || v->form == PRESENTATION)
        return v;
    if (v->form == TABLE) {
        tab = table(v->count);
        for (i = 0; i < v->count; ++i)
            set_row(tab, i, substitute(v->row[i], var, x));
        return tab;
    }
    if (v->form == ABSTRACT) {
        Value *fresh = symbol(v->domain);
        b = substitute(v->y, v->x, fresh);
        return abstract_value(v->domain, fresh, substitute(b, var, x));
    }
    a = substitute(v->x, var, x);
    b = substitute(v->y, var, x);
    c = substitute(v->z, var, x);
    if (v->form == OP)
        return compute(v->op, a, b, c);
    if (v->form == FRACTION)
        return rational(a, b);
    return value(v->form, a, b, c);
}

Value *abstract_value(Type *domain, Value *var, Value *body)
{
    Value *v = value(ABSTRACT, var, body, NULL);
    v->domain = domain;
    return v;
}

Value *apply(Type *pi, Value *f, Value *x)
{
    int i;
    charge();
    if (f->form == ABSTRACT)
        return substitute(f->y, f->x, x);
    if (f->form != TABLE)
        unknown("non-functional observation");
    i = position(pi->a, x);
    if (i < 0 || i >= f->count || !f->row[i])
        unknown("incomplete observation");
    return f->row[i];
}

/* Conversion can be conservative. The empty eliminator needs positive
   evidence of a difference, such as a separating function argument. */
static int apart(Type *t, Value *x, Value *y)
{
    int i, n;
    charge();
    if (x == y) return 0;
    if (t->kind == BOOL || t->kind == NAT || t->kind == FIN || is_class(t->kind))
        return x->hi < y->lo || y->hi < x->lo;
    if (is_model(t->kind))
        return !same_model(x->algebra, y->algebra);
    if (t->kind == SERIES) {
        for (i = 0; i < x->count; ++i)
            if (apart(scalar(COEFF), x->row[i], y->row[i])) return 1;
        return 0;
    }
    if (t->kind == RATIONAL)
        return constant(x) && constant(y) && !same_value(t, x, y);
    if (t->kind == COEFF)
        return apart(scalar(BOOL), x->x, y->x) ||
               apart(scalar(RATIONAL), x->y, y->y);
    if (t->kind == SUM)
        return x->form != y->form ||
               apart(x->form == LEFT ? t->a : t->b, x->x, y->x);
    if (t->kind == PROD || t->kind == DEP_PAIR) {
        if (apart(t->a, x->x, y->x)) return 1;
        return same_value(t->a, x->x, y->x) &&
               apart(fiber(t, x->x), x->y, y->y);
    }
    if (t->kind == PI || t->kind == EQUIV || t->kind == TYPE_PATH) {
        n = cardinal(t->a);
        for (i = 0; i < n; ++i) {
            Value *arg = member(t->a, i);
            if (t->kind == PI) {
                if (apart(fiber(t, arg), apply(t, x, arg), apply(t, y, arg))) return 1;
            } else if (apart(t->b, move(x->map, arg), move(y->map, arg))) {
                return 1;
            }
        }
    }
    return 0;
}

/* A negative count means the bounded enumerator cannot cover the domain.
   It never means that the domain is empty. */
int cardinal(Type *t)
{
    int a, b, i, count;
    charge();
    switch (t->kind) {
    case BOOL: return 2;
    case UNIT: return 1;
    case EMPTY: return 0;
    case FIN: return t->limit <= ROWS ? (int)t->limit : -1;
    case WORD_MODEL:
    case BAG_MODEL:
        return model_count(t);
    case CELL:
    case CONTEXTS:
    case SUFFIX:
        return (int)t->limit;
    case SUM:
    case PROD:
        a = cardinal(t->a);
        b = cardinal(t->b);
        if (t->kind == PROD && (!a || !b)) return 0;
        if (a < 0 || b < 0) return -1;
        count = t->kind == SUM ? a + b : a * b;
        return count <= ROWS ? count : -1;
    case DEP_PAIR:
        a = cardinal(t->a);
        if (a < 0) return -1;
        count = 0;
        for (i = 0; i < a; ++i) {
            b = cardinal(t->rows ? t->rows[i] : t->b);
            if (b < 0 || count + b > ROWS) return -1;
            count += b;
        }
        return count;
    case TRUNC:
        a = cardinal(t->a);
        return a < 0 ? -1 : a != 0;
    case PATH: {
        Value *x = move(t->across, t->left);
        if (same_value(t->b, x, t->right)) return 1;
        return apart(t->b, x, t->right) ? 0 : -1;
    }
    case PI:
        a = cardinal(t->a);
        if (a < 0) return -1;
        count = 1;
        for (i = 0; i < a; ++i) {
            b = cardinal(t->rows ? t->rows[i] : t->b);
            if (b < 0 || count * b > ROWS) return -1;
            count *= b;
        }
        return count;
    case TYPE_PATH:
    case EQUIV:
        a = cardinal(t->a);
        b = cardinal(t->b);
        if (a < 0 || b < 0) return -1;
        if (a != b) return 0;
        count = 1;
        for (i = 2; i <= a; ++i) {
            if (count * i > ROWS) return -1;
            count *= i;
        }
        return count;
    case NAT:
    case RATIONAL:
    case COEFF:
    case SERIES:
    case KEY:
    case GRAM:
    case MEMORY:
    case UNIVERSE:
    case DIRECTED:
        return -1;
    }
    return -1;
}

/* Mixed radix for maps, without replacement for equivalences.
   Every new permutation is checked by the ordinary inverse rule. */
static Value *permutation(Type *t, int i)
{
    int a = cardinal(t->a), j, k, order[ROWS];
    Value *f = table(a), *g = table(a);
    for (j = 0; j < a; ++j) order[j] = j;
    for (j = 0; j < a; ++j) {
        k = j + i % (a - j);
        i /= a - j;
        set_row(f, j, member(t->b, order[k]));
        set_row(g, order[k], member(t->a, j));
        order[k] = order[j];
    }
    return iso(bijection(t->a, t->b, f, g));
}

Value *member(Type *t, int i)
{
    int a, b, j;
    charge();
    if (i < 0 || i >= cardinal(t))
        unknown("outside enumerated observation range");
    if (is_model(t->kind))
        return model_member(t, i);
    if (t->kind == SUM) {
        a = cardinal(t->a);
        return i < a ? value(LEFT, member(t->a, i), NULL, NULL)
                     : value(RIGHT, member(t->b, i - a), NULL, NULL);
    }
    if (t->kind == PROD) {
        b = cardinal(t->b);
        if (b <= 0) unknown("empty product index");
        return pair(member(t->a, i / b), member(t->b, i % b));
    }
    if (t->kind == DEP_PAIR) {
        a = cardinal(t->a);
        for (j = 0; j < a; ++j) {
            Type *cod = t->rows ? t->rows[j] : t->b;
            b = cardinal(cod);
            if (i < b)
                return pair(member(t->a, j), member(cod, i));
            i -= b;
        }
        unknown("outside dependent pair range");
    }
    if (t->kind == TRUNC)
        return value(PROOF, member(t->a, 0), NULL, NULL);
    if (t->kind == PI) {
        Value *v;
        a = cardinal(t->a);
        v = table(a);
        for (j = 0; j < a; ++j) {
            Type *cod = t->rows ? t->rows[j] : t->b;
            b = cardinal(cod);
            if (b <= 0) unknown("empty function fiber");
            set_row(v, j, member(cod, i % b));
            i /= b;
        }
        return v;
    }
    if (t->kind == TYPE_PATH || t->kind == EQUIV)
        return permutation(t, i);
    if (t->kind == PATH)
        return value(PROOF, NULL, NULL, NULL);
    return number((Nat)i);
}

int position(Type *t, Value *v)
{
    int i, n = cardinal(t);
    if (n < 0) unknown("missing finite enumeration");
    if (t->kind == BOOL || t->kind == UNIT || t->kind == FIN || is_class(t->kind)) {
        if (number_known(v) && v->lo < (Nat)n)
            return (int)v->lo;
    } else {
        for (i = 0; i < n; ++i)
            if (same_value(t, member(t, i), v))
                return i;
    }
    fail("INDEX_RANGE", "cannot certify index in %s of size %d", label(t), n);
    return -1;
}

/* Symbolic dependence is kept on endpoints of discrete path families.
   Higher dependent observations use the checked table representation.
   A class type holds a closed value. cell_type and history_type get a
   closed value or refuse. A class value that is not closed would need
   the substitution, so it is refused here. */
static Type *replace_var(Type *t, Value *var, Value *x)
{
    Type *a, *b, *r;
    charge();
    if (!t->a)
        return t;
    /* Open keys have fixed coordinates. Freshen a nested key binder
       before instantiating the outer one. The recursive calls still
       require discrete ends and reject varying class assumptions. */
    if (t->var && t->kind == PI && t->a->kind == KEY && !t->rows && !t->across) {
        Value *fresh = symbol(t->a);
        b = replace_var(t->b, t->var, fresh);
        r = type(PI, t->a, replace_var(b, var, x));
        r->var = fresh;
        return r;
    }
    if (t->var || t->rows || t->across)
        fail("BOUND_DOMAIN", "dependent substitution needs a finite table");
    if (is_class(t->kind) && !constant(t->left))
        fail("BOUND_DOMAIN", "varying cell assumptions need an enumerated domain");
    a = replace_var(t->a, var, x);
    b = t->b ? replace_var(t->b, var, x) : NULL;
    if (t->kind != PATH && t->a == a && t->b == b)
        return t;
    if (is_model(t->kind) || is_class(t->kind) || t->kind == SERIES)
        fail("BOUND_DOMAIN", "varying cell assumptions need an enumerated domain");
    r = type(t->kind, a, b);
    if (t->kind == PATH) {
        r->left = substitute(t->left, var, x);
        r->right = substitute(t->right, var, x);
    }
    return r;
}

Type *fiber(Type *t, Value *x)
{
    if (t->rows)
        return t->rows[position(t->a, x)];
    if (t->var)
        return replace_var(t->b, t->var, x);
    return t->b;
}

static int same_nf(Value *x, Value *y)
{
    charge();
    if (x == y) return 1;
    if (!x || !y || x->form != y->form) return 0;
    if (x->form == NUMBER_VALUE) return x->lo == y->lo;
    if (x->form == OP && x->op != y->op) return 0;
    if (x->form != PAIR && x->form != FRACTION && x->form != OP) return 0;
    return same_nf(x->x, y->x) && same_nf(x->y, y->y) && same_nf(x->z, y->z);
}

int same_type(Type *a, Type *b)
{
    int i, n;
    Value *x;
    charge();
    if (a == b) return 1;
    if (!a || !b || a->kind != b->kind || a->limit != b->limit)
        return 0;
    if (!same_type(a->a, b->a)) return 0;
    if (a->kind == PI || a->kind == DEP_PAIR) {
        if (!a->rows && !b->rows && !a->var && !b->var)
            return same_type(a->b, b->b);
        n = cardinal(a->a);
        if (n < 0) {
            x = symbol(a->a);
            return same_type(fiber(a, x), fiber(b, x));
        }
        for (i = 0; i < n; ++i) {
            x = member(a->a, i);
            if (!same_type(fiber(a, x), fiber(b, x))) return 0;
        }
        return 1;
    }
    if (!same_type(a->b, b->b)) return 0;
    if (is_class(a->kind))
        return same_value(a->a, a->left, b->left);
    if (a->kind == PATH)
        return same_map(a->a, a->across, b->across) &&
               same_value(a->a, a->left, b->left) &&
               same_value(a->b, a->right, b->right);
    if (a->kind == DIRECTED)
        return same_nf(a->left, b->left) && same_nf(a->right, b->right);
    return 1;
}

int same_value(Type *t, Value *x, Value *y)
{
    int i, n;
    Value *arg;
    charge();
    if (x == y) return 1;
    if (!x || !y) return 0;
    if (t->kind == TRUNC || t->kind == PATH || t->kind == UNIT)
        return 1;
    if (is_model(t->kind))
        return same_model(x->algebra, y->algebra);
    if (t->kind == SERIES || t->kind == KEY || t->kind == MEMORY) {
        Type *element = t->kind == SERIES ? scalar(COEFF) :
                        t->kind == KEY ? scalar(NAT) : t->a;
        if (x->count != y->count) return 0;
        for (i = 0; i < x->count; ++i)
            if (!same_value(element, x->row[i], y->row[i])) return 0;
        return 1;
    }
    if (t->kind == PI) {
        n = cardinal(t->a);
        for (i = 0; i < (n < 0 ? 1 : n); ++i) {
            arg = n < 0 ? symbol(t->a) : member(t->a, i);
            if (!same_value(fiber(t, arg), apply(t, x, arg), apply(t, y, arg)))
                return 0;
        }
        return 1;
    }
    if (t->kind == PROD || t->kind == DEP_PAIR)
        return same_value(t->a, x->x, y->x) && same_value(fiber(t, x->x), x->y, y->y);
    if (t->kind == SUM)
        return x->form == y->form && same_value(x->form == LEFT ? t->a : t->b, x->x, y->x);
    if (t->kind == EQUIV || t->kind == TYPE_PATH)
        return same_map(t->a, x->map, y->map);
    return same_nf(x, y);
}

int proposition(Type *t)
{
    int n, i;
    charge();
    if (t->kind == PATH || t->kind == TRUNC || t->kind == UNIT || t->kind == EMPTY)
        return 1;
    if (t->kind == PI) {
        if (!t->rows)
            return proposition(t->b);
        n = cardinal(t->a);
        for (i = 0; i < n; ++i)
            if (!proposition(t->rows[i])) return 0;
        return 1;
    }
    n = cardinal(t);
    return n == 0 || n == 1;
}

int observable(Type *t)
{
    charge();
    if (t->kind == PROD || t->kind == SUM)
        return observable(t->a) && observable(t->b);
    return t->kind == NAT || t->kind == FIN || t->kind == BOOL || t->kind == UNIT ||
           t->kind == RATIONAL || t->kind == COEFF;
}
