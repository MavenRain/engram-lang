#include "native.h"
#include <llama.h>
#include <stdio.h>
#include <string.h>

/* The loader never opens an authoring path. Check the whole private
   stream, including the model directory, alignment and final EOF. */
static int copy_base(FILE *file, Slice original, Hash *actual)
{
    Sha3 hash = {{0}, 0};
    unsigned char block[8192];
    size_t at = 0;
    if (fwrite(original.data, 1, original.size, file) != original.size ||
        fflush(file) || fseek(file, 0, SEEK_SET)) return 0;
    while (at < original.size) {
        size_t n = original.size - at;
        if (n > sizeof block) n = sizeof block;
        if (fread(block, 1, n, file) != n || memcmp(block, original.data + at, n))
            return 0;
        sha3_append(&hash, block, n);
        at += n;
    }
    *actual = sha3_finish(&hash);
    return getc(file) == EOF && !ferror(file) && !fseek(file, 0, SEEK_SET);
}

/* No retokenization. Even two IDs with the same piece are distinct
   events. Keep the project's encoder and the predictor's actual IDs. */
static int same_model(const struct llama_model *model, const GGUF *base,
                      const Predictor *predict)
{
    const struct llama_vocab *v = llama_model_get_vocab(model);
    const Metadata *tokens = require_meta(base, "tokenizer.ggml.tokens", GG_ARRAY);
    const Metadata *scores = require_meta(base, "tokenizer.ggml.scores", GG_ARRAY);
    Reader r = {tokens->value, 0, "GGUF_TOKENIZER"};
    unsigned i;
    if (!v || llama_model_n_ctx_train(model) != CONTEXT ||
        llama_model_n_embd(model) != KEY_WIDTH || llama_model_n_layer(model) != 1 ||
        llama_model_n_head(model) != HEADS || llama_model_n_head_kv(model) != HEADS ||
        llama_model_n_params(model) != 27232 || llama_model_size(model) != 108928 ||
        llama_vocab_n_tokens(v) != GG_TOKEN_COUNT || llama_vocab_bos(v) != BOS_ID ||
        llama_vocab_eos(v) != EOS_ID || !llama_vocab_is_eog(v, EOS_ID)) return 0;
    for (i = 0; i < GG_TOKEN_COUNT; ++i) {
        llama_token id = (llama_token)i;
        size_t length = (size_t)read64(&r);
        Slice token = take(&r, length);
        const char *name = llama_vocab_get_text(v, id);
        float score = llama_vocab_get_score(v, id);
        uint32_t bits;
        char piece[16];
        enum llama_token_attr expected = !i ? LLAMA_TOKEN_ATTR_UNKNOWN :
            i < FIRST_TEXT ? LLAMA_TOKEN_ATTR_CONTROL :
            i < 259 ? LLAMA_TOKEN_ATTR_BYTE : LLAMA_TOKEN_ATTR_NORMAL;
        memcpy(&bits, &score, sizeof bits);
        if (!name || !is_text(token, name) || bits != little32(scores->value.data + 4*i) ||
            !(llama_vocab_get_attr(v, id) & expected)) return 0;
        if (i >= FIRST_TEXT &&
            (llama_token_to_piece(v, id, piece, (int32_t)sizeof piece, 0, false) != 1 ||
             (unsigned char)piece[0] != predict->decode[i] || llama_vocab_is_eog(v, id)))
            return 0;
    }
    return r.pos == r.bytes.size;
}

static void quiet(enum ggml_log_level level, const char *line, void *data)
{
    (void)level;
    (void)line;
    (void)data;
}

static bool progress(float value, void *data)
{
    (void)value;
    (void)data;
    return true;
}

static void load_model(const GGUF *base, const Predictor *predict, Slice input,
                       Hash expected, const Stock *stock)
{
    struct llama_model_params args = llama_model_default_params();
    ggml_backend_dev_t none[] = {NULL};
    struct llama_model *model;
    FILE *file = tmpfile();
    Hash actual;
    int ok, loaded;
    const char *report = NULL;
    if (!file) problem("VIEW_IO", "cannot open private model view");
    if (!copy_base(file, input, &actual)) {
        (void)fclose(file);
        problem("VIEW_IO", "incomplete private model view");
    }
    if (!hash_same(actual, expected)) {
        if (fclose(file)) problem("VIEW_IO", "cannot close private model view");
        problem("VIEW_DIGEST", "private stream differs from the pinned base");
    }
    llama_log_set(quiet, NULL);
    ggml_log_set(quiet, NULL);
    ggml_backend_load_all();
    if (!ggml_backend_dev_by_type(GGML_BACKEND_DEVICE_TYPE_CPU)) {
        (void)fclose(file);
        problem("LOADER_CPU", "CPU backend unavailable");
    }
    llama_backend_init();
    args.devices = none;
    args.n_gpu_layers = 0;
    args.split_mode = LLAMA_SPLIT_MODE_NONE;
    args.load_mode = LLAMA_LOAD_MODE_NONE;
    args.check_tensors = true;
    args.use_extra_bufts = false;
    args.progress_callback = progress;
    model = llama_model_load_from_file_ptr(file, args);
    loaded = model != NULL;
    ok = loaded && same_model(model, base, predict);
    if (ok && stock) report = measure_grammar(stock, llama_model_get_vocab(model));
    if (model) llama_model_free(model);
    llama_backend_free();
    if (fclose(file)) problem("VIEW_IO", "cannot close private model view");
    if (!loaded) problem("LOADER_MODEL", "llama.cpp refused the checked base");
    if (!ok) problem("LOADER_IDENTITY", "llama.cpp model or vocabulary differs");
    if (report) fputs(report, stdout);
}

void load_base(const GGUF *base, const Predictor *predict, Hash expected)
{
    load_model(base, predict, base->file, expected, NULL);
}

void coverage(const Stock *s, Slice model)
{
    /* Present the published stock bytes to the unmodified loader. */
    load_model(s->base, s->predict, model, digest_bytes(model), s);
}
