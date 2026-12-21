#include "evidence.h"
#include <string.h>

static const char warning[] =
    "# Stock runtime warning\n\n"
    "This target skips memory and has a different probability law. "
    "Its grammar can admit ill-typed words. Only an exact final check "
    "certifies a completion. Never label a raw stock sample as certified.\n\n"
    "Use model.gguf with prompt.txt and suffix.gbnf. The prompt already "
    "fills the history slot of prompt.tmpl. Disable escape processing. "
    "Stop on EOS. Check the complete suffix against the pinned world.\n";

static void scalar_field(Buffer *b, const char *name, uint32_t n)
{
    wire_string(b, name);
    append32(b, GG_U32);
    append32(b, n);
}

static void stock_fields(Buffer *b, const Stock *s)
{
    unsigned char ids[CONTEXT * 4];
    Buffer h = {ids, 0, sizeof ids};
    const Index *x = s->index;
    size_t n = x->stored ? HASH_BYTES : strlen(x->text);
    unsigned i;
    wire_text(b, "engram.decode.law", STOCK_LAW);
    scalar_field(b, "engram.stock.schema", 1);
    wire_text(b, "engram.stock.compiler", "engram.finite.s9.ascii.suffix.1");
    wire_text(b, "engram.stock.project", s->project);
    wire_string(b, "engram.stock.world");
    append32(b, GG_ARRAY);
    append32(b, GG_U8);
    append64(b, 4 + n);
    append32(b, (unsigned)x->stored);
    if (x->stored) append_key(b, x->source);
    else append_bytes(b, x->text, n);
    wire_text(b, "engram.stock.goal", s->goal->name);
    for (i = 0; i < s->history.count; ++i) append32(&h, s->history.id[i]);
    wire_array(b, "engram.stock.history", (Slice){ids, h.used});
    scalar_field(b, "engram.stock.budget", s->budget);
    wire_text(b, "engram.stock.template", (const char *)s->pattern.data);
    wire_text(b, "engram.stock.grammar", (const char *)s->grammar.data);
}

static size_t layout(Buffer b, const Stock *s)
{
    const GGUF *base = s->base;
    static const unsigned char zero[128] = {0};
    size_t i;
    append_bytes(&b, base->file.data, 16);
    append64(&b, base->nmeta + GG_INDEX_KEYS + GG_STOCK_KEYS);
    for (i = 0; i < base->nmeta; ++i)
        append_bytes(&b, base->meta[i].raw.data, base->meta[i].raw.size);
    encode_index(&b, base, s->index);
    stock_fields(&b, s);
    append_bytes(&b, base->descriptors.data, base->descriptors.size);
    append_bytes(&b, zero, aligned_size(b.used, base->alignment) - b.used);
    append_bytes(&b, base->data.data, base->data.size);
    return b.used;
}

static Directory stock_directory(Stock *s, const char *name)
{
    Directory dir = {0};
    Memory goals = {0};
    size_t n;
    unsigned char *data;
    check_project(s->project);
    render_goals(&goals, s->index);
    s->goal = named_goal(&goals, name);
    stock_language(s);
    n = layout((Buffer){NULL, 0, GG_FILE_LIMIT}, s);
    data = allocate(n, 1);
    if (layout((Buffer){data, 0, n}, s) != n) unknown("stock layout changed");
    dir.kind = STOCK_EXPORT;
    dir.member[0] = (Slice){data, n};
    dir.member[1] = s->grammar;
    dir.member[2] = s->pattern;
    dir.member[3] = s->prompt;
    dir.member[4] = (Slice){(const unsigned char *)warning, sizeof warning - 1};
    return dir;
}

Directory compile_stock(const GGUF *base, const char *db, char **argv)
{
    int at = db ? 2 : 3;
    Stock s = {0};
    Nat budget;
    s.base = base;
    s.project = argv[at];
    s.predict = predictor(base);
    s.history = history_tokens(s.predict, argv[at+3]);
    if (!decimal(argv[at+4], &budget) || budget >= CONTEXT)
        problem("STOCK_BUDGET", "expected a total budget below 256");
    s.budget = (unsigned)budget;
    s.index = freeze_index(base, db, db ? NULL : argv[2]);
    return stock_directory(&s, argv[at+2]);
}

static Slice bytes(const GGUF *pack, const char *name)
{
    const Metadata *m = require_meta(pack, name, GG_ARRAY);
    if (m->element != GG_U8) problem("STOCK_SCHEMA", "expected bytes in '%s'", name);
    return m->value;
}

static const char *field(const GGUF *pack, const char *name, size_t limit)
{
    Slice v = require_meta(pack, name, GG_STRING)->value;
    char *s;
    if (!v.size || v.size > limit) problem("STOCK_SCHEMA", "invalid '%s' length", name);
    s = allocate(v.size + 1, 1);
    memcpy(s, v.data, v.size);
    return s;
}

static Index *world_of(const GGUF *base, const GGUF *pack)
{
    Reader r = {bytes(pack, "engram.stock.world"), 0, "STOCK_WORLD"};
    unsigned kind = read32(&r);
    Slice objects = bytes(pack, "engram.index.objects");
    Slice symbols = bytes(pack, "engram.index.symbols");
    Index *index;
    if (kind == 0) index = replay_file(base, take(&r, r.bytes.size - r.pos));
    else {
        Hash history;
        if (kind != 1 || r.bytes.size - r.pos != HASH_BYTES)
            problem("STOCK_WORLD", "bad store commitment");
        memcpy(history.bytes, take(&r, HASH_BYTES).data, HASH_BYTES);
        index = replay_store(base, history, objects, symbols);
    }
    restore_index(index, objects, symbols, bytes(pack, "engram.index.scopes"));
    return index;
}

Stock *open_stock(const GGUF *base, const Directory *dir)
{
    const GGUF *pack = parse_gguf(dir->member[0], WITH_STOCK);
    Stock *s = allocate(1, sizeof(Stock));
    Directory rebuilt;
    Reader r;
    unsigned i;
    if (!is_text(require_meta(pack, "engram.decode.law", GG_STRING)->value, STOCK_LAW))
        problem("STOCK_LAW", "expected " STOCK_LAW);
    s->base = base_view(pack, GG_INDEX_KEYS + GG_STOCK_KEYS);
    if (base && !same_bytes(base->file, s->base->file))
        problem("TARGET_BASE", "stock tensors or metadata differ from original");
    s->project = field(pack, "engram.stock.project", PROJECT_BYTES);
    s->predict = predictor(s->base);
    s->budget = little32(require_meta(pack, "engram.stock.budget", GG_U32)->value.data);
    r = (Reader){bytes(pack, "engram.stock.history"), 0, "STOCK_HISTORY"};
    while (r.pos < r.bytes.size) {
        unsigned id = read32(&r);
        if (id < FIRST_TEXT || id >= GG_TOKEN_COUNT || s->history.count >= CONTEXT - 1)
            problem("STOCK_HISTORY", "expected bounded text IDs");
        s->history.id[s->history.count++] = id;
    }
    s->index = world_of(s->base, pack);
    rebuilt = stock_directory(s, field(pack, "engram.stock.goal", NAME_BYTES));
    for (i = 0; i < DIRECTORY_MEMBERS; ++i) {
        if (!same_bytes(rebuilt.member[i], dir->member[i]))
            problem("STOCK_LAYOUT", "noncanonical stock member %u", i);
        if (recording) require_bytes(dir->member[i], rebuilt.member[i]);
    }
    return s;
}
