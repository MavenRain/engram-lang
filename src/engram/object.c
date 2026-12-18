#include "store.h"
#include <string.h>

Hash parse_hash(const char *text)
{
    Hash h;
    if (!hash_read(text, &h))
        problem("DB_HASH", "expected 128 lowercase hexadecimal digits");
    return h;
}

const char *show_hash(Hash key)
{
    char *s = allocate(HASH_HEX + 1, 1);
    hash_text(key, s);
    return s;
}

int same_signature(Object *a, Object *b)
{
    int i;
    if (!is(a->form.sig, b->form.sig) || a->form.ntype != b->form.ntype)
        return 0;
    for (i = 0; i < a->form.ntype; ++i)
        if (!hash_same(a->dep[i], b->dep[i])) return 0;
    return 1;
}

void bind_ref(Object *o, int i, Object *target)
{
    o->dep[i] = target->key;
    o->form.use[i]->resolved = &target->def;
}

static Statement *row(Store *s, Hash key)
{
    Statement *q = statement(s, "SELECT sig,body,ntype,nref FROM objects WHERE hash=?");
    set_hash(q, 1, key);
    return q;
}

static void read_refs(Store *s, Object *o, int compare)
{
    int i = 0;
    Statement *q = statement(s, "SELECT slot,target FROM refs WHERE owner=? ORDER BY slot");
    set_hash(q, 1, o->key);
    while (more(q)) {
        Hash h;
        if (i >= o->form.nref || get_int(q, 0) != i)
            problem("DB_REFS", "unexpected reference slot");
        h = get_hash(q, 1);
        if (compare) {
            if (!hash_same(o->dep[i], h))
                problem("DB_MISMATCH", "existing reference differs at slot %d", i);
        } else {
            o->dep[i] = h;
        }
        ++i;
    }
    finish(q);
    if (i != o->form.nref)
        problem("DB_REFS", "missing reference slot %d", i);
}

/* Decode through the guest parser. The canonical round trip also
   checks each binder and the exact order and number of placeholders. */
static void decode(Store *s, Object *o)
{
    Statement *q = row(s, o->key);
    const char *sig, *body;
    int nt, n;
    if (!more(q))
        problem("DB_MISSING", "missing definition %s", show_hash(o->key));
    sig = get_text(q, 0, SOURCE_BYTES);
    body = get_text(q, 1, SOURCE_BYTES);
    n = bounded(q, 3, 0, TOKEN_LIMIT);
    nt = bounded(q, 2, 0, n);
    finish(q);
    o->def.type = parse_field(sig);
    o->def.body = parse_field(body);
    o->form = canonical(&o->def);
    measure(&s->size, &o->form);
    if (!is(sig, o->form.sig) || !is(body, o->form.body) ||
        nt != o->form.ntype || n != o->form.nref)
        problem("DB_ENCODING", "noncanonical type, body or dependency count");
    o->dep = allocate((size_t)n, sizeof(Hash));
    o->children = allocate((size_t)n, sizeof(Object *));
    read_refs(s, o, 0);
}

Object *restore(Store *s, Hash key)
{
    Object *o;
    int i;
    world.obligation = "verify content closure";
    for (i = 0; i < s->count; ++i) {
        charge();
        o = s->objects[i];
        if (hash_same(o->key, key)) {
            if (o->visiting)
                problem("DB_CYCLE", "cycle through %s", show_hash(key));
            return o;
        }
    }
    if (s->count == MAX_DEFS || world.depth == MAX_DEFS)
        unknown("content closure limit reached");
    o = allocate(1, sizeof(Object));
    s->objects[s->count++] = o;
    o->visiting = 1;
    o->key = key;
    file_name = s->path;
    o->def.name = allocate(1, sizeof(Token));
    o->def.name->line = o->def.name->column = 1;
    o->def.name->text = def_name = show_hash(key);
    location = o->def.name;
    world.chain[world.depth++] = def_name;
    decode(s, o);
    for (i = 0; i < o->form.nref; ++i) {
        Object *dep;
        location = o->form.use[i]->at;
        dep = restore(s, o->dep[i]);
        o->children[i] = dep;
        bind_ref(o, i, dep);
    }
    location = o->def.name;
    def_name = o->def.name->text;
    world.obligation = "recompute SHA3-512 identity";
    if (!hash_same(key, identify(&o->form, o->dep)))
        problem("DB_MISMATCH", "content does not match the requested key");
    world.obligation = "check stored declaration and body";
    check_definition(&o->def, NULL);
    if (s == &world.source) save_object(o);
    o->visiting = 0;
    --world.depth;
    return o;
}

void save_object(Object *o)
{
    Statement *q = row(&world.local, o->key);
    int i;
    if (more(q)) {
        if (!is(get_text(q, 0, SOURCE_BYTES), o->form.sig) ||
            !is(get_text(q, 1, SOURCE_BYTES), o->form.body) ||
            get_int(q, 2) != o->form.ntype || get_int(q, 3) != o->form.nref)
            problem("DB_MISMATCH", "conflicting content at %s", show_hash(o->key));
        finish(q);
        read_refs(&world.local, o, 1);
        return;
    }
    finish(q);
    q = statement(&world.local, "INSERT INTO objects(hash,sig,body,ntype,nref) VALUES(?,?,?,?,?)");
    set_hash(q, 1, o->key);
    set_text(q, 2, o->form.sig);
    set_text(q, 3, o->form.body);
    set_int(q, 4, o->form.ntype);
    set_int(q, 5, o->form.nref);
    change(q);
    for (i = 0; i < o->form.nref; ++i) {
        q = statement(&world.local, "INSERT INTO refs(owner,slot,target) VALUES(?,?,?)");
        set_hash(q, 1, o->key);
        set_int(q, 2, i);
        set_hash(q, 3, o->dep[i]);
        change(q);
    }
    ++world.inserted;
}
