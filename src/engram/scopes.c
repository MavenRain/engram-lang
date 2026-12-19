#include "index.h"

/* Join local uses to binder occurrences, never to a spelling or just
   a lexical level. Verify the numbering against canonical locations. */
typedef struct {
    const Canon *form;
    Buffer *out;
    unsigned events, here, depth;
    unsigned active[SYNTAX_DEPTH + MAX_ARGS];
} Scope;

static unsigned position_of(Scope *s, const Token *token)
{
    if (s->here >= (unsigned)s->form->nloc || s->form->loc[s->here] != token)
        unknown("scope and location order disagree");
    return ++s->here;
}

static void event(Scope *s, unsigned tag, unsigned parent, const char *name)
{
    append32(s->out, tag);
    append32(s->out, s->here);
    append32(s->out, parent);
    append_text(s->out, name);
    ++s->events;
}

static unsigned binder(Scope *s, unsigned tag, Token *token)
{
    unsigned id = position_of(s, token);
    event(s, tag, s->depth ? s->active[s->depth - 1] : 0, token->text);
    return id;
}

static void enter(Scope *s, unsigned id)
{
    if (s->depth == SYNTAX_DEPTH + MAX_ARGS) unknown("index binder depth");
    s->active[s->depth++] = id;
}

static void expression(Scope *s, Expr *e)
{
    unsigned before = s->depth, j, id = 0;
    int i;
    charge();
    (void)position_of(s, e->at);
    switch (e->form) {
    case NAME:
        for (j = before; j; --j) {
            unsigned owner = s->active[j - 1];
            if (is(s->form->loc[owner - 1]->text, e->at->text)) {
                event(s, 6, owner, "");
                break;
            }
        }
        break;
    case NUMBER:
        break;
    case CALL:
        expression(s, e->head);
        for (i = 0; i < e->argc; ++i) expression(s, e->args[i]);
        break;
    case LAMBDA: case ARROW: case SIGMA:
        if (e->binder)
            id = binder(s, e->form == LAMBDA ? 1u : e->form == ARROW ? 2u : 3u, e->binder);
        expression(s, e->head);
        if (id) enter(s, id);
        expression(s, e->body);
        break;
    case LINE:
        enter(s, binder(s, 4, e->binder));
        expression(s, e->body);
        break;
    case EXECUTION:
        for (i = 0; i < e->argc; ++i) enter(s, binder(s, 5, e->args[i]->at));
        expression(s, e->body);
        break;
    }
    s->depth = before;
}

void index_scopes(Buffer *b, Symbol *s)
{
    Scope scope = {0};
    Definition *d = &s->value->def;
    size_t start = open_field(b), count;
    append32(b, (unsigned)s->id);
    count = open_field(b);
    scope.out = b;
    scope.form = &s->value->form;
    expression(&scope, d->type);
    expression(&scope, d->body);
    if (scope.here != (unsigned)scope.form->nloc) unknown("missing scope location");
    fill_word(b, count, scope.events);
    (void)close_field(b, start);
}

unsigned scope_limit(const Index *index, const Symbol *s)
{
    if (s->pinned) return 0;
    return index->stored ? (unsigned)world.count : (unsigned)(s->id - 1);
}

static uint32_t coordinate(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static void positions(Buffer *b, const Symbol *s)
{
    const Canon *c = &s->value->form;
    int j, n = s->pinned ? 0 : c->nloc;
    append32(b, (unsigned)n);
    for (j = 0; j < n; ++j) {
        /* Store spans are binding-specific even when the syntax is shared. */
        if (s->spans) {
            append32(b, coordinate(s->spans + 8*j));
            append32(b, coordinate(s->spans + 8*j + 4));
        } else {
            append32(b, c->loc[j]->line);
            append32(b, c->loc[j]->column);
        }
    }
}

void index_symbols(Index *index, Buffer *b)
{
    unsigned units = 0;
    int i, j;
    append32(b, (unsigned)world.count);
    for (i = 0; i < world.count; ++i) {
        Symbol *s = &world.symbols[i];
        size_t start = open_field(b);
        int n = s->pinned ? 0 : s->value->form.nref;
        if (!s->pinned) {
            for (j = 0; j < i; ++j) {
                charge();
                if (!world.symbols[j].pinned && is(s->file, world.symbols[j].file)) break;
            }
            index->units[i] = j == i ? ++units : index->units[j];
        }
        append32(b, (unsigned)s->id);
        append32(b, s->value->ordinal);
        append_key(b, s->value->key);
        append32(b, (unsigned)s->pinned);
        append_text(b, s->name.text);
        append32(b, index->units[i]);
        append32(b, s->name.line);
        append32(b, s->name.column);
        append32(b, scope_limit(index, s));
        append32(b, (unsigned)n);
        for (j = 0; j < n; ++j) append32(b, (unsigned)s->link[j]->id);
        positions(b, s);
        (void)close_field(b, start);
    }
}
