#include "evidence.h"
#include <fenv.h>
#include <float.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static double as_float(const unsigned char *data)
{
    uint32_t bits = little32(data);
    float x;
    memcpy(&x, &bits, sizeof bits);
    return (double)x;
}

/* The profile check has already matched every name, axis and extent.
   Directory order and the alignment before the data are independent. */
static const double *weights(const GGUF *f, const char *name)
{
    size_t i, j;
    for (i = 0; i < f->ntensor; ++i) {
        const Tensor *t = &f->tensor[i];
        if (is(name, t->name)) {
            double *w = allocate(t->size / 4, sizeof(double));
            for (j = 0; j < t->size / 4; ++j)
                w[j] = as_float(f->data.data + t->offset + 4 * j);
            return w;
        }
    }
    problem("GGUF_MODEL", "missing weights for '%s'", name);
    return NULL;
}

Predictor *predictor(const GGUF *base)
{
    Predictor *p = allocate(1, sizeof(Predictor));
    const Metadata *tokens = require_meta(base, "tokenizer.ggml.tokens", GG_ARRAY);
    Reader r = {tokens->value, 0, "GGUF_TOKENIZER"};
    unsigned i;
    if (sizeof(float) != 4 || sizeof(double) != 8 || FLT_RADIX != 2 ||
        FLT_MANT_DIG != 24 || DBL_MANT_DIG != 53 || fegetround() != FE_TONEAREST)
        problem("FORWARD_HOST", "need nearest binary32 and binary64");
    for (i = 0; i < GG_TOKEN_COUNT; ++i) {
        uint64_t n = read64(&r);
        Slice s = take(&r, (size_t)n);
        unsigned char byte;
        if (i < FIRST_TEXT) continue;
        byte = i < 259 ? (unsigned char)(i - FIRST_TEXT) :
               i == 259 ? (unsigned char)' ' : s.data[0];
        p->encode[byte] = i;
        p->decode[i] = byte;
    }
    p->epsilon = as_float(require_meta(base, "llama.attention.layer_norm_rms_epsilon",
                                       GG_F32)->value.data);
    p->embedding = weights(base, "token_embd.weight");
    p->attention_norm = weights(base, "blk.0.attn_norm.weight");
    p->q = weights(base, "blk.0.attn_q.weight");
    p->k = weights(base, "blk.0.attn_k.weight");
    p->v = weights(base, "blk.0.attn_v.weight");
    p->wo = weights(base, "blk.0.attn_output.weight");
    p->ffn_norm = weights(base, "blk.0.ffn_norm.weight");
    p->gate = weights(base, "blk.0.ffn_gate.weight");
    p->up = weights(base, "blk.0.ffn_up.weight");
    p->down = weights(base, "blk.0.ffn_down.weight");
    p->final_norm = weights(base, "output_norm.weight");
    p->output = weights(base, "output.weight");
    if (recording) record_base(base, p);
    return p;
}

static void push(Tokens *tokens, unsigned id)
{
    if (tokens->count >= CONTEXT - 1)
        problem("CONTEXT_LIMIT", "at most 255 text tokens");
    tokens->id[tokens->count++] = id;
}

Tokens tokenize(const Predictor *p, const char *text)
{
    Tokens tokens = {0};
    for (; *text; ++text)
        push(&tokens, p->encode[(unsigned char)*text]);
    return tokens;
}

Tokens history_tokens(const Predictor *p, const char *arg)
{
    Tokens tokens = {0};
    const char *s;
    if (!strncmp(arg, "txt:", 4)) return tokenize(p, arg + 4);
    if (strncmp(arg, "ids:", 4)) problem("TOKEN_ID", "expected txt:TEXT or ids:DECIMALS");
    s = arg + 4;
    while (*s) {
        unsigned id = 0;
        if (*s < '1' || *s > '9') problem("TOKEN_ID", "expected positive decimal token ID");
        while (*s >= '0' && *s <= '9') {
            id = 10 * id + (unsigned)(*s - '0');
            if (id >= GG_TOKEN_COUNT) problem("TOKEN_ID", "token ID out of range");
            ++s;
        }
        if (id < FIRST_TEXT) problem("TOKEN_ID", "control ID cannot be text");
        push(&tokens, id);
        if (*s && (*s++ != ',' || !*s)) problem("TOKEN_ID", "invalid token list");
    }
    return tokens;
}

static void write_key(FILE *out, const IntegerKey *key)
{
    unsigned i;
    if (!key->norm) {
        fputs("key absent\n", out);
        return;
    }
    fprintf(out, "key norm=%u", (unsigned)key->norm);
    for (i = 0; i < key->dimension; ++i)
        if (key->part[i]) fprintf(out, " %u=%d", i, (int)key->part[i]);
    fputc('\n', out);
}

static void write_forecast(FILE *out, const Forecast *f)
{
    unsigned i, j;
    write_key(out, &f->key);
    fprintf(out, "total %" PRIu64 "\nend %u\n", f->total, (unsigned)f->mass[EOS_ID]);
    for (i = FIRST_TEXT; i < GG_TOKEN_COUNT; i = j) {
        j = i + 1;
        while (j < GG_TOKEN_COUNT && f->mass[j] == f->mass[i]) ++j;
        fprintf(out, "tokens %u..%u %u\n", i, j - 1, (unsigned)f->mass[i]);
    }
}

static void vector(FILE *out, const char *name, const double *v, unsigned n)
{
    unsigned i;
    fputs(name, out);
    for (i = 0; i < n; ++i)
        if (v[i] != 0) fprintf(out, " %u=%.8f", i, v[i]);
    fputc('\n', out);
}

void write_forward(FILE *out, const Predictor *p)
{
    const Forecast *f = &p->last;
    unsigned i;
    fprintf(out, "position %u token %u\n", f->position, f->token);
    vector(out, "embedding", f->embedding, KEY_WIDTH);
    vector(out, "attention-rms", f->normalized, KEY_WIDTH);
    vector(out, "query", f->query, KEY_WIDTH);
    vector(out, "key-rotated", p->keys[f->position], KEY_WIDTH);
    vector(out, "value", p->values[f->position], KEY_WIDTH);
    for (i = 0; i < HEADS; ++i) {
        char title[16];
        snprintf(title, sizeof title, "head%u", i);
        vector(out, title, f->attention[i], f->position + 1);
    }
    vector(out, "context", f->context, KEY_WIDTH);
    vector(out, "attention-residual", f->mixed, KEY_WIDTH);
    vector(out, "ffn-rms", f->input, KEY_WIDTH);
    vector(out, "gate", f->gate, FFN);
    vector(out, "up", f->up, FFN);
    vector(out, "activated", f->activated, FFN);
    vector(out, "residual", f->residual, KEY_WIDTH);
    vector(out, "hidden", f->hidden, KEY_WIDTH);
    vector(out, "logits", f->logits, GG_TOKEN_COUNT);
    write_forecast(out, f);
}

void print_key(const IntegerKey *key)
{
    write_key(stdout, key);
}

void print_forecast(const Forecast *f)
{
    write_forecast(stdout, f);
}

void prediction_command(const char *op, int argc, char **argv)
{
    Predictor *p;
    Tokens tokens;
    unsigned i;
    Nat position;
    if (argc != 3 && !(is(op, "forward") && argc == 4))
        problem("USAGE", "expected gguf tokens BASE TEXT or gguf forward BASE HISTORY [POSITION]");
    p = predictor(read_gguf(argv[1], BASE_ONLY));
    if (is(op, "tokens")) {
        tokens = tokenize(p, argv[2]);
        for (i = 0; i < tokens.count; ++i)
            printf("%s%u", i ? " " : "", tokens.id[i]);
        putchar('\n');
        return;
    }
    tokens = history_tokens(p, argv[2]);
    position = tokens.count;
    if (argc == 4 && (!decimal(argv[3], &position) || position > tokens.count))
        problem("POSITION", "position must name an input from BOS through the last token");
    /* Validate the whole input, then evaluate only the observed prefix. */
    for (i = 0; i <= position; ++i)
        advance(p, i ? tokens.id[i - 1] : BOS_ID);
    forecast(p);
    write_forward(stdout, p);
}
