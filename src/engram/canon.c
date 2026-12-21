#include "canon.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    Canon c;
    const char *scope[SYNTAX_DEPTH + MAX_ARGS];
    int level;
    size_t bytes;
    char *dst;
    const Display *display;
    int source;
} Printer;

static void put(Printer *p, const char *s)
{
    size_t len = strlen(s);
    if (p->display && len >= p->display->capacity - p->bytes)
        problem("CONTEXT_LIMIT", "rendered field exceeds context");
    if (len > SOURCE_BYTES - p->bytes)
        unknown(p->source ? "formatted source exceeds byte limit" :
                "canonical field exceeds byte limit");
    if (p->dst) {
        /* Each fragment is a single lexical token with optional
           padding, or just the separator between operands. */
        if (!is(s, " ")) ++p->c.tokens;
        memcpy(p->dst + p->bytes, s, len);
    }
    p->bytes += len;
}

static void numeric_text(Printer *p, const char *prefix, Nat n)
{
    char buf[24];
    snprintf(buf, sizeof buf, "%s%" PRIu64, prefix, n);
    put(p, buf);
}

static void record(Printer *p, Token *t)
{
    if (p->c.loc) p->c.loc[p->c.nloc] = t;
    ++p->c.nloc;
}

static void push_name(Printer *p, Token *t)
{
    int i;
    if (p->level == SYNTAX_DEPTH + MAX_ARGS)
        unknown("binder depth limit");
    for (i = 0; i < p->level; ++i) {
        if (is(p->scope[i], t->text)) {
            location = t;
            fail("REFUSE_NAME", "duplicate local name '%s'", t->text);
        }
    }
    p->scope[p->level++] = t->text;
}

static void local_name(Printer *p, const Token *t, int level)
{
    if (p->source) put(p, t->text);
    else if (!p->display) numeric_text(p, "v", (Nat)level);
    else if (p->display->locals) {
        if (level >= SYNTAX_DEPTH + MAX_ARGS) unknown("display binder depth");
        put(p, p->display->locals[level]);
    } else put(p, t->text);
}

static void bind(Printer *p, Token *t)
{
    record(p, t);
    local_name(p, t, p->level);
    push_name(p, t);
}

static void name(Printer *p, Expr *e)
{
    const char *s = e->at->text;
    int i;
    if (p->source) {
        put(p, s);
        return;
    }
    for (i = p->level; i > 0; --i) {
        if (is(s, p->scope[i-1])) {
            local_name(p, e->at, i-1);
            return;
        }
    }
    if (reserved(s)) {
        put(p, s);
        return;
    }
    i = p->c.nref++;
    if (p->display) {
        if (i >= p->display->count) unknown("missing live slot for display");
        put(p, p->display->links[i]);
    } else numeric_text(p, "r", (Nat)i);
    if (p->c.use) p->c.use[i] = e;
}

/* Print the parsed tree, not its evaluation. Each operand of a call
   is an atom in the grammar, including the head of a nested call. */
static void render(Printer *p, Expr *e, int atom)
{
    int i, level = p->level;
    int parens = atom && e->form != NAME && e->form != NUMBER;
    charge();
    record(p, e->at);
    if (parens) put(p, "(");
    switch (e->form) {
    case NAME:
        name(p, e);
        break;
    case NUMBER:
        numeric_text(p, "", e->at->number);
        break;
    case CALL:
        render(p, e->head, 1);
        for (i = 0; i < e->argc; ++i) {
            put(p, " ");
            render(p, e->args[i], 1);
        }
        break;
    case LAMBDA:
    case SIGMA:
    case ARROW:
        if (e->binder) {
            if (e->form == LAMBDA) put(p, "fun ");
            if (e->form == SIGMA) put(p, "Sigma ");
            put(p, "(");
            local_name(p, e->binder, p->level);
            record(p, e->binder);
            put(p, " : ");
            render(p, e->head, 0);
            push_name(p, e->binder);
            put(p, ")");
        } else {
            int group = e->head->form != CALL;
            render(p, e->head, group);
        }
        put(p, e->form == LAMBDA ? " => " : e->form == ARROW ? " -> " : " ");
        render(p, e->body, 0);
        break;
    case LINE:
        put(p, "line ");
        bind(p, e->binder);
        put(p, " => ");
        render(p, e->body, 0);
        break;
    case EXECUTION:
        put(p, "exec");
        for (i = 0; i < e->argc; ++i) {
            put(p, " ");
            bind(p, e->args[i]->at);
        }
        put(p, " => ");
        render(p, e->body, 0);
        break;
    }
    p->level = level;
    if (parens) put(p, ")");
}

/* A checked file already has the right lexical names. Replacing them
   by slots would lose live links between globals with the same key. */
const char *format_source(void)
{
    static char text[SOURCE_BYTES + 1];
    Printer p = {0};
    int i;
    p.source = 1;
    p.dst = text;
    for (i = 0; i < def_count; ++i) {
        Definition *d = &defs[i];
        location = d->name;
        def_name = d->name->text;
        put(&p, "def ");
        put(&p, def_name);
        put(&p, " : ");
        render(&p, d->type, 0);
        put(&p, " := ");
        render(&p, d->body, 0);
        put(&p, "\n");
    }
    text[p.bytes] = 0;
    return text;
}

Canon canonical(Definition *d)
{
    Printer p = {0};
    char *sig, *body;
    render(&p, d->type, 0);
    sig = allocate(p.bytes + 1, 1);
    p.bytes = 0;
    render(&p, d->body, 0);
    body = allocate(p.bytes + 1, 1);
    p.c.use = allocate((size_t)p.c.nref, sizeof(Expr *));
    p.c.loc = allocate((size_t)p.c.nloc, sizeof(Token *));
    p.c.nref = p.c.nloc = 0;
    p.bytes = 0;
    p.dst = sig;
    render(&p, d->type, 0);
    p.c.ntype = p.c.nref;
    p.bytes = 0;
    p.dst = body;
    render(&p, d->body, 0);
    p.c.sig = sig;
    p.c.body = body;
    return p.c;
}

/* Reuse the canonical grammar without changing the identity printer.
   The caller supplies checked live slots and any fresh local spellings. */
void render_binding(const Definition *d, const Display *display, char *sig, char *body)
{
    Printer p = {0};
    p.display = display;
    p.dst = sig;
    render(&p, d->type, 0);
    sig[p.bytes] = 0;
    p.bytes = 0;
    p.dst = body;
    render(&p, d->body, 0);
    body[p.bytes] = 0;
    if (p.c.nref != display->count) unknown("display slots differ from checked uses");
}

/* A uniform one-letter display name keeps the bound independent of
   rename. Include "def x : " and " := " and the trailing newline. */
void measure(ContentSize *size, const Canon *c)
{
    size_t bytes = 13 + strlen(c->sig) + strlen(c->body);
    int tokens = 4 + c->tokens;
    if (bytes > SOURCE_BYTES - size->bytes || tokens > TOKEN_LIMIT - size->tokens)
        unknown("canonical content exceeds the source or token budget");
    size->bytes += bytes;
    size->tokens += tokens;
}

static void word(Sha3 *s, size_t n)
{
    unsigned char buf[4];
    int i;
    for (i = 0; i < 4; ++i)
        buf[i] = (unsigned char)(n >> (24 - i*8));
    sha3_append(s, buf, sizeof buf);
}

static void field(Sha3 *s, const char *str)
{
    word(s, strlen(str));
    sha3_append(s, str, strlen(str));
}

Hash identify(const Canon *c, const Hash *dependencies)
{
    int i;
    Sha3 s = {{0}, 0};
    field(&s, "engram.definition");
    word(&s, 1);
    field(&s, c->sig);
    field(&s, c->body);
    word(&s, (size_t)c->ntype);
    word(&s, (size_t)c->nref);
    for (i = 0; i < c->nref; ++i)
        sha3_append(&s, dependencies[i].bytes, HASH_BYTES);
    return sha3_finish(&s);
}

/* Both the text hash command and the index use the same ordered slots.
   Keep the live target alongside the immutable content dependency. */
Resolved *resolve_file(void)
{
    ContentSize size = {0, 0};
    Resolved *rows = allocate((size_t)def_count, sizeof(Resolved));
    int i, j;
    sha3_test();
    for (i = 0; i < def_count; ++i) {
        Resolved *r = &rows[i];
        def_name = defs[i].name->text;
        location = defs[i].name;
        r->form = canonical(&defs[i]);
        measure(&size, &r->form);
        r->dep = allocate((size_t)r->form.nref, sizeof(Hash));
        r->target = allocate((size_t)r->form.nref, sizeof(int));
        for (j = 0; j < r->form.nref; ++j) {
            int k;
            location = r->form.use[j]->at;
            k = definition(location->text);
            if (k < 0 || k >= i)
                fail("NAME_UNKNOWN", "unresolved dependency '%s'", location->text);
            r->target[j] = k;
            r->dep[j] = rows[k].key;
        }
        r->key = identify(&r->form, r->dep);
    }
    return rows;
}

void hash_program(void)
{
    Resolved *rows = resolve_file();
    int i;
    for (i = 0; i < def_count; ++i) {
        char text[HASH_HEX + 1];
        hash_text(rows[i].key, text);
        printf("%s %s\n", text, defs[i].name->text);
    }
}
