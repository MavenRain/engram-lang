#include "target.h"
#include <string.h>

/* S5, S6 and S7 keep their wire fields. The portable inputs occupy a
   fixed trailer. Each nonempty key table has its own named I32 tensor.
   Bag zero is always present, even with an empty retrieval selection. */
static const char *const inputs[PROJECT_LIMIT] = {
    "engram.target.world", "engram.target.bag.1",
    "engram.target.bag.2", "engram.target.bag.3"
};

static const char *const names[PROJECT_LIMIT] = {
    GG_KEY_NAME, GG_KEY_NAME ".1", GG_KEY_NAME ".2", GG_KEY_NAME ".3"
};

static const Memory *bag(const Target *t, unsigned i)
{
    return i ? t->request.additional[i-1] : t->memory;
}

static void blob(Buffer *b, Slice bytes)
{
    append32(b, (uint32_t)bytes.size);
    append_bytes(b, bytes.data, bytes.size);
}

static void snapshot(Buffer *b, const Target *t, unsigned i)
{
    const Index *x;
    const Memory *m;
    if (i > t->request.more) return;
    x = i ? t->request.inputs[i-1] : t->index;
    m = bag(t, i);
    if (i) append_text(b, m->project);
    append32(b, (unsigned)x->stored);
    if (x->stored) {
        append_key(b, x->source);
        if (i) {
            blob(b, x->declarations);
            blob(b, x->symbols);
        }
    } else append_text(b, x->text);
    if (i) {
        append_text(b, m->present ? names[i] : "none");
        blob(b, m->goal_bytes);
        blob(b, m->row_bytes);
        blob(b, m->scan_bytes);
    }
}

static void trailer(Buffer *b, const Target *t, Slice decode)
{
    Hash request = digest_bytes(decode);
    unsigned i;
    wire_string(b, "engram.target.schema");
    append32(b, GG_U32);
    append32(b, 1);
    wire_text(b, "engram.target.kind", t->kind == WITH_NATIVE ? "native" : "sidecar");
    wire_text(b, "engram.target.compiler", "engram.finite.s8.portable.1");
    wire_text(b, "engram.target.choice", "cdf-v1,end-first,ascending-ids,fair-bits,limit=4096");
    for (i = 0; i < PROJECT_LIMIT; ++i) {
        Buffer size = {NULL, 0, GG_TABLE_LIMIT};
        snapshot(&size, t, i);
        wire_string(b, inputs[i]);
        append32(b, GG_ARRAY);
        append32(b, GG_U8);
        append64(b, size.used);
        snapshot(b, t, i);
    }
    wire_array(b, "engram.target.request", (Slice){request.bytes, HASH_BYTES});
}

static void pad(Buffer *b, size_t alignment)
{
    static const unsigned char zero[128] = {0};
    append_bytes(b, zero, aligned_size(b->used, alignment) - b->used);
}

static void base_directory(Buffer *b, const GGUF *base, size_t count)
{
    size_t i;
    for (i = 0; i < count; ++i)
        append_bytes(b, base->meta[i].raw.data, base->meta[i].raw.size);
}

static void layout(Buffer *b, const Target *t, Slice decode)
{
    const GGUF *base = t->base;
    int native = t->kind == WITH_NATIVE;
    size_t tensors = native ? GG_WEIGHTS : 0;
    size_t count = native ? base->nmeta : 0;
    size_t offset = native ? base->data.size : 0;
    unsigned i;
    for (i = 0; i <= t->request.more; ++i)
        if (bag(t, i)->present) ++tensors;
    append_bytes(b, base->file.data, 8);
    append64(b, tensors);
    append64(b, count + GG_ADDITIONS);
    base_directory(b, base, count);
    encode_index(b, base, t->index);
    encode_memory(b, t->memory);
    append_bytes(b, decode.data, decode.size);
    trailer(b, t, decode);
    if (native) append_bytes(b, base->descriptors.data, base->descriptors.size);
    for (i = 0; i <= t->request.more; ++i) {
        const Memory *m = bag(t, i);
        if (!m->present) continue;
        encode_keys(b, m, names[i], offset);
        offset += m->vectors.size;
    }
    pad(b, native ? base->alignment : 32);
    if (native) append_bytes(b, base->data.data, base->data.size);
    for (i = 0; i <= t->request.more; ++i) {
        const Memory *m = bag(t, i);
        if (m->present) append_bytes(b, m->vectors.data, m->vectors.size);
    }
}

Slice encode_target(const Target *t, Slice decode)
{
    Buffer size = {NULL, 0, GG_FILE_LIMIT}, b;
    layout(&size, t, decode);
    b = (Buffer){allocate(size.used, 1), 0, size.used};
    layout(&b, t, decode);
    if (b.used != size.used) unknown("target layout changed");
    return (Slice){b.data, b.used};
}

/* Both descriptor endpoints are parser positions. The tensor reader
   already checked all offsets, aligned ends, padding and exact EOF. */
GGUF *base_view(const GGUF *pack, size_t extra)
{
    size_t count = pack->nmeta - extra;
    const Tensor *last = &pack->tensor[GG_WEIGHTS-1];
    size_t extent = aligned_size(last->offset + last->size, pack->alignment);
    size_t start = (size_t)(pack->meta[count].raw.data - pack->file.data);
    size_t data = aligned_size(start + pack->model_directory, pack->alignment);
    Buffer b;
    if (extent > pack->data.size || data > GG_FILE_LIMIT - extent)
        problem("TARGET_BASE", "invalid model extent");
    b = (Buffer){allocate(data + extent, 1), 0, data + extent};
    append_bytes(&b, pack->file.data, 8);
    append64(&b, GG_WEIGHTS);
    append64(&b, count);
    base_directory(&b, pack, count);
    append_bytes(&b, pack->descriptors.data, pack->model_directory);
    pad(&b, pack->alignment);
    append_bytes(&b, pack->data.data, extent);
    if (b.used != b.limit) unknown("incomplete checked model view");
    return parse_gguf((Slice){b.data, b.used}, BASE_ONLY);
}

static Slice data_field(const GGUF *pack, const char *name)
{
    const Metadata *m = require_meta(pack, name, GG_ARRAY);
    if (m->element != GG_U8) problem("TARGET_FIELD", "expected bytes in '%s'", name);
    return m->value;
}

static Slice field(Reader *r)
{
    uint32_t n = read32(r);
    return take(r, n);
}

static const char *project_id(Slice name)
{
    char *p;
    if (!name.size || name.size > PROJECT_BYTES || memchr(name.data, 0, name.size))
        problem("MEMORY_PROJECT", "invalid embedded project name");
    p = allocate(name.size + 1, 1);
    memcpy(p, name.data, name.size);
    return p;
}

static Slice vectors(const GGUF *pack, const Memory *m, unsigned i)
{
    size_t j;
    if (!m->present) return (Slice){NULL, 0};
    for (j = 0; j < pack->ntensor; ++j) {
        const Tensor *t = &pack->tensor[j];
        if (!is(t->name, names[i])) continue;
        if (t->rank != 2 || t->axis[0] != KEY_WIDTH || t->axis[1] != m->present ||
            t->size != m->vectors.size)
            problem("MEMORY_TENSOR", "wrong key shape for '%s'", names[i]);
        return (Slice){pack->data.data + t->offset, t->size};
    }
    problem("MEMORY_TENSOR", "missing '%s'", names[i]);
    return (Slice){NULL, 0};
}

static void replay_one(Target *t, const GGUF *pack, unsigned i, Slice frame)
{
    Reader r = {frame, 0, "TARGET_WORLD"};
    const char *project = project_id(i ? field(&r) :
        require_meta(pack, "engram.memory.project", GG_STRING)->value);
    unsigned stored = read32(&r);
    Index *index;
    Memory *m;
    Slice rows, scan, objects, symbols;
    if (!i) {
        objects = data_field(pack, "engram.index.objects");
        symbols = data_field(pack, "engram.index.symbols");
    } else {
        objects = symbols = (Slice){NULL, 0};
    }
    if (stored == 1) {
        Hash history;
        memcpy(history.bytes, take(&r, HASH_BYTES).data, HASH_BYTES);
        if (i) {
            objects = field(&r);
            symbols = field(&r);
        }
        index = replay_store(t->base, history, objects, symbols);
    } else {
        if (stored) problem("TARGET_WORLD", "expected a file or store snapshot");
        index = replay_file(t->base, field(&r));
    }
    if (!i) {
        restore_index(index, objects, symbols, data_field(pack, "engram.index.scopes"));
    }
    m = build_memory(t->base, index, t->predict, project);
    if (i) {
        if (!is_text(field(&r), m->present ? names[i] : "none") ||
            !same_bytes(field(&r), m->goal_bytes))
            problem("TARGET_BAG", "wrong key name or goals in bag %u", i);
        rows = field(&r);
        scan = field(&r);
        t->request.additional[i-1] = m;
        t->request.inputs[i-1] = index;
        ++t->request.more;
    } else {
        if (!same_bytes(data_field(pack, "engram.memory.goals"), m->goal_bytes))
            problem("MEMORY_SITE", "primary goals differ");
        rows = data_field(pack, "engram.memory.rows");
        scan = data_field(pack, "engram.memory.scan");
        t->memory = m;
        t->index = index;
    }
    if (r.pos != r.bytes.size) problem("TARGET_WORLD", "trailing snapshot bytes");
    read_memory_rows(m, rows, scan, vectors(pack, m, i));
}

/* The primary world must own the current symbol table on return.
   Retain only checked immutable inputs from each earlier world. */
void replay_inputs(Target *t, const GGUF *pack)
{
    unsigned i;
    for (i = 1; i < PROJECT_LIMIT; ++i) {
        Slice frame = data_field(pack, inputs[i]);
        if (frame.size) {
            if (i != t->request.more + 1) problem("TARGET_BAG", "gap in project order");
            replay_one(t, pack, i, frame);
        }
    }
    replay_one(t, pack, 0, data_field(pack, inputs[0]));
}
