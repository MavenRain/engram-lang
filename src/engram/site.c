#include "memory.h"
#include <stdio.h>
#include <string.h>

/* In a store, a live global can be renamed v0. Reserve one fresh
   spelling per lexical level using only the visible overlay. */
static const char **display_locals(void)
{
    const char **names = allocate(SYNTAX_DEPTH + MAX_ARGS, sizeof(*names));
    unsigned i;
    for (i = 0; i < SYNTAX_DEPTH + MAX_ARGS; ++i) {
        unsigned next = 0;
        char *s = allocate(NAME_BYTES + 1, 1);
        snprintf(s, NAME_BYTES + 1, "v%u", i);
        while (lookup_name(s)) {
            ++next;
            snprintf(s, NAME_BYTES + 1, "v%u_%u", i, next);
        }
        names[i] = s;
    }
    return names;
}

void render_goals(Memory *m, const Index *index)
{
    const char **locals = index->stored ? display_locals() : NULL;
    int i;
    m->goals = allocate((size_t)world.count, sizeof(Goal));
    for (i = 0; i < world.count; ++i) {
        const Symbol *s = &world.symbols[i];
        const Object *o = s->value;
        Goal *g;
        int j, len;
        size_t rows;
        const char **links;
        char sig[CONTEXT];
        Display display;
        if (s->pinned) continue;
        def_name = s->name.text;
        g = &m->goals[m->goal_count++];
        g->owner = (unsigned)s->id;
        g->unit = index->units[i];
        g->limit = scope_limit(index, s);
        g->name = s->name.text;
        g->root = o->def.code ? NULL : o->def.signature->p[0].type;
        links = allocate((size_t)o->form.nref, sizeof(*links));
        for (j = 0; j < o->form.nref; ++j) links[j] = s->link[j]->name.text;
        display = (Display){links, locals, o->form.nref, CONTEXT};
        render_binding(&o->def, &display, sig, g->body);
        len = snprintf(g->header, sizeof g->header, "def %s : %s := ", g->name, sig);
        rows = strlen(g->body) + 1;
        if (len < 0 || (size_t)len + rows > CONTEXT)
            problem("CONTEXT_LIMIT", "BOS, header and body must fit 256 positions");
        if (rows > MEMORY_LIMIT - m->count || (size_t)len + rows > POSITION_LIMIT - m->positions)
            problem("MEMORY_SIZE", "maximum 4096 occurrences and 8192 input positions");
        g->first = m->count;
        g->count = (unsigned)rows;
        m->count += g->count;
        m->positions += (unsigned)len + g->count;
    }
    def_name = NULL;
}

Goal *named_goal(const Memory *m, const char *name)
{
    unsigned i;
    for (i = 0; i < m->goal_count; ++i)
        if (is(m->goals[i].name, name)) return &m->goals[i];
    problem("MEMORY_SITE", "expected a live declaration body for '%s'", name);
    return NULL;
}

/* A deliberately small shared interface. A checked alias already
   points at its resolved type. Never use the body of a type goal. */
static int simple(Type *t)
{
    charge();
    if (!t) return 0;
    if (t->kind == PROD || t->kind == SUM || t->kind == PI)
        return !t->rows && !t->var && simple(t->a) && simple(t->b);
    return t->kind == NAT || t->kind == FIN || t->kind == BOOL ||
           t->kind == UNIT || t->kind == EMPTY || t->kind == RATIONAL ||
           t->kind == COEFF || t->kind == KEY || t->kind == GRAM;
}

static int name_byte(unsigned char ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
           (ch >= '0' && ch <= '9') || ch == '_';
}

static int shadowed(const Site *site, const char *name)
{
    unsigned i;
    for (i = 0; i < site->descriptor.locals; ++i)
        if (is(site->names[i], name)) return 1;
    return 0;
}

/* Print simple aliases with grouping intact. Never match an annotation
   against a partial expansion. The checked signature remains in the index. */
typedef struct {
    char text[CONTEXT];
    size_t used;
} Scheme;

static void piece(Scheme *s, const char *word)
{
    size_t n = strlen(word);
    if (n >= CONTEXT - s->used) {
        s->used = CONTEXT;
        return;
    }
    memcpy(s->text + s->used, word, n + 1);
    s->used += n;
}

static void spell(Scheme *s, Type *t, int atom)
{
    int group = atom && (t->kind == PI || t->kind == SUM || t->kind == PROD ||
                         t->kind == FIN || t->kind == KEY);
    if (s->used == CONTEXT) return;
    if (group) piece(s, "(");
    if (t->kind == PI) {
        spell(s, t->a, t->a->kind == PI);
        piece(s, " -> ");
        spell(s, t->b, 0);
    } else {
        piece(s, label(t));
        if (t->kind == SUM || t->kind == PROD) {
            piece(s, " ");
            spell(s, t->a, 1);
            piece(s, " ");
            spell(s, t->b, 1);
        } else if (t->kind == FIN || t->kind == KEY) {
            char n[32];
            snprintf(n, sizeof n, " %llu", (unsigned long long)t->limit);
            piece(s, n);
        }
    }
    if (group) piece(s, ")");
}

static int annotation(const Goal *goal, const Site *site, const char *text, Type *t)
{
    Scheme full = {{0}, 0};
    unsigned i;
    spell(&full, t, 0);
    if (full.used < CONTEXT && is(text, full.text)) return 1;
    if (shadowed(site, text)) return 0;
    for (i = 0; i < goal->limit; ++i) {
        const Symbol *s = &world.symbols[i];
        charge();
        if (i + 1 != goal->owner && is(text, s->name.text))
            return s->value->def.code && same_type(t, s->value->def.checked->p[0].type);
    }
    return 0;
}

/* Read completed leading lambdas only from the observed bytes.
   A fragment can grow. Its current spelling proves no membership. */
Site describe(const Goal *goal, const unsigned char *prefix, unsigned length)
{
    Site site = {0};
    Descriptor *d = &site.descriptor;
    char text[CONTEXT];
    const char *tail;
    unsigned at = length;
    d->expected = goal->root;
    while (at && name_byte(prefix[at - 1])) --at;
    d->fragment = length - at;
    if (!simple(goal->root) || length >= CONTEXT || memchr(prefix, 0, length)) return site;
    memcpy(text, prefix, length);
    text[length] = 0;
    tail = text;
    while (!strncmp(tail, "fun (", 5)) {
        const char *split = strstr(tail + 5, " : ");
        const char *after;
        char type_name[CONTEXT];
        char *name;
        Type *arrow = d->expected;
        if (!split || arrow->kind != PI || d->locals == SITE_LOCALS ||
            (size_t)(split - (tail + 5)) > NAME_BYTES) return site;
        after = strstr(split + 3, ") => ");
        if (!after) return site;
        name = site.names[d->locals];
        memcpy(name, tail + 5, (size_t)(split - (tail + 5)));
        if (!identifier(name) || shadowed(&site, name)) return site;
        memcpy(type_name, split + 3, (size_t)(after - (split + 3)));
        type_name[after - (split + 3)] = 0;
        if (!annotation(goal, &site, type_name, arrow->a)) return site;
        site.types[d->locals++] = arrow->a;
        d->expected = arrow->b;
        tail = after + 5;
    }
    d->known = strlen(tail) == d->fragment;
    return site;
}

int compatible_site(const Site *site, const Goal *goal, const Occurrence *row)
{
    const Descriptor *a = &site->descriptor, *b = &row->descriptor;
    /* In this fixed-arrow vocabulary the root and number of consumed
       binders determine every domain in the local telescope. */
    return a->known && b->known && a->locals == b->locals &&
           same_type(goal->root, row->goal->root) &&
           same_type(a->expected, b->expected);
}

static void hex(const unsigned char *s, unsigned n)
{
    unsigned i;
    for (i = 0; i < n; ++i) printf("%02x", (unsigned)s[i]);
}

static void show_scheme(Type *t)
{
    Scheme s = {{0}, 0};
    if (!t) fputs("Type 0", stdout);
    else if (!simple(t)) fputs(label(t), stdout);
    else {
        spell(&s, t, 0);
        fputs(s.used < CONTEXT ? s.text : "<see signature>", stdout);
    }
}

void print_site(const Memory *m, const Goal *goal, const Site *site,
                const Tokens *header, const Tokens *history,
                const unsigned char *rendered)
{
    unsigned i;
    const Descriptor *d = &site->descriptor;
    printf("project %s revision ", m->project);
    hex(m->revision.bytes, HASH_BYTES);
    printf("\nowner %u %s unit %u limit %u\n", goal->owner, goal->name, goal->unit, goal->limit);
    printf("header [%s]\nhistory-bytes ", goal->header);
    hex(rendered, history->count);
    printf("\nhistory");
    for (i = 0; i < history->count; ++i) printf(" %u", history->id[i]);
    printf("\nprompt %u", BOS_ID);
    for (i = 0; i < header->count; ++i) printf(" %u", header->id[i]);
    for (i = 0; i < history->count; ++i) printf(" %u", history->id[i]);
    printf("\nposition %u remaining %u", header->count + history->count,
           CONTEXT - 1 - header->count - history->count);
    printf("\nright none\nsite %s required ", d->known ? "known" : "unknown");
    show_scheme(d->expected);
    printf(" fragment ");
    hex(rendered + history->count - d->fragment, d->fragment);
    printf("\nconstraints declared-type whole-program\nupper universal\n");
    for (i = 0; i < goal->limit; ++i) {
        const Symbol *s = &world.symbols[i];
        const Definition *def = &s->value->def;
        if (i + 1 == goal->owner || shadowed(site, s->name.text)) continue;
        printf("scope %u %s %s %s", i + 1, s->name.text, s->pinned ? "pin" : "live",
               s->value->form.sig);
        if (def->code) {
            fputs(" alias ", stdout);
            show_scheme(def->checked->p[0].type);
        } else if (s->value->form.ntype) {
            int j;
            for (j = 0; j < s->value->form.ntype; ++j) {
                if (s->pinned) {
                    printf(" r%d=", j);
                    hex(s->value->dep[j].bytes, HASH_BYTES);
                } else {
                    printf(" r%d=%d.%s", j, s->link[j]->id, s->link[j]->name.text);
                }
            }
            fputs(" resolved ", stdout);
            show_scheme(def->signature->p[0].type);
        }
        putchar('\n');
    }
    for (i = 0; i < d->locals; ++i) {
        printf("local %u %s ", i + 1, site->names[i]);
        show_scheme(site->types[i]);
        putchar('\n');
    }
}

void show_rows(const Memory *m)
{
    unsigned i;
    printf("project %s revision ", m->project);
    hex(m->revision.bytes, HASH_BYTES);
    printf("\nrows %u present %u positions %u\n", m->count, m->present, m->positions);
    for (i = 0; i < m->count; ++i) {
        const Occurrence *row = &m->rows[i];
        printf("%u %u %s %u %s %u %u ", i+1, row->goal->owner, row->goal->name,
               row->prefix, row->descriptor.known ? "known" : "unknown",
               row->descriptor.locals, row->descriptor.fragment);
        if (row->label.end) fputs("end", stdout);
        else printf("token=%u", row->label.token);
        printf(" slot=%u ", row->slot);
        print_key(&row->key);
    }
}
