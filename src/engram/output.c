#include "kernel.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/* Evaluation walks only a certified normal form. No parsing, checking,
   arena allocation or substitution occurs after selecting the entry. */
typedef struct {
    Value *name[VALUE_DEPTH];
    Nat input[VALUE_DEPTH];
    int arity;
    int nodes;
} Plan;

static int slot(Plan *plan, Value *v)
{
    int i;
    for (i = 0; i < plan->arity; ++i)
        if (v == plan->name[i]) return i;
    unknown("scalar free in an output plan");
    return 0;
}

static void count_node(Plan *plan)
{
    charge();
    if (++plan->nodes > RESULT_NODES)
        fail("BOUND_RESULT", "expanded result exceeds %d nodes", RESULT_NODES);
}

/* Check the residual tree, including both choices, independently of
   constant folding. Every retained interval must enclose the result. */
static void interval(Value *v)
{
    Value *x = v->x, *y = v->y;
    Nat lo = 0, hi = 1;
    if (v->op == ADD) {
        if (x->hi > UINT64_MAX - y->hi)
            fail("ARITH_ADD", "sum in output can overflow");
        lo = x->lo + y->lo;
        hi = x->hi + y->hi;
    } else if (v->op == MUL) {
        if (y->hi && x->hi > UINT64_MAX / y->hi)
            fail("ARITH_MUL", "product in output can overflow");
        lo = x->lo * y->lo;
        hi = x->hi * y->hi;
    } else if (v->op == SUB) {
        lo = x->lo > y->hi ? x->lo - y->hi : 0;
        hi = x->hi > y->lo ? x->hi - y->lo : 0;
    } else if (v->op == SELECT) {
        lo = y->lo < v->z->lo ? y->lo : v->z->lo;
        hi = y->hi > v->z->hi ? y->hi : v->z->hi;
    } else if (v->op != EQUALS && v->op != LE) {
        unknown("non-scalar operation in an output plan");
    }
    if (v->lo > lo || v->hi < hi)
        unknown("invalid interval certificate");
}

static void check_scalar(Plan *plan, Value *v, Nat limit)
{
    count_node(plan);
    if (!v || v->lo > v->hi || v->hi > limit)
        unknown("invalid normal scalar bound");
    if (v->form == VARIABLE) {
        (void)slot(plan, v);
    } else if (v->form == OP) {
        check_scalar(plan, v->x, v->op == SELECT ? 1 : UINT64_MAX);
        check_scalar(plan, v->y, UINT64_MAX);
        if (v->op == SELECT)
            check_scalar(plan, v->z, UINT64_MAX);
        interval(v);
    } else if (!number_known(v) || v->lo != v->hi) {
        unknown("non-scalar observation");
    }
}

static void check_weight(Plan *plan, Value *v)
{
    count_node(plan);
    if (v->form != FRACTION || !v->y->lo)
        unknown("unverified rational observation");
    check_scalar(plan, v->x, UINT64_MAX);
    check_scalar(plan, v->y, UINT64_MAX);
}

static void check_result(Plan *plan, Type *t, Value *v)
{
    if (t->kind == RATIONAL) {
        check_weight(plan, v);
    } else if (t->kind == COEFF || t->kind == PROD) {
        count_node(plan);
        if (v->form != PAIR)
            unknown("expected a pair of observations");
        if (t->kind == COEFF) {
            check_scalar(plan, v->x, 1);
            check_weight(plan, v->y);
        } else {
            check_result(plan, t->a, v->x);
            check_result(plan, t->b, v->y);
        }
    } else if (t->kind == SUM) {
        count_node(plan);
        if (v->form != LEFT && v->form != RIGHT)
            unknown("missing alternative tag");
        check_result(plan, v->form == LEFT ? t->a : t->b, v->x);
    } else if (t->kind == FIN) {
        if (!t->limit)
            unknown("empty index in an output");
        check_scalar(plan, v, t->limit - 1);
    } else {
        check_scalar(plan, v, t->kind == NAT ? UINT64_MAX : t->kind == BOOL ? 1 : 0);
    }
}

static int prepare(Plan *plan, Type *t, Value *v)
{
    int i, yes;
    Kind k;
    charge();
    if (t->kind != PI) {
        if (!observable(t))
            return 0;
        plan->nodes = 0;
        check_result(plan, t, v);
        return 1;
    }
    k = t->a->kind;
    if (k != NAT && k != FIN && k != BOOL && k != UNIT)
        return 0;
    if (v->form == TABLE) {
        if (v->count != cardinal(t->a))
            unknown("entry table does not cover its input");
        yes = v->count != 0;
        for (i = 0; i < v->count; ++i) {
            if (!v->row[i])
                unknown("missing entry row");
            if (!prepare(plan, t->rows ? t->rows[i] : t->b, v->row[i]))
                yes = 0;
        }
        return yes;
    }
    if (v->form != ABSTRACT || !v->x || v->x->form != VARIABLE ||
        plan->arity >= VALUE_DEPTH || t->rows || !t->b)
        unknown("missing scalar abstraction");
    if (v->x->lo || (k == FIN && (!t->a->limit || v->x->hi != t->a->limit - 1)) ||
        (k == NAT && v->x->hi != UINT64_MAX))
        unknown("wrong range on a scalar binder");
    plan->name[plan->arity++] = v->x;
    yes = prepare(plan, t->b, v->y);
    --plan->arity;
    return yes;
}

int prepare_entry(Type *t, Value *v)
{
    Plan plan = {0};
    return prepare(&plan, t, v);
}

static Nat run(Plan *plan, Value *v)
{
    Nat x, y;
    if (v->form == NUMBER_VALUE) return v->lo;
    if (v->form == VARIABLE) return plan->input[slot(plan, v)];
    x = run(plan, v->x);
    y = run(plan, v->y);
    if (v->op == ADD) return x + y;
    if (v->op == MUL) return x * y;
    if (v->op == SUB) return x >= y ? x - y : 0;
    if (v->op == LE) return x <= y;
    if (v->op == EQUALS) return x == y;
    return x ? y : run(plan, v->z);
}

/* Per visited node at most 20 digits or five bytes of punctuation
   and tag text. A result is published only after rendering it all. */
static char buffer[20 * RESULT_NODES + 1];
static size_t length;

static void put(const char *s)
{
    size_t n = strlen(s);
    if (n > sizeof(buffer) - length)
        unknown("unexpected output size");
    memcpy(buffer + length, s, n);
    length += n;
}

static void natural(Nat n)
{
    char digits[21];
    int i = 20;
    digits[i] = 0;
    do {
        digits[--i] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    put(digits + i);
}

static void weight(Plan *plan, Value *v)
{
    Nat x = run(plan, v->x), y = run(plan, v->y);
    Nat a = x, b = y;
    while (b) {
        Nat r = a % b;
        a = b;
        b = r;
    }
    natural(x / a);
    put("/");
    natural(y / a);
}

static void render(Plan *plan, Type *t, Value *v)
{
    if (t->kind == RATIONAL) {
        weight(plan, v);
    } else if (t->kind == PROD) {
        put("(");
        render(plan, t->a, v->x);
        put(", ");
        render(plan, t->b, v->y);
        put(")");
    } else if (t->kind == COEFF) {
        put("(");
        put(run(plan, v->x) ? "true" : "false");
        put(", ");
        weight(plan, v->y);
        put(")");
    } else if (t->kind == SUM) {
        put(v->form == LEFT ? "inl " : "inr ");
        render(plan, v->form == LEFT ? t->a : t->b, v->x);
    } else if (t->kind == BOOL) {
        put(run(plan, v) ? "true" : "false");
    } else if (t->kind == UNIT) {
        put("unit");
    } else {
        natural(run(plan, v));
    }
}

static Nat argument(Type *t, const char *s)
{
    Nat n = 0;
    if (t->kind == BOOL) {
        if (is(s, "true")) return 1;
        if (is(s, "false")) return 0;
        problem("ARG_TYPE", "expected true or false");
    }
    if (t->kind == UNIT) {
        if (is(s, "unit")) return 0;
        problem("ARG_TYPE", "expected unit");
    }
    if (!decimal(s, &n))
        problem("ARG_RANGE", "expected a decimal natural within 64 bits");
    if (t->kind == FIN && n >= t->limit)
        problem("ARG_RANGE", "input must be below %" PRIu64, t->limit);
    return n;
}

void evaluate(const char *name, int argc, char **argv)
{
    Plan plan = {0};
    Value *v;
    Type *t;
    int i, k;
    def_name = name;
    location = NULL;
    for (k = 0; k < def_count; ++k)
        if (is(name, defs[k].name->text)) break;
    if (k == def_count)
        problem("ENTRY", "no definition with this name");
    location = defs[k].name;
    if (!defs[k].entry)
        problem("ENTRY", "requires scalar inputs and an observable result");
    v = defs[k].checked->p[0].value;
    t = defs[k].checked->p[0].type;
    for (i = 0; i < argc; ++i) {
        Nat n;
        if (t->kind != PI)
            problem("ARG_COUNT", "too many arguments");
        n = argument(t->a, argv[i]);
        if (v->form == TABLE) {
            v = v->row[n];
            t = t->rows ? t->rows[n] : t->b;
        } else {
            plan.name[plan.arity] = v->x;
            plan.input[plan.arity++] = n;
            v = v->y;
            t = t->b;
        }
    }
    if (t->kind == PI)
        problem("ARG_COUNT", "missing argument");
    render(&plan, t, v);
    put("\n");
    if (fwrite(buffer, 1, length, stdout) != length)
        problem("IO", "cannot write result");
}
