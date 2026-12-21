#ifndef ENGRAM_KERNEL_H
#define ENGRAM_KERNEL_H

#include <stddef.h>
#include <stdint.h>

/* Source and representation limits belong to this instance. */
#define SOURCE_BYTES 1048576
#define TOKEN_LIMIT 65536
#define NAME_BYTES 95
#define MAX_DEFS 1024
#define MAX_ARGS 32
#define SYNTAX_DEPTH 96
#define VALUE_DEPTH 96
#define DIMENSIONS 6
#define ROWS 64
#define STEPS 4096
#define RESULT_NODES 4095

typedef uint64_t Nat;
typedef struct Token Token;
typedef struct Expr Expr;
typedef struct Definition Definition;
typedef struct Type Type;
typedef struct Value Value;
typedef struct Map Map;
typedef struct Box Box;
typedef struct Env Env;
typedef struct Algebra Algebra;
typedef struct Models Models;
typedef struct History History;

struct Token {
    const char *text;
    unsigned line, column;
    Nat number;
};

typedef enum {
    NAME, NUMBER, CALL, ARROW, SIGMA, LAMBDA, LINE, EXECUTION
} Syntax;

struct Expr {
    Syntax form;
    Token *at;
    Token *binder;
    Expr *head, *body;
    int argc;
    Expr **args;
    Definition *resolved;
};

struct Definition {
    Token *name;
    Expr *type, *body;
    Box *checked;
    Box *signature;
    int code;
    int entry;
    unsigned start, body_start, body_end;
};

extern const char *file_name;
extern Token *location;
extern const char *def_name;
extern int def_count;
extern Definition defs[MAX_DEFS];

void *allocate(size_t count, size_t width);
void reset_values(void);
void charge(void);
size_t arena_mark(void);
void release_since(size_t mark);
const char *decide_filling(void (*check)(void *), void *data, unsigned *fuel);
void fail(const char *code, const char *fmt, ...);
void unknown(const char *why);
void problem(const char *code, const char *fmt, ...);
int is(const char *x, const char *y);
void parse(const char *source);
char *read_source(void);
Expr *parse_field(const char *text);
int identifier(const char *s);
void store_command(const char *path, int argc, char **argv);
extern void (*diagnostic_context)(void);
int reserved(const char *name);
int definition(const char *name);
int decimal(const char *s, Nat *out);

/* A point of the universe is a finite observational set. */
typedef enum {
    NAT, FIN, BOOL, UNIT, EMPTY, RATIONAL, COEFF,
    PROD, SUM, PI, DEP_PAIR, TRUNC, PATH, TYPE_PATH, EQUIV,
    WORD_MODEL, BAG_MODEL, CELL, SERIES, SUFFIX, CONTEXTS,
    KEY, GRAM, MEMORY, UNIVERSE, DIRECTED
} Kind;

struct Type {
    Kind kind;
    int depth;
    Nat limit;
    Type *a, *b;
    /* Dependent fibers in domain order or a symbolic scalar binder. */
    Type **rows;
    Value *var;
    /* A path remembers the line's transport and both typed ends. */
    Value *left, *right;
    Map *across;
    Models *models;
    History *history;
    /* A checked path, possibly under function binders. */
    int path_result;
};

typedef enum {
    NUMBER_VALUE, FRACTION, PAIR, LEFT, RIGHT, TABLE, ABSTRACT, VARIABLE, OP, ISO, PROOF,
    PRESENTATION
} Form;

typedef enum {
    ADD, MUL, SUB, EQUALS, LE, SELECT, RAT, GATE, SCORE, PLUS, TIMES, OK, MASS
} Operation;

struct Value {
    Form form;
    int depth;
    Nat lo, hi;
    Operation op;
    Value *x, *y, *z;
    int count;
    Value **row;
    Map *map;
    Type *domain;
    Algebra *algebra;
};

/* A null map is the identity. All other maps have a checked inverse. */
typedef enum { BIJECTION, INVERSE, COMPOSE, STRUCTURE } MapKind;
struct Map {
    MapKind kind;
    int depth;
    Type *source, *target;
    Value *forward, *backward;
    Map *a, *b;
    Map **rows;
};

/* One point and an edge from vertex zero at each vertex of a cube.
   A width of one is also used for weakening a constant cube. */
typedef struct {
    Type *type;
    Value *value;
    Map *edge;
} Point;

struct Box {
    int width;
    Point *p;
    /* Glue carries a total comparison with the base on each face. */
    Box *base;
    Map **comparison;
};

typedef enum { PARAMETER, UNUSED, DIMENSION, DIRECTION } Binding;
struct Env {
    Token *name;
    Binding kind;
    Box *term;
    Nat mask;
    Env *rest;
};

typedef struct {
    Env *env;
    int width;
    int directing;
} Context;

Type *type(Kind k, Type *a, Type *b);
Type *scalar(Kind k);
Type *fin(Nat bound);
const char *label(Type *t);
Value *value(Form k, Value *x, Value *y, Value *z);
Value *number(Nat n);
Value *pair(Value *x, Value *y);
Value *table(int count);
void set_row(Value *tab, int index, Value *entry);
Value *symbol(Type *a);
Value *abstract_value(Type *domain, Value *var, Value *body);
Value *apply(Type *pi, Value *f, Value *x);
Value *compute(Operation op, Value *x, Value *y, Value *z);
int cardinal(Type *t);
Value *member(Type *t, int i);
int position(Type *t, Value *x);
Type *fiber(Type *t, Value *x);
void set_fiber(Type *t, int i, Type *b);
int same_type(Type *a, Type *b);
int same_value(Type *t, Value *x, Value *y);
int proposition(Type *t);
int constant(Value *v);
int number_known(Value *v);
int prepare_entry(Type *t, Value *v);

Map *mapping(MapKind k, Type *from, Type *to);
Map *inverse(Map *a);
Map *compose(Map *first, Map *second);
Map *structure(Type *from, Type *to, Map *a, Map *b, Map **rows);
Map *bijection(Type *from, Type *to, Value *f, Value *g);
Value *iso(Map *map);
Value *move(Map *m, Value *x);
int same_map(Type *source, Map *a, Map *b);
Box *box(int width);
Box *flat(Type *t, Value *v);
Point point(Box *b, int vertex);
Box *make_form(Kind k, Box *a, Box *b);
Box *project(Box *t, int side);
Box *result_type(Box *f, Box *argument);
Box *application(Box *f, Box *argument);
Box *restrict_to(Box *b, int width, Nat mask);
int same_family(Box *a, Box *b);
void require_type(Box *want, Box *got);
void section(Box *b);
Box *section_from(Box *b, Value *v);
void finish_glue(Box *out);
Box *path_type(int width, Box *line, Box *x, Box *y);
Box *line_type(Box *p, int width, Nat mask);
Box *type_line(Box *p, int width, Nat mask);
Box *abstraction(Box *path, Box *body, int width);
Box *compose_paths(Box *x, Box *y);
Box *reverse_path(Box *x);

Box *read_type(Context c, Expr *e);
Box *term(Context c, Expr *e, Box *want);
Box *check_signature(Expr *e);
void check_definition(Definition *d, Box *signature);
void check_program(void);
int observable(Type *t);
void evaluate(const char *name, int argc, char **argv);

#endif
