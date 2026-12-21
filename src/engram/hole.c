#include "evidence.h"
#include <string.h>

#define COMPLETION_WORK 64000000u

/* All candidate syntax and kernel objects are private to one judgment.
   Populate the kernel's interned atoms before the first arena mark. */
void prepare_fills(void)
{
    unsigned i;
    for (i = 0; i <= DIRECTED; ++i) (void)scalar((Kind)i);
    for (i = 0; i < 256; ++i) (void)number(i);
}

Hole body_hole(const Index *index, const Goal *goal)
{
    Hole h;
    if (!goal->owner || goal->owner > (unsigned)world.count ||
        world.symbols[goal->owner-1].pinned ||
        !is(goal->name, world.symbols[goal->owner-1].name.text))
        problem("DECODE_GOAL", "expected a live body in the checked snapshot");
    h.index = index;
    h.goal = goal;
    h.remaining_checks = COMPLETION_WORK;
    h.file_size = index->stored ? 0 : strlen(index->text);
    h.count = def_count;
    h.saved = allocate((size_t)def_count, sizeof(Definition));
    memcpy(h.saved, defs, (size_t)def_count * sizeof(Definition));
    return h;
}

typedef struct {
    const Hole *hole;
    const unsigned char *bytes;
    unsigned length;
} Filling;

/* Replace exactly the original expression, including its parentheses.
   The next declaration must still start at its original suffix offset.
   A replacement followed by a line comment cannot swallow a neighbor
   and supply a second declaration in its place. */
static void file_check(const Filling *f)
{
    const Hole *h = f->hole;
    unsigned owner = h->goal->owner - 1;
    const Definition *d = &world.symbols[owner].value->def;
    size_t start = d->body_start, end = d->body_end;
    size_t size = h->file_size - (end - start) + f->length;
    const char *source = h->index->text;
    char *text;
    unsigned i;
    if (size > SOURCE_BYTES) unknown("plugged source exceeds file bound");
    text = allocate(size + 1, 1);
    memcpy(text, source, start);
    memcpy(text + start, f->bytes, f->length);
    memcpy(text + start + f->length, source + end, h->file_size - end);
    parse(text);
    if (def_count != world.count || defs[owner].body_start < start ||
        defs[owner].body_end > start + f->length)
        fail("HOLE_CONTEXT", "filling changes the surrounding program");
    for (i = 0; i < (unsigned)def_count; ++i) {
        const Definition *old = &world.symbols[i].value->def;
        size_t at = old->start;
        if (i > owner) at = at - (end - start) + f->length;
        if (defs[i].start != at || !is(defs[i].name->text, old->name->text))
            fail("HOLE_CONTEXT", "declaration boundary changed");
    }
    check_program();
}

/* Store input is an overlay. Follow each live slot by binding, even
   for equal content keys. A pin has a separate immutable closure. */
typedef struct {
    unsigned owner;
    Definition input;
    Object **live, **pins;
    unsigned char *active;
    Hash keys[MAX_DEFS];
    ContentSize size;
    unsigned count;
} Replay;

static void account(Replay *r, Object *o)
{
    unsigned i;
    for (i = 0; i < r->count; ++i) {
        charge();
        if (hash_same(o->key, r->keys[i])) return;
    }
    if (r->count == MAX_DEFS) unknown("plugged closure exceeds store bound");
    measure(&r->size, &o->form);
    r->keys[r->count++] = o->key;
}

static Object *reparse(Object *old, Token *name, const Definition *input)
{
    Object *o = allocate(1, sizeof(Object));
    if (input) o->def = *input;
    else {
        o->def.name = name;
        o->def.type = parse_field(old->form.sig);
        o->def.body = parse_field(old->form.body);
    }
    o->form = canonical(&o->def);
    if (!is(o->form.sig, old->form.sig) || o->form.ntype != old->form.ntype)
        fail("HOLE_CONTEXT", "signature changed");
    if (!input && (o->form.nref != old->form.nref || !is(o->form.body, old->form.body)))
        unknown("noncanonical checked caller");
    o->dep = allocate((size_t)o->form.nref, sizeof(Hash));
    return o;
}

static Object *pinned(Replay *r, Object *old)
{
    unsigned at = old->ordinal - 1;
    Object *o;
    int j;
    if (r->pins[at]) return r->pins[at];
    o = reparse(old, old->def.name, NULL);
    for (j = 0; j < o->form.nref; ++j)
        bind_ref(o, j, pinned(r, old->children[j]));
    o->key = identify(&o->form, o->dep);
    if (!hash_same(o->key, old->key)) unknown("changed import during replay");
    check_definition(&o->def, NULL);
    account(r, o);
    r->pins[at] = o;
    return o;
}

static Object *live(Replay *r, Symbol *s)
{
    unsigned at = (unsigned)s->id - 1;
    int chosen = at == r->owner, j;
    Object *o;
    if (r->live[at]) return r->live[at];
    if (r->active[at]) fail("REFUSE_REC", "cycle through '%s'", s->name.text);
    if (s->pinned) return pinned(r, s->value);
    r->active[at] = 1;
    o = reparse(s->value, &s->name, chosen ? &r->input : NULL);
    for (j = 0; j < o->form.nref; ++j) {
        Symbol *target;
        if (chosen) {
            Token *use = o->form.use[j]->at;
            target = lookup_name(use->text);
            if (!target) fail("NAME_UNKNOWN", "unbound name '%s'", use->text);
            if (j < o->form.ntype && s->link[j] != target)
                fail("HOLE_CONTEXT", "signature dependency changed");
        } else target = s->link[j];
        bind_ref(o, j, live(r, target));
    }
    o->key = identify(&o->form, o->dep);
    check_definition(&o->def, NULL);
    account(r, o);
    r->active[at] = 0;
    r->live[at] = o;
    return o;
}

static void store_check(const Filling *f)
{
    const Goal *goal = f->hole->goal;
    size_t size = strlen(goal->header);
    char *text = allocate(size + f->length + 1, 1);
    Replay *r;
    int i;
    memcpy(text, goal->header, size);
    memcpy(text + size, f->bytes, f->length);
    parse(text);
    if (def_count != 1 || !is(defs[0].name->text, goal->name))
        fail("HOLE_CONTEXT", "expected one body");
    r = allocate(1, sizeof(Replay));
    r->owner = goal->owner - 1;
    r->input = defs[0];
    r->live = allocate((size_t)world.count, sizeof(Object *));
    r->pins = allocate(f->hole->index->count, sizeof(Object *));
    r->active = allocate((size_t)world.count, 1);
    def_count = 0;
    for (i = 0; i < world.count; ++i) (void)live(r, &world.symbols[i]);
}

static void plug(void *data)
{
    const Filling *f = data;
    def_count = 0;
    if (memchr(f->bytes, 0, f->length)) fail("LEX_BYTE", "NUL in filling");
    if (f->hole->index->stored) store_check(f);
    else file_check(f);
}

const char *refusal(Hole *hole, const unsigned char *bytes, unsigned length)
{
    Filling f = {hole, bytes, length};
    const char *code = decide_filling(plug, &f, &hole->remaining_checks);
    if (recording) {
        event_data(EV_CANDIDATE, (Slice){bytes, length});
        event_text(EV_DECISION, code ? code : "accept");
        ++recording->fillings;
    }
    def_count = hole->count;
    memcpy(defs, hole->saved, (size_t)def_count * sizeof(Definition));
    return code;
}
