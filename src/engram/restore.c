#include "index.h"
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

static Hash checked_key(Reader *r, Hash wanted)
{
    Hash h;
    memcpy(h.bytes, take(r, HASH_BYTES).data, HASH_BYTES);
    if (!hash_same(h, wanted))
        problem("INDEX_KEY", "wrong definition key at record offset %zu", r->pos - HASH_BYTES);
    return h;
}

/* Compare before parsing. A length or name in an artifact supplies no
   authority to allocate beyond the fields of the expected declaration. */
static char *text_field(Reader *r, const char *wanted, const char *what)
{
    Slice s = field(r);
    char *p;
    if (!is_text(s, wanted)) problem(r->code, "wrong %s", what);
    p = allocate(s.size + 1, 1);
    memcpy(p, s.data, s.size);
    return p;
}

static void read_declaration(Index *index, unsigned i, Reader *r, ContentSize *size)
{
    Object *original = index->objects[i];
    Object *o = allocate(1, sizeof(Object));
    const Canon *want = &original->form;
    const char *sig, *body;
    Slice kind, bytes;
    int j;
    o->key = checked_key(r, original->key);
    o->def.name = allocate(1, sizeof(Token));
    o->def.name->line = o->def.name->column = 1;
    o->def.name->text = def_name = show_hash(o->key);
    location = o->def.name;
    kind = field(r);
    sig = text_field(r, want->sig, "signature");
    body = text_field(r, want->body, "body");
    expect(r, (unsigned)want->ntype, "type slot count");
    expect(r, (unsigned)want->nref, "slot count");
    o->def.type = parse_field(sig);
    o->def.body = parse_field(body);
    o->form = canonical(&o->def);
    measure(size, &o->form);
    if (!is(sig, o->form.sig) || !is(body, o->form.body) ||
        o->form.ntype != want->ntype || o->form.nref != want->nref)
        problem("INDEX_DECL", "noncanonical declaration");
    o->dep = allocate((size_t)want->nref, sizeof(Hash));
    o->children = allocate((size_t)want->nref, sizeof(Object *));
    for (j = 0; j < want->nref; ++j) {
        unsigned target = read32(r);
        Object *child;
        if (!target || target > i || target != original->children[j]->ordinal)
            problem("INDEX_SLOT", "invalid dependency at slot %d", j);
        child = index->restored[target - 1];
        if (!hash_same(checked_key(r, original->dep[j]), child->key))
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
        !is_text(kind, declaration_kind(&original->def)))
        problem("INDEX_DECL", "declaration kind differs");
    check_instance(bytes, &original->def);
    check_instance(bytes, &o->def);
    index->instances[i] = bytes;
    o->ordinal = i + 1;
    index->restored[i] = o;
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
    def_count = world.count;
}
