#include "evidence.h"
#include <stdio.h>
#include <string.h>

static Slice field(Reader *r)
{
    uint32_t n = read32(r);
    return take(r, n);
}

static Reader record(Reader *r)
{
    return (Reader){field(r), 0, r->code};
}

static void end(Reader *r)
{
    if (r->pos != r->bytes.size)
        problem(r->code, "unexpected bytes after record offset %zu", r->pos);
}

static void expect(Reader *r, unsigned n, const char *what)
{
    if (read32(r) != n)
        problem(r->code, "wrong %s at record offset %zu", what, r->pos - 4);
}

static Hash key_field(Reader *r)
{
    Hash h;
    memcpy(h.bytes, take(r, HASH_BYTES).data, HASH_BYTES);
    return h;
}

static Hash checked_key(Reader *r, Hash wanted)
{
    Hash h = key_field(r);
    if (!hash_same(h, wanted))
        problem("INDEX_KEY", "wrong definition key at record offset %zu", r->pos - HASH_BYTES);
    return h;
}

/* Compare against the authoring world when available. Portable store
   replay checks syntax and its canonical encoding from first principles. */
static char *text_field(Reader *r, const char *wanted, const char *what)
{
    Slice s = field(r);
    char *p;
    if (s.size > SOURCE_BYTES || memchr(s.data, 0, s.size) || (wanted && !is_text(s, wanted)))
        problem(r->code, "wrong %s", what);
    p = allocate(s.size + 1, 1);
    memcpy(p, s.data, s.size);
    return p;
}

static void read_declaration(Index *index, unsigned i, Reader *r, ContentSize *size)
{
    Object *original = index->objects[i];
    Object *o = allocate(1, sizeof(Object));
    const Canon *want = original ? &original->form : NULL;
    unsigned ntype, nref;
    const char *sig, *body;
    Slice kind, bytes;
    int j;
    o->key = original ? checked_key(r, original->key) : key_field(r);
    o->def.name = allocate(1, sizeof(Token));
    o->def.name->line = o->def.name->column = 1;
    o->def.name->text = def_name = show_hash(o->key);
    location = o->def.name;
    kind = field(r);
    sig = text_field(r, want ? want->sig : NULL, "signature");
    body = text_field(r, want ? want->body : NULL, "body");
    if (want) {
        ntype = (unsigned)want->ntype;
        nref = (unsigned)want->nref;
        expect(r, ntype, "type slot count");
        expect(r, nref, "slot count");
    } else {
        ntype = read32(r);
        nref = read32(r);
        if (ntype > nref || nref > TOKEN_LIMIT)
            problem(r->code, "invalid portable slot count");
    }
    o->def.type = parse_field(sig);
    o->def.body = parse_field(body);
    o->form = canonical(&o->def);
    measure(size, &o->form);
    if (!is(sig, o->form.sig) || !is(body, o->form.body) ||
        (unsigned)o->form.ntype != ntype || (unsigned)o->form.nref != nref)
        problem("INDEX_DECL", "noncanonical declaration");
    o->dep = allocate(nref, sizeof(Hash));
    o->children = allocate(nref, sizeof(Object *));
    for (j = 0; j < o->form.nref; ++j) {
        unsigned target = read32(r);
        Object *child;
        if (!target || target > i || (original && target != original->children[j]->ordinal))
            problem("INDEX_SLOT", "invalid dependency at slot %d", j);
        child = index->restored[target - 1];
        if (!hash_same(checked_key(r, original ? original->dep[j] : child->key), child->key))
            problem("INDEX_SLOT", "stale dependency at slot %d", j);
        o->children[j] = child;
        bind_ref(o, j, child);
    }
    bytes = field(r);
    end(r);
    if (!hash_same(o->key, identify(&o->form, o->dep)))
        problem("INDEX_KEY", "recomputed key differs");
    check_definition(&o->def, NULL);
    if (!is_text(kind, declaration_kind(&o->def)) ||
        (original && !is_text(kind, declaration_kind(&original->def))))
        problem("INDEX_DECL", "declaration kind differs");
    if (original) check_instance(bytes, &original->def);
    check_instance(bytes, &o->def);
    index->instances[i] = bytes;
    o->ordinal = i + 1;
    index->restored[i] = o;
}

static unsigned display_position(Reader *r)
{
    unsigned n = read32(r);
    if (!n || n > SOURCE_BYTES + 1) problem(r->code, "invalid display position");
    return n;
}

/* Recreate the active graph, never a writable database. The digest of
   the already checked revision history is part of the trusted receipt.
   All syntax, edges, observations and obligations are checked here. */
static void snapshot_binding(Index *index, Reader *r, unsigned objects, unsigned count)
{
    Symbol *s = &world.symbols[world.count];
    unsigned id, unit, links, locations, i;
    unsigned char *spans;
    char *file = allocate(16, 1);
    s->id = world.count + 1;
    expect(r, (unsigned)s->id, "binding ID");
    id = read32(r);
    if (!id || id > objects) problem(r->code, "invalid object ID");
    s->value = index->restored[id - 1];
    (void)checked_key(r, s->value->key);
    id = read32(r);
    if (id > 1) problem(r->code, "invalid pin flag");
    s->pinned = (int)id;
    s->name.text = text_field(r, NULL, "binding name");
    if (strlen(s->name.text) > NAME_BYTES || !identifier(s->name.text) ||
        lookup_name(s->name.text))
        problem(r->code, "invalid or duplicate binding name");
    unit = read32(r);
    if (unit > count || (s->pinned ? unit != 0 : unit == 0))
        problem(r->code, "invalid logical file ID");
    snprintf(file, 16, "unit%u", unit);
    s->file = file;
    s->name.line = display_position(r);
    s->name.column = display_position(r);
    expect(r, s->pinned ? 0 : count, "scope");
    links = s->pinned ? 0 : (unsigned)s->value->form.nref;
    expect(r, links, "live slot count");
    s->link = allocate(links, sizeof(Symbol *));
    for (i = 0; i < links; ++i) {
        id = read32(r);
        if (!id || id > count) problem("INDEX_SLOT", "binding ID out of range");
        s->link[i] = &world.symbols[id - 1];
    }
    locations = s->pinned ? 0 : (unsigned)s->value->form.nloc;
    expect(r, locations, "display coordinate count");
    spans = allocate(locations, 8);
    for (i = 0; i < locations * 2; ++i) {
        unsigned n = display_position(r);
        /* The store keeps big-endian coordinates. */
        spans[4*i] = (unsigned char)(n >> 24);
        spans[4*i+1] = (unsigned char)(n >> 16);
        spans[4*i+2] = (unsigned char)(n >> 8);
        spans[4*i+3] = (unsigned char)n;
    }
    s->spans = spans;
    s->span_bytes = (int)(8 * locations);
    end(r);
    ++world.count;
}

void read_snapshot(Index *index, Slice objects, Slice symbols)
{
    Reader decl = {objects, 0, "INDEX_DECL"};
    Reader bindings = {symbols, 0, "INDEX_SYMBOL"};
    ContentSize size = {0, 0};
    unsigned n = read32(&decl), count = read32(&bindings), i;
    if (n > MAX_DEFS || count > MAX_DEFS || objects.size > GG_TABLE_LIMIT ||
        symbols.size > GG_TABLE_LIMIT - objects.size)
        problem("TARGET_STORE", "oversized snapshot");
    for (i = 0; i < n; ++i) {
        Reader row = record(&decl);
        read_declaration(index, i, &row, &size);
        /* Number anew by visiting the actual roots and their slots. */
        index->restored[i]->ordinal = 0;
    }
    end(&decl);
    def_name = NULL;
    location = NULL;
    for (i = 0; i < count; ++i) {
        Reader row = record(&bindings);
        snapshot_binding(index, &row, n, count);
    }
    end(&bindings);
    for (i = 0; i < count; ++i) {
        Symbol *s = &world.symbols[i];
        int j;
        if (s->pinned) continue;
        for (j = 0; j < s->value->form.nref; ++j)
            if (!hash_same(s->link[j]->value->key, s->value->dep[j]))
                problem("INDEX_SLOT", "stale link at '%s' slot %d", s->name.text, j);
    }
}

static void read_symbol(Index *index, int i, Reader *r)
{
    Symbol *s = &world.symbols[i];
    FrozenBinding *binding = &index->bindings[i];
    unsigned object;
    Token *name;
    int links, j;
    expect(r, (unsigned)s->id, "binding ID");
    object = read32(r);
    if (!object || object > index->count || object != s->value->ordinal)
        problem("INDEX_SYMBOL", "unexpected object for '%s'", s->name.text);
    (void)checked_key(r, index->restored[object - 1]->key);
    binding->value = index->restored[object - 1];
    binding->pinned = read32(r);
    if (binding->pinned != (unsigned)s->pinned) problem("INDEX_SYMBOL", "wrong pin");
    name = allocate(1, sizeof(Token));
    name->text = text_field(r, s->name.text, "binding name");
    binding->unit = read32(r);
    if (binding->unit != index->units[i]) problem("INDEX_SYMBOL", "wrong file");
    name->line = read32(r);
    name->column = read32(r);
    if (name->line != s->name.line || name->column != s->name.column)
        problem("INDEX_SYMBOL", "wrong position for '%s'", name->text);
    binding->limit = read32(r);
    if (binding->limit != scope_limit(index, s)) problem("INDEX_SYMBOL", "wrong scope limit");
    links = s->pinned ? 0 : s->value->form.nref;
    expect(r, (unsigned)links, "live link count");
    binding->links = (Slice){r->bytes.data + r->pos, (size_t)links * 4};
    for (j = 0; j < links; ++j) {
        unsigned id = read32(r);
        if (!id || id > scope_limit(index, s) || id != (unsigned)s->link[j]->id ||
            !hash_same(world.symbols[id - 1].value->key, s->value->dep[j]))
            problem("INDEX_SLOT", "wrong live link for '%s' slot %d", name->text, j);
    }
    j = s->pinned ? 0 : s->value->form.nloc;
    expect(r, (unsigned)j, "location count");
    /* The full symbol comparison below also covers each coordinate. */
    binding->positions = take(r, (size_t)j * 8);
    end(r);
    defs[i] = binding->value->def;
    defs[i].name = name;
}

/* The trusted traversal fixes the exact event sequence. Bound every
   view used by queries to its record and the restored syntax. */
static void read_scope(FrozenBinding *binding, unsigned id, Reader *r)
{
    unsigned i, total, last = 0, locations = (unsigned)binding->value->form.nloc;
    expect(r, id, "scope owner");
    binding->events = take(r, r->bytes.size - r->pos);
    *r = (Reader){binding->events, 0, "INDEX_SCOPE"};
    total = read32(r);
    if (total > locations) problem("INDEX_SCOPE", "too many local events");
    for (i = 0; i < total; ++i) {
        unsigned tag = read32(r);
        unsigned at = read32(r);
        unsigned parent = read32(r);
        Slice name = field(r);
        if (!tag || tag > 6 || at <= last || at > locations || parent >= at ||
            name.size > NAME_BYTES || (tag == 6 ? name.size || !parent : !name.size))
            problem("INDEX_SCOPE", "invalid local event %u for binding %u", i, id);
        last = at;
    }
    end(r);
}

void restore_index(Index *index, Slice objects, Slice symbols, Slice scopes)
{
    Reader declarations = {objects, 0, "INDEX_DECL"};
    Reader bindings = {symbols, 0, "INDEX_SYMBOL"};
    Reader locals = {scopes, 0, "INDEX_SCOPE"};
    ContentSize size = {0, 0};
    unsigned i;
    int j;
    def_count = 0;
    expect(&declarations, index->count, "object count");
    for (i = 0; i < index->count; ++i) {
        Reader row = record(&declarations);
        read_declaration(index, i, &row, &size);
    }
    end(&declarations);
    location = NULL;
    def_name = NULL;
    expect(&bindings, (unsigned)world.count, "symbol count");
    for (j = 0; j < world.count; ++j) {
        Reader row = record(&bindings);
        read_symbol(index, j, &row);
    }
    end(&bindings);
    if (!same_bytes(objects, index->declarations))
        problem("INDEX_DECL", "different checked declaration table");
    if (!same_bytes(symbols, index->symbols))
        problem("INDEX_SYMBOL", "different binding positions");
    if (!same_bytes(scopes, index->scopes))
        problem("INDEX_SCOPE", "different local declarations or use relations");
    expect(&locals, (unsigned)world.count, "scope count");
    for (j = 0; j < world.count; ++j) {
        Reader row = record(&locals);
        read_scope(&index->bindings[j], (unsigned)j + 1, &row);
    }
    end(&locals);
    if (recording) record_restored(index);
    def_count = world.count;
}
