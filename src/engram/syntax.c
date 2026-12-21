#include "kernel.h"
#include "report.h"
#include <string.h>

Definition defs[MAX_DEFS];
int def_count;
static Token *tokens;
static int pos;
static unsigned offsets[TOKEN_LIMIT + 2];

static const char *const keywords[] = {
    "def", "rec", "fun", "line", "exec", "axiom", "family", "import",
    "Nat", "Bool", "Unit", "Empty", "Fin", "Q", "E", "Type", "Prod", "Sum",
    "Sigma", "Trunc", "Path", "PathP", "Equiv", "Glue", "Exec",
    "true", "false", "unit", "natAdd", "natSub", "natMul", "natEq", "natLe",
    "index", "boolIf", "rat", "gate", "score", "add", "multiply", "ok", "mass",
    "pair", "first", "second", "pack", "witness", "payload", "inl", "inr",
    "either", "absurd", "fold", "unfold", "squash", "truncRec",
    "i0", "i1", "meet", "join", "face0", "face1", "glue", "unglue",
    "ua", "equiv", "pathEquiv", "refl", "inv", "compose", "at", "coe",
    "transport", "cong", "funExt", "branch", "close",
    "Eq", "List", "Option", "Flag", "flagYes", "flagNo", "flagIf", "symm",
    "trans", "nil", "cons", "none", "some", "option", "filter", "pure",
    "map", "bind", "Color", "red", "green", "blue", "Item", "makeItem",
    "itemColor", "itemPrice", "itemCount", "Stack", "bottom", "push", "top",
    "rest", "Tree", "tip", "fork", "forkLeft", "forkRight", "Lot", "makeLot",
    "lotPrice", "lineTotal", "isRed", "total", "redTotal", "depth",
    "V", "W", "A", "Series", "World", "Goal", "Hole", "Good", "Solution",
    "Question", "Reply", "Knowledge", "Site", "Descriptor", "Decl", "Uses",
    "Candidates", "Key", "Example", "Memory", "Counts", "Dist", "Gram",
    "Forecast", "Live", "Step", "State", "FreeMon", "Bag", "Origin",
    "Ctx", "Ty", "Term", "Elaborates", "Symbol", "DeclaredScheme",
    "Instantiation", "Checks", "T", "Dec", "Z",
    "plug", "accept", "fits", "ask", "feed", "lookup", "gram", "kernel",
    "mix", "words", "out", "in", "tot", "step", "emit", "end",
    "W.empty", "W.mul", "W.obs", "W.eq", "Bag.eligible", "Series.at",
    "State.start", "State.right", "State.act", "Gram.direct", "Key.round",
    "cast", "unsafe", "writeFile", "foreign", "target", "wasm", "extern",
    "postulate", "admitProof", "sorry", "neg", "hole", "_", NULL
};

int reserved(const char *s)
{
    int i;
    for (i = 0; keywords[i]; ++i)
        if (is(s, keywords[i]))
            return 1;
    return 0;
}

int definition(const char *s)
{
    int i;
    for (i = 0; i < def_count; ++i) {
        charge();
        if (is(s, defs[i].name->text))
            return i;
    }
    return -1;
}

static int digit(char c)
{
    return '0' <= c && c <= '9';
}

static int initial(char c)
{
    return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_';
}

int identifier(const char *s)
{
    const char *p;
    if (!initial(*s) || strlen(s) > NAME_BYTES || reserved(s))
        return 0;
    for (p = s + 1; *p; ++p)
        if (!initial(*p) && !digit(*p)) return 0;
    return 1;
}

int decimal(const char *s, Nat *out)
{
    Nat n = 0;
    if (!*s)
        return 0;
    for (; *s; ++s) {
        Nat d;
        if (!digit(*s))
            return 0;
        d = (Nat)(*s - '0');
        if (n > (UINT64_MAX - d) / 10)
            return 0;
        n = 10 * n + d;
    }
    *out = n;
    return 1;
}

static void lex(const char *s)
{
    unsigned line = 1, column = 1;
    int n = 0;
    const char *input = s;
    size_t cap = strlen(s);
    if (cap > TOKEN_LIMIT) cap = TOKEN_LIMIT;
    pos = 0;
    tokens = allocate(cap + 2, sizeof(Token));
    while (*s) {
        const char *start = s;
        char *copy;
        size_t len;
        if (*s == '\n') {
            ++s;
            ++line;
            column = 1;
            continue;
        }
        if (*s == ' ' || *s == '\r' || *s == '\t') {
            ++s;
            ++column;
            continue;
        }
        if (s[0] == '-' && s[1] == '-') {
            while (*s && *s != '\n') {
                ++s;
                ++column;
            }
            continue;
        }
        location = &tokens[n];
        offsets[n] = (unsigned)(s - input);
        location->line = line;
        location->column = column;
        if (n == TOKEN_LIMIT)
            fail("BOUND_TOKENS", "at most %d tokens", TOKEN_LIMIT);
        if (initial(*s)) {
            while (initial(*s) || digit(*s))
                ++s;
            if (*s == '.' && initial(s[1])) {
                ++s;
                while (initial(*s) || digit(*s))
                    ++s;
            }
        } else if (digit(*s)) {
            while (digit(*s))
                ++s;
            if (initial(*s))
                fail("LEX_TOKEN", "separate a numeral and an identifier");
        } else if ((s[0] == ':' && s[1] == '=') ||
                   (s[0] == '-' && s[1] == '>') ||
                   (s[0] == '=' && s[1] == '>')) {
            s += 2;
        } else if (strchr("():?", *s)) {
            ++s;
        } else {
            fail("LEX_BYTE", "unexpected source byte 0x%02x", (unsigned char)*s);
        }
        len = (size_t)(s - start);
        if (len > NAME_BYTES)
            fail(digit(*start) ? "LEX_NAT_RANGE" : "BOUND_NAME",
                 "token exceeds %d bytes", NAME_BYTES);
        copy = allocate(len + 1, 1);
        memcpy(copy, start, len);
        location->text = copy;
        if (strchr(copy, '.') && !reserved(copy))
            fail("LEX_BYTE", "unknown qualified form '%s'", copy);
        if (digit(*start) && !decimal(copy, &location->number))
            fail("LEX_NAT_RANGE", "natural number exceeds 18446744073709551615");
        column += (unsigned)len;
        ++n;
    }
    offsets[n] = (unsigned)(s - input);
    tokens[n].line = line;
    tokens[n].column = column;
    tokens[n].text = "";
    tokens[n + 1] = tokens[n];
}

static int sees(const char *s)
{
    return is(tokens[pos].text, s);
}

static Token *take(void)
{
    location = &tokens[pos++];
    return location;
}

static int consume(const char *s)
{
    if (!sees(s))
        return 0;
    take();
    return 1;
}

static void need(const char *s)
{
    if (!consume(s)) {
        location = &tokens[pos];
        fail("PARSE_EXPECT", "expected '%s', got '%s'", s, location->text);
    }
}

static Token *name(void)
{
    const char *s = tokens[pos].text;
    location = &tokens[pos];
    if (!initial(*s))
        fail("PARSE_EXPECT", "expected a name, got '%s'", s);
    if (reserved(s))
        fail("REFUSE_NAME", "'%s' is reserved", s);
    return take();
}

static Expr *expr(Syntax form, Token *at)
{
    Expr *e = allocate(1, sizeof(Expr));
    e->form = form;
    e->at = at;
    return e;
}

static Expr *parse_expr(int depth);

static void bound_depth(int depth)
{
    if (depth > SYNTAX_DEPTH) {
        location = &tokens[pos];
        fail("BOUND_SYNTAX", "nesting exceeds %d", SYNTAX_DEPTH);
    }
}

static void prohibited(void)
{
    const char *s = tokens[pos].text;
    location = &tokens[pos];
    if ((is(s, "axiom") || is(s, "postulate") || is(s, "family") ||
         is(s, "foreign") || is(s, "import")) && initial(*tokens[pos + 1].text))
        def_name = tokens[pos + 1].text;
    if (is(s, "axiom") || is(s, "postulate"))
        fail("REFUSE_AXIOM", "a proof must be supplied");
    if (is(s, "family"))
        fail("REFUSE_DATA", "a guest cannot add a family");
    if (is(s, "import"))
        fail("REFUSE_IMPORT", "imports require a checked world");
    if (is(s, "foreign") || is(s, "cast") || is(s, "target") ||
        is(s, "writeFile") || is(s, "wasm") || is(s, "extern") || is(s, "unsafe"))
        fail("REFUSE_HOST", "host form '%s' is unavailable", s);
    if (is(s, "?") || is(s, "_") || is(s, "hole") || is(s, "sorry") ||
        is(s, "admitProof"))
        fail("REFUSE_HOLE", "finish this obligation");
}

static Expr *atom(int depth)
{
    Token *t = &tokens[pos];
    Expr *e;
    bound_depth(depth);
    prohibited();
    if (consume("(")) {
        e = parse_expr(depth + 1);
        need(")");
        return e;
    }
    if (digit(*t->text))
        return expr(NUMBER, take());
    if (!initial(*t->text) || sees("def"))
        fail("PARSE_EXPECT", "expected a term, got '%s'", t->text);
    return expr(NAME, take());
}

static void arg(Expr *e, Expr *a)
{
    if (e->argc >= MAX_ARGS)
        fail("BOUND_ARITY", "at most %d operands", MAX_ARGS);
    if (!e->args)
        e->args = allocate(MAX_ARGS, sizeof(Expr *));
    e->args[e->argc++] = a;
}

static Expr *parse_expr(int depth)
{
    Token *t = &tokens[pos];
    Expr *e, *a;
    int pi = sees("(") && initial(*tokens[pos + 1].text) &&
             is(tokens[pos + 2].text, ":");
    bound_depth(depth);
    if (sees("fun") || sees("Sigma") || pi) {
        e = expr(pi ? ARROW : sees("fun") ? LAMBDA : SIGMA, t);
        if (!pi)
            take();
        need("(");
        e->binder = name();
        need(":");
        e->head = parse_expr(depth + 1);
        need(")");
        if (e->form != SIGMA)
            need(pi ? "->" : "=>");
        e->body = parse_expr(depth + 1);
        return e;
    }
    if (consume("line")) {
        e = expr(LINE, t);
        e->binder = name();
        need("=>");
        e->body = parse_expr(depth + 1);
        return e;
    }
    if (consume("exec")) {
        e = expr(EXECUTION, t);
        do {
            arg(e, expr(NAME, name()));
        } while (!sees("=>"));
        need("=>");
        e->body = parse_expr(depth + 1);
        return e;
    }
    a = atom(depth);
    e = a;
    while (!sees("def") && !sees(")") && !sees(":=") && !sees("->") &&
           !sees("") && !sees("=>")) {
        if (e == a) {
            e = expr(CALL, t);
            e->head = a;
        }
        arg(e, atom(depth));
    }
    if (consume("->")) {
        a = expr(ARROW, t);
        a->head = e;
        a->body = parse_expr(depth + 1);
        return a;
    }
    return e;
}

Expr *parse_field(const char *text)
{
    Expr *e;
    if (strlen(text) > SOURCE_BYTES)
        problem("IO_SIZE", "field exceeds source limit");
    lex(text);
    e = parse_expr(1);
    if (!sees("")) {
        location = &tokens[pos];
        fail("PARSE_EXPECT", "expected exactly one expression");
    }
    return e;
}

void parse(const char *source)
{
    lex(source);
    while (!sees("")) {
        Definition *d;
        def_name = NULL;
        prohibited();
        need("def");
        if (consume("rec")) {
            if (initial(*tokens[pos].text)) def_name = tokens[pos].text;
            fail("REFUSE_REC", "use bounded elimination");
        }
        if (def_count == MAX_DEFS)
            fail("BOUND_DEFS", "at most %d definitions", MAX_DEFS);
        d = &defs[def_count];
        *d = (Definition){0};
        d->start = offsets[pos-1];
        if (initial(*tokens[pos].text)) def_name = tokens[pos].text;
        d->name = name();
        if (definition(def_name) >= 0)
            fail("REFUSE_NAME", "duplicate definition '%s'", def_name);
        need(":");
        d->type = parse_expr(1);
        need(":=");
        d->body_start = offsets[pos];
        d->body = parse_expr(1);
        d->body_end = offsets[pos-1] + (unsigned)strlen(tokens[pos-1].text);
        ++def_count;
        if (progress && (sees("def") || sees(""))) ++progress->parsed;
    }
    if (!def_count) {
        if (progress) location = &tokens[pos];
        fail("PARSE_EXPECT", "expected a definition");
    }
}
