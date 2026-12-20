#include "gguf.h"
#include <stdio.h>
#include <string.h>

/* Match the generated profile by key. No extra model options may
   silently change the assumptions of the frozen forward pass. */
typedef struct {
    const char *name;
    uint32_t tag, number;
} Parameter;

static const Parameter profile[] = {
    {"general.architecture", GG_STRING, 0},
    {"general.name", GG_STRING, 0},
    {"general.file_type", GG_U32, 0},
    {"llama.context_length", GG_U32, 256},
    {"llama.embedding_length", GG_U32, 32},
    {"llama.block_count", GG_U32, 1},
    {"llama.feed_forward_length", GG_U32, 64},
    {"llama.attention.head_count", GG_U32, 4},
    {"llama.attention.head_count_kv", GG_U32, 4},
    {"llama.rope.dimension_count", GG_U32, 8},
    {"llama.attention.layer_norm_rms_epsilon", GG_F32, 0x3727c5acu},
    {"tokenizer.ggml.model", GG_STRING, 0},
    {"tokenizer.ggml.tokens", GG_ARRAY, GG_STRING},
    {"tokenizer.ggml.scores", GG_ARRAY, GG_F32},
    {"tokenizer.ggml.token_type", GG_ARRAY, GG_I32},
    {"tokenizer.ggml.unknown_token_id", GG_U32, 0},
    {"tokenizer.ggml.bos_token_id", GG_U32, 1},
    {"tokenizer.ggml.eos_token_id", GG_U32, 2}
};

static void parameter(const GGUF *f, const Parameter *p)
{
    const Metadata *m = require_meta(f, p->name, p->tag);
    if (p->tag == GG_STRING) {
        if (!m->value.size || (!is(p->name, "general.name") && !is_text(m->value, "llama")))
            problem("GGUF_MODEL", "unsupported '%s'", p->name);
    } else if (p->tag == GG_ARRAY) {
        if (m->count != GG_TOKEN_COUNT || m->element != p->number)
            problem("GGUF_TOKENIZER", "wrong element type or length for '%s'", p->name);
    } else if (little32(m->value.data) != p->number) {
        problem("GGUF_MODEL", "unsupported value for '%s'", p->name);
    }
}

static void vocabulary(const GGUF *f)
{
    static const char *const special[] = {"<unk>", "<s>", "</s>"};
    const Metadata *tokens = require_meta(f, "tokenizer.ggml.tokens", GG_ARRAY);
    const Metadata *types = require_meta(f, "tokenizer.ggml.token_type", GG_ARRAY);
    Reader r = {tokens->value, 0, "GGUF_TOKENIZER"};
    int seen[26] = {0};
    unsigned i;
    for (i = 0; i < GG_TOKEN_COUNT; ++i) {
        uint32_t kind = i == 0 ? 2u : i < 3 ? 3u : i < 259 ? 6u : 1u;
        uint64_t n = read64(&r);
        Slice s;
        char code[7];
        if (n > 6 || little32(types->value.data + 4*i) != kind)
            problem("GGUF_TOKENIZER", "invalid length or kind for token %u", i);
        s = take(&r, (size_t)n);
        if (i < 3) {
            if (is_text(s, special[i])) continue;
        } else if (i < 259) {
            snprintf(code, sizeof code, "<0x%02X>", i - 3);
            if (is_text(s, code)) continue;
        } else if (i == 259) {
            if (is_text(s, "\xe2\x96\x81")) continue;
        } else if (s.size == 1 && *s.data >= 'a' && *s.data <= 'z') {
            unsigned id = (unsigned)*s.data - 'a';
            if (!seen[id]++) continue;
        }
        problem("GGUF_TOKENIZER", "invalid or duplicate token %u", i);
    }
}

static void shapes(const GGUF *f, PackageKind kind)
{
    static const struct {
        const char *name;
        unsigned width, height;
    } required[] = {
        {"token_embd.weight", 32, GG_TOKEN_COUNT},
        {"output_norm.weight", 32, 0},
        {"output.weight", 32, GG_TOKEN_COUNT},
        {"blk.0.attn_norm.weight", 32, 0},
        {"blk.0.attn_q.weight", 32, 32},
        {"blk.0.attn_k.weight", 32, 32},
        {"blk.0.attn_v.weight", 32, 32},
        {"blk.0.attn_output.weight", 32, 32},
        {"blk.0.ffn_norm.weight", 32, 0},
        {"blk.0.ffn_gate.weight", 32, 64},
        {"blk.0.ffn_up.weight", 32, 64},
        {"blk.0.ffn_down.weight", 64, 32}
    };
    size_t i, j;
    size_t count = sizeof required / sizeof required[0];
    if (kind != WITH_NATIVE && f->ntensor != count &&
        !((kind == WITH_MEMORY || kind == WITH_DECODE) &&
          f->ntensor == count + 1))
        problem("GGUF_MODEL", "expected twelve F32 model tensors");
    for (i = 0; i < count; ++i) {
        const Tensor *t = &f->tensor[i];
        for (j = 0; j < count; ++j)
            if (is(t->name, required[j].name)) break;
        if (j == count)
            problem("GGUF_MODEL", "unsupported tensor '%s'", t->name);
        if (t->rank != (required[j].height ? 2u : 1u) ||
            t->axis[0] != required[j].width || t->axis[1] != required[j].height)
            problem("GGUF_SHAPE", "wrong shape for '%s'", t->name);
    }
}

void check_model(GGUF *f, size_t base_count, PackageKind kind)
{
    Sha3 hash = {{0}, 0};
    const size_t required = sizeof profile / sizeof profile[0];
    size_t i, j;
    for (i = 0; i < base_count; ++i) {
        const Metadata *m = &f->meta[i];
        if (is(m->name, "general.alignment") || !strncmp(m->name, "user.", 5))
            continue;
        if (is(m->name, "general.description") && m->tag == GG_STRING) continue;
        for (j = 0; j < required; ++j)
            if (is(m->name, profile[j].name)) break;
        if (j == required)
            problem("GGUF_MODEL", "unsupported metadata '%s'", m->name);
        if (!strncmp(m->name, "tokenizer.", 10))
            sha3_append(&hash, m->raw.data, m->raw.size);
    }
    for (i = base_count; i < f->nmeta; ++i) {
        int memory = i >= base_count + GG_INDEX_KEYS;
        int decoder = i >= base_count + GG_INDEX_KEYS + GG_MEMORY_KEYS;
        int target = i >= base_count + GG_INDEX_KEYS + GG_MEMORY_KEYS + GG_DECODE_KEYS;
        const char *prefix = target ? "engram.target." : decoder ? "engram.decode." :
                             memory ? "engram.memory." : "engram.index.";
        if (kind == WITH_STOCK && memory) {
            if (i == base_count + GG_INDEX_KEYS) {
                if (!is(f->meta[i].name, "engram.decode.law"))
                    problem("STOCK_SCHEMA", "missing stock law");
            } else if (strncmp(f->meta[i].name, "engram.stock.", 13))
                problem("STOCK_SCHEMA", "unexpected stock field");
            continue;
        }
        if (strncmp(f->meta[i].name, prefix, strlen(prefix)))
            problem(target ? "TARGET_SCHEMA" : decoder ? "DECODE_SCHEMA" :
                    memory ? "MEMORY_SCHEMA" : "INDEX_SCHEMA",
                    "unexpected extension '%s'", f->meta[i].name);
    }
    if (kind == WITH_SIDECAR) return;
    for (i = 0; i < required; ++i) parameter(f, &profile[i]);
    vocabulary(f);
    f->tokenizer = sha3_finish(&hash);
    shapes(f, kind);
}
