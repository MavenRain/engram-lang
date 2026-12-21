#include "evidence.h"

#define PREFIX "engram.decode."
#define FIELD_BYTES 16384u

typedef struct {
    Buffer b;
    size_t start;
    const Metadata *expected;
    unsigned count;
} Fields;

/* Require exactly the canonical type, key, length and bytes at the
   expected position. Never take an operational setting from the file. */
static void checked(Fields *f, const char *name)
{
    if (f->count >= GG_DECODE_KEYS) unknown("decoder field count");
    if (f->expected) {
        const Metadata *m = f->expected + f->count;
        Slice raw = {f->b.data + f->start, f->b.used - f->start};
        if (!same_bytes(m->raw, raw))
            problem("DECODE_FIELD", "expected checked field '%s'", name);
        if (recording) require_bytes(m->raw, raw);
    }
    f->start = f->b.used;
    ++f->count;
}

static void word(Fields *f, const char *name, unsigned n)
{
    wire_string(&f->b, name);
    append32(&f->b, GG_U32);
    append32(&f->b, n);
    checked(f, name);
}

static void wide(Fields *f, const char *name, Nat n)
{
    wire_string(&f->b, name);
    append32(&f->b, GG_U64);
    append64(&f->b, n);
    checked(f, name);
}

static void text(Fields *f, const char *name, const char *s)
{
    wire_text(&f->b, name, s);
    checked(f, name);
}

static void bytes(Fields *f, const char *name, const unsigned char *data, size_t size)
{
    wire_array(&f->b, name, (Slice){data, size});
    checked(f, name);
}

static void digest(Fields *f, const char *name, Hash h)
{
    bytes(f, name, h.bytes, HASH_BYTES);
}

static void selection(Fields *f, MemorySet set)
{
    unsigned char raw[2048];
    Buffer b = {raw, 0, sizeof raw};
    unsigned i;
    append32(&b, set.count);
    for (i = 0; i < set.count; ++i) {
        const Memory *m = set.bag[i];
        append_text(&b, m->project);
        append_key(&b, m->revision);
        append_key(&b, digest_bytes(m->goal_bytes));
        append_key(&b, digest_bytes(m->row_bytes));
        append_key(&b, digest_bytes(m->scan_bytes));
        append_key(&b, digest_bytes(m->vectors));
    }
    bytes(f, PREFIX "bags", raw, b.used);
}

static void request(Fields *f, const Goal *goal, const Decode *d)
{
    unsigned char raw[2048];
    Buffer b = {raw, 0, sizeof raw};
    unsigned i;
    append32(&b, goal->owner);
    append32(&b, goal->unit);
    append32(&b, goal->limit);
    append_key(&b, world.symbols[goal->owner-1].value->key);
    append_text(&b, goal->name);
    append_text(&b, goal->header);
    bytes(f, PREFIX "goal", raw, b.used);
    b.used = 0;
    append32(&b, d->history.count);
    for (i = 0; i < d->history.count; ++i) append32(&b, d->history.id[i]);
    bytes(f, PREFIX "history", raw, b.used);
    word(f, PREFIX "budget", d->budget);
    wide(f, PREFIX "k", d->k);
    wide(f, PREFIX "alpha.numerator", d->alpha.n);
    wide(f, PREFIX "alpha.denominator", d->alpha.d);
}

Slice decode_fields(const GGUF *base, const Index *index, Memory *memory,
                    Predictor *p, const Decode *d, const Metadata *expected,
                    Oracle **out, int unshared)
{
    Fields f = {{allocate(FIELD_BYTES, 1), 0, FIELD_BYTES}, 0, expected, 0};
    Oracle *result;
    size_t mark;
    word(&f, PREFIX "schema", 1);
    text(&f, PREFIX "law", "exact-complete-words-v1");
    text(&f, PREFIX "compiler", "engram.finite.s7.definition.1.index.1.memory.1");
    digest(&f, PREFIX "base", index->base);
    digest(&f, PREFIX "tokenizer", base->tokenizer);
    digest(&f, PREFIX "program", index->program);
    digest(&f, PREFIX "revision", index->revision);
    digest(&f, PREFIX "space", memory->space);
    selection(&f, chosen_memory(memory, d));
    request(&f, named_goal(memory, d->name), d);
    word(&f, PREFIX "dimension", KEY_WIDTH);
    word(&f, PREFIX "ring", KEY_WIDTH);
    text(&f, PREFIX "representation", "Z[X]/(X^32+1),ascending,star=inverse,ct");
    text(&f, PREFIX "kernel", "max(0,dot)^2/(norm2.x*norm2.y)");
    text(&f, PREFIX "ties", "strictly-fewer-than-k-better");
    text(&f, PREFIX "eligibility", "known,same-root,locals,required-type");
    text(&f, PREFIX "provenance", "one-revision,distinct-origins,union-before-scan");
    text(&f, PREFIX "prompt", "memory.1,bos,header,history-ids,right=none,last.output_norm");
    text(&f, PREFIX "admissibility", "body-v1,universal,exact-whole-program-at-end");
    text(&f, PREFIX "actions", "text=3..263,end=tagged-logit-2,mix-once,score-end,fresh-residual");
    text(&f, PREFIX "bounds", "context=256,remaining=2,limb-bits=1024,check-work=64000000");
    mark = arena_mark();
    result = decode(index, memory, p, d, unshared);
    digest(&f, PREFIX "observations", result->observations);
    digest(&f, PREFIX "oracle", result->law);
    if (f.count != GG_DECODE_KEYS) unknown("incomplete decoder fields");
    if (expected && d->print) show_oracle(result);
    if (out) *out = result;
    else release_since(mark);
    return (Slice){f.b.data, f.b.used};
}
