#include "memory.h"
#include <string.h>

#define PREFIX "engram.memory."
#define RENDER "rhs-v1,live-slots,bos=1,byte+3,prefer-tail,right=none,context=256"
#define FORWARD "llama-f32-32x1-v1,f64-rn-separate-v1,rope=10000,mass=16777216,eos=2"
#define LAYER "last.output_norm"
#define TIES "nearest-half-away"
#define POLICY "live-v1,typed-prefix,one-revision,exact-scan,all-boundary-ties"

static Hash space_id(Hash base, Hash tokenizer)
{
    unsigned char raw[1024];
    Buffer b = {raw, 0, sizeof raw};
    append_text(&b, "engram.feature");
    append32(&b, 1);
    append_key(&b, base);
    append_key(&b, tokenizer);
    append_text(&b, RENDER);
    append_text(&b, FORWARD);
    append_text(&b, LAYER);
    append32(&b, KEY_WIDTH);
    append32(&b, KEY_SCALE);
    append_text(&b, TIES);
    append32(&b, KEY_LIMIT);
    return digest_bytes((Slice){b.data, b.used});
}

/* Prefix length refers to the action sequence of this owner. Thus
   previous labels recover the exact history without a second copy. */
void freeze_memory(Memory *m, Hash base, Hash tokenizer)
{
    unsigned i, j;
    size_t start;
    size_t cap = 12 + (size_t)m->goal_count * (28 + CONTEXT) +
                 (size_t)m->count * 104;
    Buffer meta = {allocate(cap, 1), 0, cap};
    size_t bytes = (size_t)m->present * KEY_WIDTH * 4;
    Buffer keys = {allocate(bytes, 1), 0, bytes};
    m->space = space_id(base, tokenizer);
    append32(&meta, m->goal_count);
    for (i = 0; i < m->goal_count; ++i) {
        const Goal *g = &m->goals[i];
        size_t pos = open_field(&meta);
        append32(&meta, g->owner);
        append32(&meta, g->unit);
        append32(&meta, g->limit);
        append32(&meta, g->first + 1);
        append32(&meta, g->count);
        append_text(&meta, g->header);
        (void)close_field(&meta, pos);
    }
    m->goal_bytes = (Slice){meta.data, meta.used};
    start = meta.used;
    append32(&meta, m->count);
    for (i = 0; i < m->count; ++i) {
        const Occurrence *r = &m->rows[i];
        append32(&meta, r->goal->owner);
        append32(&meta, r->prefix);
        append32(&meta, r->descriptor.known);
        append32(&meta, r->descriptor.locals);
        append32(&meta, r->descriptor.fragment);
        append32(&meta, r->label.end);
        append32(&meta, r->label.token);
        append32(&meta, r->slot);
        append32(&meta, r->key.norm);
        append_key(&meta, r->forecast);
        if (r->slot)
            for (j = 0; j < KEY_WIDTH; ++j)
                append32(&keys, (uint32_t)r->key.part[j]);
    }
    m->row_bytes = (Slice){meta.data + start, meta.used - start};
    start = meta.used;
    append32(&meta, m->present);
    for (i = 0; i < m->present; ++i) append32(&meta, m->scan[i] + 1);
    m->scan_bytes = (Slice){meta.data + start, meta.used - start};
    if (keys.used != bytes) unknown("key tensor measure disagrees with rows");
    m->vectors = (Slice){keys.data, bytes};
}

static void word(Buffer *b, const char *name, uint32_t x)
{
    wire_string(b, name);
    append32(b, GG_U32);
    append32(b, x);
}

void encode_memory(Buffer *b, const Memory *m)
{
    word(b, PREFIX "schema", 1);
    wire_text(b, PREFIX "project", m->project);
    wire_array(b, PREFIX "revision", (Slice){m->revision.bytes, HASH_BYTES});
    wire_array(b, PREFIX "space", (Slice){m->space.bytes, HASH_BYTES});
    wire_text(b, PREFIX "render", RENDER);
    wire_text(b, PREFIX "forward", FORWARD);
    wire_text(b, PREFIX "layer", LAYER);
    word(b, PREFIX "dimension", KEY_WIDTH);
    word(b, PREFIX "scale", KEY_SCALE);
    wire_text(b, PREFIX "round", TIES);
    word(b, PREFIX "limit", KEY_LIMIT);
    word(b, PREFIX "ring", KEY_WIDTH);
    wire_text(b, PREFIX "policy", POLICY);
    word(b, PREFIX "count", m->count);
    word(b, PREFIX "present", m->present);
    wire_text(b, PREFIX "tensor", m->present ? GG_KEY_NAME : "none");
    wire_array(b, PREFIX "goals", m->goal_bytes);
    wire_array(b, PREFIX "rows", m->row_bytes);
    wire_array(b, PREFIX "scan", m->scan_bytes);
}

void encode_keys(Buffer *b, const Memory *m, const char *name, size_t offset)
{
    wire_string(b, name);
    append32(b, 2);
    append64(b, KEY_WIDTH);
    append64(b, m->present);
    append32(b, 26);
    append64(b, offset);
}

static Slice field(const Metadata *entry, const char *name, uint32_t kind)
{
    if (!is(entry->name, name) || entry->tag != kind ||
        (kind == GG_ARRAY && entry->element != GG_U8))
        problem("MEMORY_SCHEMA", "expected '%s' with its declared type", name);
    return entry->value;
}

static void check_word(const Metadata *entry, const char *name,
                       uint32_t n, const char *code)
{
    if (little32(field(entry, name, GG_U32).data) != n)
        problem(code, "unexpected value for '%s'", name);
}

static void check_text(const Metadata *entry, const char *name,
                       const char *text, const char *code)
{
    if (!is_text(field(entry, name, GG_STRING), text))
        problem(code, "unexpected value for '%s'", name);
}

void read_memory_rows(Memory *m, Slice rows, Slice scan, Slice keys)
{
    Reader r = {rows, 0, "MEMORY_ROW"}, s = {scan, 0, "MEMORY_SCAN"};
    Reader k = {keys, 0, "MEMORY_KEY"};
    unsigned i, slot = 0;
    if (read32(&r) != m->count || read32(&s) != m->present)
        problem("MEMORY_COUNT", "row or scan length disagrees with checked world");
    for (i = 0; i < m->count; ++i) {
        Occurrence *row = &m->rows[i];
        unsigned tag, token, index, norm;
        if (read32(&r) != row->goal->owner || read32(&r) != row->prefix)
            problem("MEMORY_ORIGIN", "wrong occurrence at row %u", i+1);
        if (read32(&r) != row->descriptor.known || read32(&r) != row->descriptor.locals ||
            read32(&r) != row->descriptor.fragment)
            problem("MEMORY_SITE", "wrong prefix descriptor at row %u", i+1);
        tag = read32(&r);
        token = read32(&r);
        if (tag != row->label.end || token != row->label.token)
            problem("MEMORY_LABEL", "wrong next action at row %u", i+1);
        row->label = (Action){tag, token};
        index = read32(&r);
        norm = read32(&r);
        if (index != row->slot) problem("MEMORY_SLOT", "wrong key slot at row %u", i+1);
        if (norm != row->key.norm) problem("MEMORY_NORM", "wrong norm at row %u", i+1);
        if (!same_bytes(take(&r, HASH_BYTES), (Slice){row->forecast.bytes, HASH_BYTES}))
            problem("MEMORY_FORECAST", "wrong predictor output at row %u", i+1);
        if (index) {
            IntegerKey key = {0};
            unsigned j;
            uint32_t id = read32(&s);
            if (id != i+1 || index != slot+1 || slot >= m->present)
                problem("MEMORY_SCAN", "wrong scan order at row %u", i+1);
            m->scan[slot++] = id-1;
            key.dimension = KEY_WIDTH;
            for (j = 0; j < KEY_WIDTH; ++j) {
                int64_t x = read32(&k);
                if (x > INT32_MAX) x -= INT64_C(4294967296);
                if (x < -KEY_LIMIT || x > KEY_LIMIT)
                    problem("MEMORY_RANGE", "coordinate out of range at row %u", i+1);
                if (x != row->key.part[j])
                    problem("MEMORY_KEY", "wrong coordinate %u at row %u", j, i+1);
                key.part[j] = (int32_t)x;
            }
            key.norm = squared_norm(&key);
            if (!key.norm || key.norm != norm)
                problem("MEMORY_NORM", "invalid key norm at row %u", i+1);
            row->key = key;
        }
    }
    if (r.pos != rows.size || s.pos != scan.size || k.pos != keys.size || slot != m->present ||
        !same_bytes(rows, m->row_bytes) || !same_bytes(scan, m->scan_bytes) ||
        !same_bytes(keys, m->vectors))
        problem("MEMORY_SIZE", "inconsistent memory table or tensor extent");
}

void verify_memory(const GGUF *base, const GGUF *pack, Memory *m)
{
    const Metadata *h = pack->meta + base->nmeta + GG_INDEX_KEYS;
    Slice keys = {NULL, 0};
    check_word(h, PREFIX "schema", 1, "MEMORY_SCHEMA");
    check_text(h+1, PREFIX "project", m->project, "MEMORY_PROJECT");
    if (!same_bytes(field(h+2, PREFIX "revision", GG_ARRAY), (Slice){m->revision.bytes, HASH_BYTES}))
        problem("MEMORY_REVISION", "stale memory revision");
    if (!same_bytes(field(h+3, PREFIX "space", GG_ARRAY), (Slice){m->space.bytes, HASH_BYTES}))
        problem("MEMORY_SPACE", "wrong feature space");
    check_text(h+4, PREFIX "render", RENDER, "MEMORY_SPACE");
    check_text(h+5, PREFIX "forward", FORWARD, "MEMORY_SPACE");
    check_text(h+6, PREFIX "layer", LAYER, "MEMORY_SPACE");
    check_word(h+7, PREFIX "dimension", KEY_WIDTH, "MEMORY_SPACE");
    check_word(h+8, PREFIX "scale", KEY_SCALE, "MEMORY_SCALE");
    check_text(h+9, PREFIX "round", TIES, "MEMORY_SCALE");
    check_word(h+10, PREFIX "limit", KEY_LIMIT, "MEMORY_SPACE");
    check_word(h+11, PREFIX "ring", KEY_WIDTH, "MEMORY_SPACE");
    check_text(h+12, PREFIX "policy", POLICY, "MEMORY_POLICY");
    check_word(h+13, PREFIX "count", m->count, "MEMORY_COUNT");
    check_word(h+14, PREFIX "present", m->present, "MEMORY_COUNT");
    check_text(h+15, PREFIX "tensor", m->present ? GG_KEY_NAME : "none", "MEMORY_TENSOR");
    if (!same_bytes(field(h+16, PREFIX "goals", GG_ARRAY), m->goal_bytes))
        problem("MEMORY_SITE", "declaration order, context or occurrence span differs");
    if (pack->ntensor != GG_WEIGHTS + (m->present ? 1u : 0u))
        problem("MEMORY_TENSOR", "wrong number of key tensors");
    if (m->present) {
        const Tensor *t = &pack->tensor[GG_WEIGHTS];
        if (t->rank != 2 || t->axis[0] != KEY_WIDTH || t->axis[1] != m->present ||
            t->offset != base->data.size || t->size != m->vectors.size)
            problem("MEMORY_TENSOR", "expected (32, present) I32 after the model");
        keys = (Slice){pack->data.data + t->offset, t->size};
    }
    read_memory_rows(m, field(h+17, PREFIX "rows", GG_ARRAY), field(h+18, PREFIX "scan", GG_ARRAY), keys);
}
