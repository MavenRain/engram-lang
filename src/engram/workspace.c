#include "store.h"
#include <string.h>

#define FILE_LIMIT 4096
#define SPAN_LIMIT (TOKEN_LIMIT * 24)

Symbol *lookup_name(const char *name)
{
    int i;
    for (i = 0; i < world.count; ++i) {
        charge();
        if (is(name, world.symbols[i].name.text)) return &world.symbols[i];
    }
    return NULL;
}

Symbol *require_name(const char *name)
{
    Symbol *s = lookup_name(name);
    if (!s) problem("DB_NAME", "no binding for '%s'", name);
    return s;
}

static void valid_name(const char *name)
{
    if (!identifier(name)) problem("DB_NAME", "invalid or reserved name '%s'", name);
}

static Symbol *extend_world(const char *name)
{
    Symbol *s;
    valid_name(name);
    if (world.count == MAX_DEFS) unknown("binding limit reached");
    s = &world.symbols[world.count++];
    s->id = world.count;
    s->name.text = name;
    s->name.line = s->name.column = 1;
    return s;
}

static void focus(Symbol *s)
{
    world.at = s;
    file_name = s->file;
    location = &s->name;
    def_name = s->name.text;
}

static void validate_file(const char *path)
{
    const char *p;
    if (!*path || strlen(path) > FILE_LIMIT) problem("DB_ENCODING", "invalid display path");
    for (p = path; *p; ++p)
        if ((unsigned char)*p < 32 || *p == 127)
            problem("DB_ENCODING", "control byte in display path");
}

/* Coordinates are diagnostics only. Keep them in occurrence order,
   outside the object so even aliases can have different spans. */
static unsigned coordinate(const unsigned char *p)
{
    unsigned n = ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) |
                 ((unsigned)p[2] << 8) | p[3];
    if (!n || n > SOURCE_BYTES + 1) problem("DB_ENCODING", "invalid source position");
    return n;
}

static void encode(unsigned char *p, unsigned n)
{
    p[0] = (unsigned char)(n >> 24);
    p[1] = (unsigned char)(n >> 16);
    p[2] = (unsigned char)(n >> 8);
    p[3] = (unsigned char)n;
}

static void locate(Symbol *s)
{
    Canon *c = &s->value->form;
    int i;
    if (s->span_bytes != (s->pinned ? 0 : 8 * c->nloc))
        problem("DB_ENCODING", "source position count differs");
    if (s->pinned) return;
    for (i = 0; i < c->nloc; ++i) {
        c->loc[i]->line = coordinate(s->spans + 8*i);
        c->loc[i]->column = coordinate(s->spans + 8*i + 4);
    }
}

static void save_spans(Symbol *s, Definition *d, const char *file)
{
    Canon *c = &s->value->form;
    int i, size = c->nloc * 8;
    unsigned char *buf;
    if (size > SPAN_LIMIT) unknown("source position limit reached");
    buf = allocate((size_t)size, 1);
    for (i = 0; i < c->nloc; ++i) {
        encode(buf + 8*i, c->loc[i]->line);
        encode(buf + 8*i + 4, c->loc[i]->column);
    }
    s->metadata = !s->old || !is(s->file, file) || s->name.line != d->name->line ||
                  s->name.column != d->name->column || s->span_bytes != size ||
                  memcmp(s->spans, buf, (size_t)size) != 0;
    s->spans = buf;
    s->span_bytes = size;
    s->name = *d->name;
    s->file = file;
}

static void latest(int id, const char *name, Hash key)
{
    Statement *q = statement(&world.local,
        "SELECT after_name,hash FROM history WHERE binding=? ORDER BY seq DESC LIMIT 1");
    set_int(q, 1, id);
    if (!more(q) || !is(name, get_text(q, 0, NAME_BYTES)) || !hash_same(key, get_hash(q, 1)))
        problem("DB_HISTORY", "binding disagrees with its last revision");
    finish(q);
}

#define BINDINGS "SELECT id,name,hash,pinned,file,line,col,spans FROM bindings "

static void read_binding(Statement *q, Symbol *s)
{
    Hash key;
    s->file = get_text(q, 4, FILE_LIMIT);
    validate_file(s->file);
    s->name.line = (unsigned)bounded(q, 5, 1, SOURCE_BYTES + 1);
    s->name.column = (unsigned)bounded(q, 6, 1, SOURCE_BYTES + 1);
    s->pinned = bounded(q, 3, 0, 1);
    s->spans = get_bytes(q, 7, SPAN_LIMIT, &s->span_bytes);
    key = get_hash(q, 2);
    focus(s);
    latest(s->id, s->name.text, key);
    s->value = s->old = restore(&world.local, key);
    focus(s);
    locate(s);
}

static void read_slots(Statement *q, Symbol *s, int limit)
{
    int j, n = s->pinned ? 0 : s->old->form.nref;
    world.obligation = "check live reference slots";
    focus(s);
    /* Another binding may share exactly this syntax. */
    locate(s);
    s->link = allocate((size_t)n, sizeof(Symbol *));
    for (j = 0; j < n; ++j) {
        location = s->old->form.use[j]->at;
        if (!more(q) || get_int(q, 0) != s->id || get_int(q, 1) != j)
            problem("DB_LINK", "missing live slot %d", j);
        s->link[j] = &world.symbols[bounded(q, 2, 1, limit)-1];
    }
}

static void check_slot(Symbol *s, int j, Hash actual)
{
    if (!hash_same(s->old->dep[j], actual)) {
        focus(s);
        locate(s);
        location = s->old->form.use[j]->at;
        world.obligation = "match live link to checked content";
        problem("DB_LINK", "stale reference in slot %d", j);
    }
}

void read_world(void)
{
    int i, j;
    Statement *q = statement(&world.local, BINDINGS "ORDER BY id");
    while (more(q)) {
        const char *name = get_text(q, 1, NAME_BYTES);
        if (get_int(q, 0) != world.count + 1 || lookup_name(name))
            problem("DB_ENCODING", "noncanonical binding table");
        read_binding(q, extend_world(name));
    }
    finish(q);
    q = statement(&world.local, "SELECT owner,slot,target FROM links ORDER BY owner,slot");
    for (i = 0; i < world.count; ++i) {
        Symbol *s = &world.symbols[i];
        read_slots(q, s, world.count);
        if (!s->pinned)
            for (j = 0; j < s->old->form.nref; ++j)
                check_slot(s, j, s->link[j]->old->key);
    }
    if (more(q)) problem("DB_LINK", "extra live reference");
    finish(q);
    world.at = NULL;
    location = NULL;
    def_name = NULL;
    file_name = world.local.path;
}

/* A rename follows only indexed outgoing slots. It never enumerates
   bindings, scans a reverse edge, or validates an unrelated caller. */
static void forward(Symbol *s, Symbol *parent, int slot)
{
    int j, id = (int)(s - world.symbols) + 1;
    Statement *q;
    if (s->id) {
        if (parent) check_slot(parent, slot, s->old->key);
        return;
    }
    q = statement(&world.local, BINDINGS "WHERE id=?");
    set_int(q, 1, id);
    if (!more(q)) problem("DB_LINK", "missing binding for slot %d", slot);
    if (parent) check_slot(parent, slot, get_hash(q, 2));
    s->id = id;
    s->name.text = get_text(q, 1, NAME_BYTES);
    valid_name(s->name.text);
    ++world.count;
    read_binding(q, s);
    finish(q);
    q = statement(&world.local, "SELECT owner,slot,target FROM links WHERE owner=? ORDER BY slot");
    set_int(q, 1, id);
    read_slots(q, s, MAX_DEFS);
    if (more(q)) problem("DB_LINK", "extra live reference");
    finish(q);
    if (!s->pinned) {
        world.chain[world.depth++] = s->name.text;
        for (j = 0; j < s->old->form.nref; ++j)
            forward(s->link[j], s, j);
        --world.depth;
    }
}

static void persist(Symbol *s, const char *action)
{
    Statement *q;
    int i;
    world.obligation = "store binding and history";
    q = statement(&world.local, "INSERT INTO bindings(id,name,hash,pinned,file,line,col,spans)"
        " VALUES(?,?,?,?,?,?,?,?) ON CONFLICT(id) DO UPDATE SET hash=excluded.hash,"
        "pinned=excluded.pinned,file=excluded.file,line=excluded.line,"
        "col=excluded.col,spans=excluded.spans");
    set_int(q, 1, s->id);
    set_text(q, 2, s->name.text);
    set_hash(q, 3, s->value->key);
    set_int(q, 4, s->pinned);
    set_text(q, 5, s->file);
    set_int(q, 6, s->name.line);
    set_int(q, 7, s->name.column);
    set_blob(q, 8, s->spans, s->span_bytes);
    change(q);
    if (s->relink) {
        q = statement(&world.local, "DELETE FROM links WHERE owner=?");
        set_int(q, 1, s->id);
        change(q);
        for (i = 0; i < s->value->form.nref; ++i) {
            q = statement(&world.local, "INSERT INTO links(owner,slot,target) VALUES(?,?,?)");
            set_int(q, 1, s->id);
            set_int(q, 2, i);
            set_int(q, 3, s->link[i]->id);
            change(q);
        }
    }
    history(s->id, action, s->old ? s->name.text : NULL, s->name.text,
            s->old ? &s->old->key : NULL, s->value->key);
}

void import_object(const char *path, const char *text, const char *name)
{
    Hash key = parse_hash(text);
    Symbol *s;
    Object *root;
    valid_name(name);
    open_store(&world.source, path, 0, 0);
    /* An independent cache forces validation even for shared keys. */
    root = restore(&world.source, key);
    close_store(&world.source);
    file_name = world.local.path;
    def_name = name;
    location = NULL;
    world.obligation = "bind imported hash";
    s = lookup_name(name);
    if (s) {
        if (!hash_same(s->old->key, key))
            problem("DB_CONFLICT", "binding '%s' already identifies different content", name);
        return;
    }
    s = extend_world(name);
    s->pinned = 1;
    s->file = "import";
    s->spans = (const unsigned char *)"";
    s->value = root;
    persist(s, "import");
}

static void resolve_input(Symbol *s, Definition *d, const char *file)
{
    Symbol **links;
    Object *o = allocate(1, sizeof(Object));
    int j;
    file_name = file;
    world.at = s;
    def_name = d->name->text;
    location = d->name;
    world.obligation = "resolve ordered input";
    o->def = *d;
    o->form = canonical(d);
    s->value = o;
    save_spans(s, d, file);
    links = allocate((size_t)o->form.nref, sizeof(Symbol *));
    s->relink = !s->old || s->pinned || s->old->form.nref != o->form.nref;
    for (j = 0; j < o->form.nref; ++j) {
        Symbol *target;
        location = o->form.use[j]->at;
        target = lookup_name(location->text);
        if (target && target->input >= s->input)
            fail("REFUSE_REC", "'%s' needs an earlier definition", location->text);
        links[j] = target;
        if (!s->relink && s->link[j] != target) s->relink = 1;
    }
    s->link = links;
    s->pinned = 0;
}

static int changed(Symbol *s)
{
    return !s->old || !hash_same(s->old->key, s->value->key);
}

/* Re-resolve a stored caller through its stable binding slots. No
   source names are searched. Do this only after all inputs finish. */
static Object *revision(Symbol *s)
{
    Object *o;
    Token *missing = NULL;
    int i;
    if (s->input) {
        o = s->value;
    } else {
        o = allocate(1, sizeof(Object));
        o->def.name = &s->name;
        /* A twin binding can share the old Object. Parse a private
           copy, as decode does, so that bind_ref writes only here. */
        o->def.type = parse_field(s->old->form.sig);
        o->def.body = parse_field(s->old->form.body);
        o->form = canonical(&o->def);
        s->value = o;
        locate(s);
    }
    o->dep = allocate((size_t)o->form.nref, sizeof(Hash));
    for (i = 0; i < o->form.nref; ++i) {
        if (s->link[i])
            bind_ref(o, i, s->link[i]->value);
        else if (!missing)
            missing = o->form.use[i]->at;
    }
    if (missing) {
        /* Only the kernel knows the expected sort at this occurrence.
           Do not hash, cache or publish an unresolved definition. */
        world.obligation = o->form.sig;
        check_definition(&o->def, NULL);
        location = missing;
        fail("NAME_UNKNOWN", "unbound name '%s'", missing->text);
    }
    o->key = identify(&o->form, o->dep);
    return o;
}

static void recheck(Symbol *s)
{
    Object *o;
    Box *signature = NULL;
    if (!s->input && !s->cause) {
        ++world.reused;
        return;
    }
    o = revision(s);
    if (!changed(s)) {
        /* Compare the bytes too. A conflicting row never authorizes reuse. */
        save_object(o);
        s->value = s->old;
        ++world.reused;
        if (s->relink || s->metadata) persist(s, s->relink ? "relink" : "display");
        return;
    }
    if (s->old && same_signature(s->old, o)) {
        signature = s->old->def.signature;
        if (signature) ++world.signatures;
    }
    world.obligation = o->form.sig;
    check_definition(&o->def, signature);
    ++world.checked;
    if (s->cause) ++world.affected;
    save_object(o);
    persist(s, !s->old ? "add" : s->input ? "edit" : "propagate");
}

static void visit(Symbol *s)
{
    int i;
    if (s->state == 2) return;
    focus(s);
    world.obligation = "order update dependencies";
    if (s->state == 1)
        fail("REFUSE_REC", "cycle through '%s'", s->name.text);
    s->state = 1;
    world.chain[world.depth++] = s->name.text;
    if (!s->pinned) {
        for (i = 0; i < s->value->form.nref; ++i) {
            Symbol *dep = s->link[i];
            if (!dep) continue;
            visit(dep);
            if (!s->cause && changed(dep)) s->cause = dep;
        }
    }
    --world.depth;
    focus(s);
    recheck(s);
    s->state = 2;
}

/* Never publish a snapshot whose hidden import closure would exceed
   the bound on reopen. Count the union of reachable content keys. */
static Object *live[MAX_DEFS];
static int live_count;
static ContentSize live_size;

static void include(Object *o, int pinned)
{
    int i;
    for (i = 0; i < live_count; ++i) {
        charge();
        if (hash_same(live[i]->key, o->key)) break;
    }
    if (i == live_count) {
        if (live_count == MAX_DEFS) unknown("live content limit reached");
        measure(&live_size, &o->form);
        live[live_count++] = o;
    }
    if (!pinned || o->retained) return;
    o->retained = 1;
    for (i = 0; i < o->form.nref; ++i)
        include(o->children[i], 1);
}

void edit_world(const char *file, const char *imported)
{
    int i;
    if (file) {
        Symbol **input;
        file_name = file;
        location = NULL;
        def_name = NULL;
        world.obligation = "parse whole input";
        validate_file(file);
        parse(read_source());
        input = allocate((size_t)def_count, sizeof(Symbol *));
        for (i = 0; i < def_count; ++i) {
            const char *name = defs[i].name->text;
            Symbol *s = lookup_name(name);
            location = defs[i].name;
            def_name = name;
            if (imported && is(imported, name))
                problem("DB_CONFLICT", "input replaces the imported name");
            if (!s) s = extend_world(name);
            s->input = i+1;
            input[i] = s;
        }
        for (i = 0; i < def_count; ++i)
            resolve_input(input[i], &defs[i], file);
        /* Database references must never fall back to an input name. */
        def_count = 0;
        for (i = 0; i < world.count; ++i) visit(&world.symbols[i]);
    }
    world.obligation = "bound live closure";
    world.at = NULL;
    for (i = 0; i < world.count; ++i)
        include(world.symbols[i].value, world.symbols[i].pinned);
}

void rename_binding(const char *old, const char *name)
{
    Statement *q;
    Hash key;
    int id;
    valid_name(old);
    valid_name(name);
    def_name = old;
    world.obligation = "rename binding";
    q = statement(&world.local, "SELECT id,hash FROM bindings WHERE name=?");
    set_text(q, 1, old);
    if (!more(q)) problem("DB_NAME", "unknown name '%s'", old);
    id = bounded(q, 0, 1, MAX_DEFS);
    key = get_hash(q, 1);
    finish(q);
    forward(&world.symbols[id-1], NULL, 0);
    world.at = NULL;
    file_name = world.local.path;
    if (is(old, name)) return;
    def_name = old;
    location = NULL;
    world.obligation = "rename binding";
    q = statement(&world.local, "SELECT id FROM bindings WHERE name=?");
    set_text(q, 1, name);
    if (more(q)) problem("DB_CONFLICT", "name '%s' is already bound", name);
    finish(q);
    q = statement(&world.local, "UPDATE bindings SET name=? WHERE id=?");
    set_text(q, 1, name);
    set_int(q, 2, id);
    change(q);
    history(id, "rename", old, name, &key, key);
}
