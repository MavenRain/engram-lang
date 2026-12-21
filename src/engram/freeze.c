#include "evidence.h"
#include <string.h>

/* One immutable snapshot per hash. Stores are closed before the next. */
static Sha3 history_hash;

static void revision(uint64_t seq, uint64_t tx, unsigned binding,
                     const char *action, const char *name, Hash key)
{
    unsigned char bytes[2 * NAME_BYTES + HASH_BYTES + 32];
    Buffer b = {bytes, 0, sizeof bytes};
    charge();
    append64(&b, seq);
    append64(&b, tx);
    append32(&b, binding);
    append_text(&b, action);
    append_text(&b, name);
    append_key(&b, key);
    sha3_append(&history_hash, bytes, b.used);
}

static Hash stored_world(const char *path)
{
    begin_world(path, 0, 0);
    read_world();
    world.obligation = "check frozen revisions";
    visit_revisions(NULL, revision);
    close_store(&world.local);
    diagnostic_context = NULL;
    return sha3_finish(&history_hash);
}

static Hash file_world(const char *file, Index *index, const char *text)
{
    Resolved *rows;
    int i, j;
    index->text = text;
    parse(text);
    check_program();
    rows = resolve_file();
    world.count = def_count;
    for (i = 0; i < def_count; ++i) {
        Symbol *s = &world.symbols[i];
        Object *o = allocate(1, sizeof(Object));
        s->id = i + 1;
        s->file = file;
        s->name = *defs[i].name;
        s->value = o;
        o->def = defs[i];
        o->form = rows[i].form;
        o->key = rows[i].key;
        o->dep = rows[i].dep;
        o->children = allocate((size_t)o->form.nref, sizeof(Object *));
        s->link = allocate((size_t)o->form.nref, sizeof(Symbol *));
        for (j = 0; j < o->form.nref; ++j) {
            s->link[j] = &world.symbols[rows[i].target[j]];
            o->children[j] = s->link[j]->value;
        }
    }
    return digest_bytes((Slice){(const unsigned char *)text, strlen(text)});
}

static void visit(Index *index, Object *o)
{
    int j;
    unsigned i;
    charge();
    if (o->ordinal) return;
    for (j = 0; j < o->form.nref; ++j) visit(index, o->children[j]);
    for (i = 0; i < index->count; ++i) {
        const Object *prior = index->objects[i];
        charge();
        if (!hash_same(prior->key, o->key)) continue;
        if (o->form.nref != prior->form.nref || o->form.ntype != prior->form.ntype ||
            !is(o->form.sig, prior->form.sig) || !is(o->form.body, prior->form.body))
            problem("INDEX_KEY", "inconsistent declarations for one key");
        for (j = 0; j < o->form.nref; ++j)
            if (!hash_same(prior->dep[j], o->dep[j]))
                problem("INDEX_KEY", "inconsistent dependencies at slot %d", j);
        o->ordinal = prior->ordinal;
        return;
    }
    if (index->count >= MAX_DEFS) unknown("index closure limit reached");
    index->objects[index->count++] = o;
    o->ordinal = index->count;
}

static void declaration(Buffer *b, Object *o)
{
    size_t start = open_field(b), instance;
    int j;
    location = o->def.name;
    def_name = o->def.name->text;
    append_key(b, o->key);
    append_text(b, declaration_kind(&o->def));
    append_text(b, o->form.sig);
    append_text(b, o->form.body);
    append32(b, (unsigned)o->form.ntype);
    append32(b, (unsigned)o->form.nref);
    for (j = 0; j < o->form.nref; ++j) {
        append32(b, o->children[j]->ordinal);
        append_key(b, o->dep[j]);
    }
    instance = open_field(b);
    write_instance(b, &o->def);
    (void)close_field(b, instance);
    (void)close_field(b, start);
}

static void tables(Index *index)
{
    Buffer b = {allocate(GG_TABLE_LIMIT, 1), 0, GG_TABLE_LIMIT};
    size_t start;
    unsigned i;
    int j;
    append32(&b, index->count);
    for (i = 0; i < index->count; ++i) declaration(&b, index->objects[i]);
    index->declarations = (Slice){b.data, b.used};
    start = b.used;
    index_symbols(index, &b);
    index->symbols = (Slice){b.data + start, b.used - start};
    start = b.used;
    append32(&b, (unsigned)world.count);
    for (j = 0; j < world.count; ++j) index_scopes(&b, &world.symbols[j]);
    index->scopes = (Slice){b.data + start, b.used - start};
}

static Index *new_index(int stored)
{
    Index *index = allocate(1, sizeof(Index));
    /* A combined lookup retains checked arena objects, never mutable
       binding slots or the previous compiler input. Keep one budget. */
    if (world.local.db || world.source.db) unknown("unfinished store snapshot");
    memset(&world, 0, sizeof world);
    memset(&history_hash, 0, sizeof history_hash);
    memset(defs, 0, sizeof defs);
    def_count = 0;
    diagnostic_context = NULL;
    location = NULL;
    def_name = NULL;
    index->stored = stored;
    return index;
}

static Index *finish_index(const GGUF *base, Index *index)
{
    Sha3 content = {{0}, 0}, rev = {{0}, 0};
    unsigned char source_kind = index->stored ? 1 : 0;
    int i;
    index->base = digest_bytes(base->file);
    hash_word(&content, (unsigned)world.count);
    for (i = 0; i < world.count; ++i) {
        Object *o = world.symbols[i].value;
        visit(index, o);
        sha3_append(&content, o->key.bytes, HASH_BYTES);
    }
    index->program = sha3_finish(&content);
    tables(index);
    sha3_append(&rev, &source_kind, 1);
    sha3_append(&rev, index->source.bytes, HASH_BYTES);
    sha3_append(&rev, index->symbols.data, index->symbols.size);
    sha3_append(&rev, index->scopes.data, index->scopes.size);
    index->revision = sha3_finish(&rev);
    if (recording) record_index(index);
    location = NULL;
    def_name = NULL;
    return index;
}

Index *freeze_index(const GGUF *base, const char *db, const char *file)
{
    Index *index = new_index(db != NULL);
    if (db) index->source = stored_world(db);
    else {
        file_name = file;
        index->source = file_world(file, index, read_source());
    }
    return finish_index(base, index);
}

Index *replay_file(const GGUF *base, Slice source)
{
    Index *index = new_index(0);
    char *text;
    if (source.size > SOURCE_BYTES || memchr(source.data, 0, source.size))
        problem("TARGET_SOURCE", "invalid embedded file");
    text = allocate(source.size + 1, 1);
    memcpy(text, source.data, source.size);
    index->source = file_world("embedded", index, text);
    return finish_index(base, index);
}

Index *replay_store(const GGUF *base, Hash history, Slice objects, Slice symbols)
{
    Index *index = new_index(1);
    index->source = history;
    read_snapshot(index, objects, symbols);
    finish_index(base, index);
    if (!same_bytes(objects, index->declarations) || !same_bytes(symbols, index->symbols))
        problem("TARGET_STORE", "snapshot does not round trip in dependency order");
    return index;
}
