#include "evidence.h"
#include <stdio.h>
#include <string.h>

static Reader bytes(const GGUF *pack, const char *name)
{
    const Metadata *field = require_meta(pack, name, GG_ARRAY);
    if (field->element != GG_U8) problem("TARGET_FIELD", "expected byte array '%s'", name);
    return (Reader){field->value, 0, "TARGET_FIELD"};
}

static uint64_t wide(const GGUF *pack, const char *name)
{
    Reader r = {require_meta(pack, name, GG_U64)->value, 0, "TARGET_FIELD"};
    return read64(&r);
}

static void identity(const GGUF *pack, const char *name, Hash hash)
{
    Reader r = bytes(pack, name);
    if (!same_bytes(r.bytes, (Slice){hash.bytes, HASH_BYTES}))
        problem("TARGET_BASE", "identity differs at '%s'", name);
}

/* Read the minimal request from a pinned member. The S7 encoder then
   checks every byte, including the rest of the goal, the reduction
   of the prior, project order, policy and both complete traces. */
static void read_request(Decode *d, const GGUF *pack)
{
    Reader goal = bytes(pack, "engram.decode.goal");
    Reader history = bytes(pack, "engram.decode.history");
    Reader bags = bytes(pack, "engram.decode.bags");
    unsigned owner = read32(&goal), i;
    Nat n = wide(pack, "engram.decode.alpha.numerator");
    Nat den = wide(pack, "engram.decode.alpha.denominator");
    if (!owner || owner > (unsigned)world.count || world.symbols[owner-1].pinned)
        problem("DECODE_GOAL", "missing live body");
    d->name = world.symbols[owner-1].name.text;
    d->history.count = read32(&history);
    if (d->history.count >= CONTEXT) problem("CONTEXT_LIMIT", "history exceeds context");
    for (i = 0; i < d->history.count; ++i) {
        unsigned id = read32(&history);
        if (id < FIRST_TEXT || id >= GG_TOKEN_COUNT)
            problem("TARGET_FIELD", "invalid history ID at %u", i);
        d->history.id[i] = id;
    }
    if (history.pos != history.bytes.size) problem("TARGET_FIELD", "trailing history bytes");
    d->budget = little32(require_meta(pack, "engram.decode.budget", GG_U32)->value.data);
    if (d->budget >= CONTEXT) problem("DECODE_BUDGET", "invalid total budget");
    d->k = wide(pack, "engram.decode.k");
    if (!n || !den) problem("DECODE_PRIOR", "expected a positive rational prior");
    d->alpha = fraction(n, den);
    d->empty = read32(&bags) == 0;
    if (d->empty && d->more) problem("TARGET_BAG", "unselected extra inputs");
}

Target *open_target(PackageKind kind, const GGUF *base, const char *path,
                    Hash receipt, int unshared)
{
    return replay_target(read_gguf(path, kind), kind, base, receipt, unshared);
}

Target *replay_target(const GGUF *pack, PackageKind kind, const GGUF *base,
                      Hash receipt, int unshared)
{
    const Metadata *fields = pack->meta + pack->nmeta - GG_TARGET_KEYS - GG_DECODE_KEYS;
    Target *t = allocate(1, sizeof(Target));
    Slice raw;
    Hash request;
    size_t mark;
    if (!hash_same(receipt, digest_bytes(pack->file)))
        problem("TARGET_RECEIPT", "member differs from the checked request");
    t->kind = kind;
    if (kind == WITH_NATIVE) {
        t->base = base_view(pack, GG_ADDITIONS);
        if (base && !same_bytes(base->file, t->base->file))
            problem("TARGET_BASE", "model view differs from the original file");
    } else {
        if (kind != WITH_SIDECAR || !base) problem("TARGET_BASE", "missing base");
        t->base = base;
    }
    identity(pack, "engram.index.base", digest_bytes(t->base->file));
    identity(pack, "engram.index.tokenizer", t->base->tokenizer);
    t->predict = predictor(t->base);
    replay_inputs(t, pack);
    read_request(&t->request, pack);

    /* Check the entire layout, including every tensor and all padding.
       The opaque span below is checked independently by decode_fields
       before any answer can be returned. */
    raw.data = fields->raw.data;
    raw.size = (size_t)(fields[GG_DECODE_KEYS].raw.data - raw.data);
    /* Distinct requests can have identical observations. For example,
       increasing k can leave every selected neighbor unchanged. */
    request = digest_bytes(raw);
    if (!same_bytes(bytes(pack, "engram.target.request").bytes,
                    (Slice){request.bytes, HASH_BYTES}))
        problem("DECODE_FIELD", "decoder request commitment differs");
    mark = arena_mark();
    {
        Slice rebuilt = encode_target(t, raw);
        if (!same_bytes(pack->file, rebuilt))
            problem("TARGET_LAYOUT", "noncanonical member, policy, index or memory");
        if (recording) require_bytes(pack->file, rebuilt);
    }
    release_since(mark);
    (void)decode_fields(t->base, t->index, t->memory, t->predict, &t->request,
                        fields, &t->result, unshared);
    return t;
}

Slice compile_target(const GGUF *base, const char *db, PackageKind kind,
                     int argc, char **argv)
{
    Target t = {0};
    int project = db ? 2 : 3;
    int start = project + 2;
    Slice fields;
    t.kind = kind;
    t.base = base;
    t.predict = predictor(base);
    decode_request(base, t.predict, &t.request, argc - start, argv + start);
    t.index = freeze_index(base, db, db ? NULL : argv[2]);
    t.memory = build_memory(base, t.index, t.predict, argv[project]);
    fields = decode_fields(base, t.index, t.memory, t.predict, &t.request, NULL, NULL, 0);
    return encode_target(&t, fields);
}

void target_command(const char *db, PackageKind kind, int argc, char **argv)
{
    int at = db ? 3 : 4;
    int writing = argc && is(argv[0], "write");
    GGUF *base;
    const char *path, *check;
    Hash receipt;
    Slice output;
    size_t mark;
    if (argc < at + 6 || (!writing && !is(argv[0], "verify")))
        problem("USAGE", "expected write|verify BASE [FILE] PROJECT PACK NAME HISTORY B K N/D [MORE]");
    path = argv[at];
    prepare_fills();
    base = read_gguf(argv[1], BASE_ONLY);
    mark = arena_mark();
    output = compile_target(base, db, kind, argc, argv);
    receipt = digest_bytes(output);
    check = writing ? write_private(path, output) : path;
    /* The private name and base outlive the authoring arena. Use the
       same independent open as a consumer with no source or database. */
    release_since(mark);
    (void)open_target(kind, base, check, receipt, 0);
    if (writing) {
        const char *hex = show_hash(receipt);
        publish_private(path);
        puts(hex);
    } else puts("ok");
}
