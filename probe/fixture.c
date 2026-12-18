/* Tiny GGUF v3 fixture writer. Builds no part of the compiler.
 * Each variant has the same one-layer model. Its greedy token is b.
 * Use a fresh output path. See CAPABILITY.md for the variant names.
 */
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { U8 = 0, U32 = 4, I32 = 5, F32 = 6, STR = 8, ARRAY = 9 };
enum { TENSOR_F32 = 0, TENSOR_I32 = 26, WIDTH = 32, VOCAB = 264 };
enum { ONE = 0x3f800000, EPS = 0x3727c5ac, MIB = 1024 * 1024 };

typedef struct {
    const char *name;
    unsigned sites;
    int keys;
} Variant;

static const Variant variants[] = {
    {"base", 0, -1}, {"meta", 32, -1},
    {"key", 0, TENSOR_I32}, {"both", 32, TENSOR_I32},
    {"float", 32, TENSOR_F32},
    {"m1", MIB, -1}, {"m16", 16 * MIB, -1}, {"m64", 64 * MIB, -1}
};

static void word(FILE *f, uint32_t n) {
    for (unsigned i = 0; i < 4; i++) {
        fputc((int)(n & 255), f);
        n >>= 8;
    }
}

static void wide(FILE *f, uint64_t n) {
    word(f, (uint32_t)n);
    word(f, (uint32_t)(n >> 32));
}

static void string(FILE *f, const char *s) {
    size_t n = strlen(s);
    wide(f, n);
    fwrite(s, 1, n, f);
}

static void number(FILE *f, const char *key, uint32_t value) {
    string(f, key);
    word(f, U32);
    word(f, value);
}

static void text(FILE *f, const char *key, const char *value) {
    string(f, key);
    word(f, STR);
    string(f, value);
}

static void array(FILE *f, const char *key, unsigned type, unsigned count) {
    string(f, key);
    word(f, ARRAY);
    word(f, type);
    wide(f, count);
}

static void vocab(FILE *f) {
    static const char *const tail[] = {"\xe2\x96\x81", "a", "b", "c", "x"};
    text(f, "tokenizer.ggml.model", "llama");
    array(f, "tokenizer.ggml.tokens", STR, VOCAB);
    string(f, "<unk>");
    string(f, "<s>");
    string(f, "</s>");
    for (unsigned i = 0; i < 256; i++) {
        char code[7];
        snprintf(code, sizeof code, "<0x%02X>", i);
        string(f, code);
    }
    for (unsigned i = 0; i < sizeof tail / sizeof tail[0]; i++) string(f, tail[i]);
    array(f, "tokenizer.ggml.scores", F32, VOCAB);
    for (unsigned i = 0; i < VOCAB; i++) word(f, 0);
    array(f, "tokenizer.ggml.token_type", I32, VOCAB);
    for (unsigned i = 0; i < VOCAB; i++) {
        unsigned kind = i == 0 ? 2 : i < 3 ? 3 : i < 259 ? 6 : 1;
        word(f, kind);
    }
    number(f, "tokenizer.ggml.unknown_token_id", 0);
    number(f, "tokenizer.ggml.bos_token_id", 1);
    number(f, "tokenizer.ggml.eos_token_id", 2);
}

static void metadata(FILE *f, unsigned count) {
    text(f, "general.architecture", "llama");
    text(f, "general.name", "engram-probe");
    number(f, "general.file_type", 0);
    number(f, "llama.context_length", 256);
    number(f, "llama.embedding_length", WIDTH);
    number(f, "llama.block_count", 1);
    number(f, "llama.feed_forward_length", 64);
    number(f, "llama.attention.head_count", 4);
    number(f, "llama.attention.head_count_kv", 4);
    number(f, "llama.rope.dimension_count", 8);
    string(f, "llama.attention.layer_norm_rms_epsilon");
    word(f, F32);
    word(f, EPS);
    vocab(f);
    if (count) {
        static const unsigned char block[4096] = {1, 2, 3, 4};
        number(f, "engram.index.schema", 1);
        text(f, "engram.decode.law", "probe");
        array(f, "engram.memory.sites", U8, count);
        while (count) {
            unsigned step = count < sizeof block ? count : sizeof block;
            fwrite(block, 1, step, f);
            count -= step;
        }
    }
}

enum Fill { ZERO, NORM, EMBED, OUTPUT, KEYS };

typedef struct {
    const char *name;
    unsigned cols, rows;
    enum Fill fill;
} Tensor;

static const Tensor tensors[] = {
    {"token_embd.weight", WIDTH, VOCAB, EMBED},
    {"output_norm.weight", WIDTH, 1, NORM},
    {"output.weight", WIDTH, VOCAB, OUTPUT},
    {"blk.0.attn_norm.weight", WIDTH, 1, NORM},
    {"blk.0.attn_q.weight", WIDTH, WIDTH, ZERO},
    {"blk.0.attn_k.weight", WIDTH, WIDTH, ZERO},
    {"blk.0.attn_v.weight", WIDTH, WIDTH, ZERO},
    {"blk.0.attn_output.weight", WIDTH, WIDTH, ZERO},
    {"blk.0.ffn_norm.weight", WIDTH, 1, NORM},
    {"blk.0.ffn_gate.weight", WIDTH, 64, ZERO},
    {"blk.0.ffn_up.weight", WIDTH, 64, ZERO},
    {"blk.0.ffn_down.weight", 64, WIDTH, ZERO},
    {"engram.memory.keys", WIDTH, 2, KEYS}
};

static uint32_t element(enum Fill fill, unsigned i, int type) {
    switch (fill) {
    case ZERO: return 0;
    case NORM: return ONE;
    case EMBED: return i % WIDTH == 0 ? ONE : 0;
    case OUTPUT: return i == 261 * WIDTH ? ONE : 0;
    case KEYS:
        if (i != 0 && i != WIDTH + 1) return 0;
        return type == TENSOR_I32 ? 1 : ONE;
    }
    return 0;
}

static int generate(FILE *f, const Variant *v) {
    unsigned n = sizeof tensors / sizeof tensors[0] - (v->keys < 0);
    unsigned offset = 0;
    fwrite("GGUF", 1, 4, f);
    word(f, 3);
    wide(f, n);
    wide(f, v->sites ? 21 : 18);
    metadata(f, v->sites);
    for (unsigned i = 0; i < n; i++) {
        const Tensor *t = &tensors[i];
        string(f, t->name);
        word(f, t->rows == 1 ? 1 : 2);
        wide(f, t->cols);
        if (t->rows > 1) wide(f, t->rows);
        word(f, t->fill == KEYS ? v->keys : TENSOR_F32);
        wide(f, offset);
        offset += 4 * t->cols * t->rows;
    }
    long pos = ftell(f);
    if (pos < 0) return 0;
    while (pos % 32 != 0) {
        fputc(0, f);
        pos++;
    }
    for (unsigned i = 0; i < n; i++) {
        const Tensor *t = &tensors[i];
        for (unsigned j = 0; j < t->cols * t->rows; j++)
            word(f, element(t->fill, j, v->keys));
    }
    if (ferror(f) || ftell(f) != pos + offset) return 0;
    printf("%s tensors=%u sites=%u data=%ld bytes=%ld\n",
           v->name, n, v->sites, pos, pos + offset);
    return 1;
}

int main(int argc, char **argv) {
    const Variant *v = NULL;
    if (argc == 3) {
        for (unsigned i = 0; i < sizeof variants / sizeof variants[0]; i++)
            if (!strcmp(argv[1], variants[i].name)) v = &variants[i];
    }
    if (!v) {
        fputs("usage: fixture base|meta|key|both|float|m1|m16|m64 NEW.gguf\n", stderr);
        return 2;
    }
    int fd = open(argv[2], O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
        perror(argv[2]);
        return 1;
    }
    FILE *f = fdopen(fd, "wb");
    if (!f) {
        perror("fdopen");
        close(fd);
        unlink(argv[2]);
        return 1;
    }
    int ok = generate(f, v);
    if (fclose(f) != 0 || !ok) {
        fputs("incomplete GGUF\n", stderr);
        unlink(argv[2]);
        return 1;
    }
    return 0;
}
