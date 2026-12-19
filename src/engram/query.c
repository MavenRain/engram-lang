#include "store.h"
#include <stdlib.h>
#include <string.h>

static Symbol *names[MAX_DEFS];

static int by_name(const void *a, const void *b)
{
    const Symbol *x = *(Symbol *const *)a;
    const Symbol *y = *(Symbol *const *)b;
    return strcmp(x->name.text, y->name.text);
}

static void binding_line(Symbol *s)
{
    answer("%s %s\n", show_hash(s->value->key), s->name.text);
}

/* Exact resolved signatures. Querying a type never assumes it inhabited. */
static void signatures(const char *text)
{
    Token zero = {"0", 1, 1, 0};
    Expr dummy = {0};
    Object pattern = {0};
    int i;
    file_name = "type";
    dummy.form = NUMBER;
    dummy.at = &zero;
    pattern.def.type = parse_field(text);
    pattern.def.body = &dummy;
    pattern.form = canonical(&pattern.def);
    pattern.dep = allocate((size_t)pattern.form.nref, sizeof(Hash));
    for (i = 0; i < pattern.form.nref; ++i) {
        location = pattern.form.use[i]->at;
        bind_ref(&pattern, i, require_name(location->text)->value);
    }
    (void)check_signature(pattern.def.type);
    for (i = 0; i < world.count; ++i)
        if (same_signature(&pattern, names[i]->value))
            binding_line(names[i]);
}

static void references(Object *o, Symbol *s)
{
    int i;
    for (i = 0; i < o->form.nref; ++i)
        answer("%d %s %s %s\n", i, i < o->form.ntype ? "type" : "body",
               show_hash(o->dep[i]), s && !s->pinned ? s->link[i]->name.text : "-");
}

static void describe(Object *o)
{
    int i;
    answer("hash %s\ntype %s\nbody %s\n", show_hash(o->key), o->form.sig, o->form.body);
    references(o, NULL);
    for (i = 0; i < world.count; ++i)
        if (hash_same(names[i]->value->key, o->key))
            answer("name %s\n", names[i]->name.text);
}

/* Distinguish callers of a live binding from users of an immutable
   content key. An import is a leaf in the former graph only. */
typedef struct Back Back;
struct Back { Symbol *from; Back *next; };

static void live_callers(Symbol *seed, int transitive)
{
    Back *reverse[MAX_DEFS] = {0};
    Symbol *queue[MAX_DEFS];
    int seen[MAX_DEFS] = {0};
    int i, j, len = 1;
    for (i = 0; i < world.count; ++i) {
        Symbol *s = names[i];
        if (s->pinned) continue;
        for (j = 0; j < s->value->form.nref; ++j) {
            int k = s->link[j]->id - 1;
            Back *b = allocate(1, sizeof(Back));
            b->from = s;
            b->next = reverse[k];
            reverse[k] = b;
        }
    }
    queue[0] = seed;
    seen[seed->id-1] = 1;
    for (i = 0; i < len && (!i || transitive); ++i) {
        Back *b;
        for (b = reverse[queue[i]->id-1]; b; b = b->next) {
            int index = b->from->id - 1;
            if (!seen[index]) {
                seen[index] = 1;
                queue[len++] = b->from;
            }
        }
    }
    for (i = 0; i < world.count; ++i)
        if (names[i] != seed && seen[names[i]->id-1])
            binding_line(names[i]);
}

static void immutable_callers(Hash key, int transitive)
{
    Statement *q = statement(&world.local, transitive ?
        "WITH RECURSIVE incoming(h) AS (SELECT owner FROM refs WHERE target=? "
        "UNION SELECT owner FROM refs JOIN incoming ON target=h)"
        " SELECT h FROM incoming ORDER BY h" :
        "SELECT DISTINCT owner FROM refs WHERE target=? ORDER BY owner");
    set_hash(q, 1, key);
    while (more(q)) {
        Hash h = get_hash(q, 0);
        (void)restore(&world.local, h);
        answer("%s\n", show_hash(h));
    }
    finish(q);
}

static int previous_id(const char *name)
{
    Statement *q;
    int id;
    Symbol *s = lookup_name(name);
    if (s) return s->id;
    q = statement(&world.local, "SELECT DISTINCT binding FROM history WHERE after_name=?");
    set_text(q, 1, name);
    if (!more(q)) problem("DB_NAME", "no history for '%s'", name);
    id = bounded(q, 0, 1, world.count);
    if (more(q)) problem("DB_NAME", "ambiguous former name, use a current name");
    finish(q);
    return id;
}

typedef struct {
    const char *name;
    Hash key;
} Revision;

void visit_revisions(const char *arg, RevisionVisitor visit)
{
    Statement *q;
    Revision *last = allocate((size_t)world.count, sizeof(Revision));
    Hash requested;
    int by_hash = arg && strlen(arg) == HASH_HEX;
    int id = arg && !by_hash ? previous_id(arg) : 0;
    sqlite3_int64 seq = 0, tx = 0;
    if (by_hash) {
        requested = parse_hash(arg);
        (void)restore(&world.local, requested);
    }
    q = statement(&world.local, "SELECT seq,tx,binding,action,before_name,after_name,"
                                "old_hash,hash FROM history ORDER BY seq");
    while (more(q)) {
        int k = bounded(q, 2, 1, world.count);
        Revision *v = &last[k-1];
        sqlite3_int64 number = get_int(q, 1);
        const char *action = get_text(q, 3, 16);
        const char *name = get_text(q, 5, NAME_BYTES);
        Hash key = get_hash(q, 7);
        if (++seq != get_int(q, 0) || number < 1 || number < tx || number > tx+1 ||
            !identifier(name))
            problem("DB_HISTORY", "invalid revision order or name");
        tx = number;
        if (!v->name) {
            if ((!is(action, "add") && !is(action, "import")) ||
                sqlite3_column_type(q, 4) != SQLITE_NULL ||
                sqlite3_column_type(q, 6) != SQLITE_NULL)
                problem("DB_HISTORY", "invalid first binding revision");
        } else {
            int named = is(action, "rename");
            int edit = is(action, "edit") || is(action, "propagate");
            if (!is(v->name, get_text(q, 4, NAME_BYTES)) ||
                !hash_same(v->key, get_hash(q, 6)) ||
                (!named && !edit && !is(action, "relink") && !is(action, "display")) ||
                named == is(name, v->name) || edit == hash_same(key, v->key))
                problem("DB_HISTORY", "inconsistent transition");
        }
        if (visit)
            visit((uint64_t)seq, (uint64_t)number, (unsigned)k, action, name, key);
        else if (!arg || k == id || (by_hash && (hash_same(key, requested) ||
            (v->name && hash_same(v->key, requested)))))
            answer("%lld %lld %s %s %s %s %s\n", (long long)seq, (long long)tx, action,
                   v->name ? v->name : "-", name, v->name ? show_hash(v->key) : "-",
                   show_hash(key));
        v->name = name;
        v->key = key;
    }
    finish(q);
}

void query(const char *form, const char *arg)
{
    int i;
    Hash key;
    Symbol *s = NULL;
    Object *o;
    world.obligation = "answer checked query";
    for (i = 0; i < world.count; ++i) names[i] = &world.symbols[i];
    qsort(names, (size_t)world.count, sizeof(Symbol *), by_name);
    if (is(form, "history")) {
        visit_revisions(arg, NULL);
    } else if (!arg) {
        problem("USAGE", "query requires an argument");
    } else if (is(form, "name")) {
        answer("%s\n", show_hash(require_name(arg)->value->key));
    } else if (is(form, "hash")) {
        describe(restore(&world.local, parse_hash(arg)));
    } else if (is(form, "type")) {
        signatures(arg);
    } else if (is(form, "refs") || is(form, "callers") || is(form, "dependents")) {
        int transitive = is(form, "dependents");
        if (strlen(arg) == HASH_HEX) {
            key = parse_hash(arg);
            o = restore(&world.local, key);
        } else {
            s = require_name(arg);
            o = s->value;
        }
        if (is(form, "refs")) references(o, s);
        else if (s) live_callers(s, transitive);
        else immutable_callers(o->key, transitive);
    } else {
        problem("USAGE", "unknown query form");
    }
}
