#define _POSIX_C_SOURCE 200809L
#include "index.h"
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define PROFILE "llama-f32-32x1-v1"
#define COMPILER "engram.finite.s4.definition.1.index.1"
#define SETTINGS "kind=index,rows=64,steps=4096,work=4000000,arena=134217728"

static char *temporary;

static void cleanup(void)
{
    if (temporary) (void)unlink(temporary);
}

static void string(Buffer *b, const char *s)
{
    size_t n = strlen(s);
    append64(b, n);
    append_bytes(b, s, n);
}

static void text_entry(Buffer *b, const char *name, const char *value)
{
    string(b, name);
    append32(b, GG_STRING);
    string(b, value);
}

static void array_entry(Buffer *b, const char *name, Slice data)
{
    string(b, name);
    append32(b, GG_ARRAY);
    append32(b, GG_U8);
    append64(b, data.size);
    append_bytes(b, data.data, data.size);
}

static Slice digest_field(const Hash *h)
{
    return (Slice){h->bytes, HASH_BYTES};
}

static size_t layout(const GGUF *base, const Index *index, Buffer b)
{
    static const unsigned char zero[128] = {0};
    size_t i, end;
    append_bytes(&b, base->file.data, 16);
    append64(&b, base->nmeta + GG_INDEX_KEYS);
    for (i = 0; i < base->nmeta; ++i)
        append_bytes(&b, base->meta[i].raw.data, base->meta[i].raw.size);
    string(&b, "engram.index.schema");
    append32(&b, GG_U32);
    append32(&b, 1);
    text_entry(&b, "engram.index.profile", PROFILE);
    array_entry(&b, "engram.index.base", digest_field(&index->base));
    array_entry(&b, "engram.index.tokenizer", digest_field(&base->tokenizer));
    text_entry(&b, "engram.index.compiler", COMPILER);
    text_entry(&b, "engram.index.settings", SETTINGS);
    array_entry(&b, "engram.index.program", digest_field(&index->program));
    array_entry(&b, "engram.index.revision", digest_field(&index->revision));
    array_entry(&b, "engram.index.objects", index->declarations);
    array_entry(&b, "engram.index.symbols", index->symbols);
    array_entry(&b, "engram.index.scopes", index->scopes);
    append_bytes(&b, base->descriptors.data, base->descriptors.size);
    end = aligned_size(b.used, base->alignment);
    append_bytes(&b, zero, end - b.used);
    append_bytes(&b, base->data.data, base->data.size);
    return b.used;
}

static Slice encode(const GGUF *base, const Index *index)
{
    /* Use the same layout for sizing and writing. Include both the new
       directory padding and every byte of the original tensor area. */
    size_t n = layout(base, index, (Buffer){NULL, 0, GG_FILE_LIMIT});
    unsigned char *data = allocate(n, 1);
    if (layout(base, index, (Buffer){data, 0, n}) != n)
        problem("GGUF_SIZE", "output layout changed during encoding");
    return (Slice){data, n};
}

static Slice extension(const Metadata *m, const char *name, uint32_t tag)
{
    if (!is(m->name, name) || m->tag != tag ||
        (tag == GG_ARRAY && m->element != GG_U8))
        problem("INDEX_SCHEMA", "expected '%s' with its declared type", name);
    return m->value;
}

static void identity(const Metadata *m, const char *name, const Hash *h, const char *code)
{
    if (!same_bytes(extension(m, name, GG_ARRAY), digest_field(h)))
        problem(code, "identity differs at '%s'", name);
}

static void validate(const GGUF *base, Index *index, const char *path)
{
    GGUF *pack = read_gguf(path, 1);
    const Metadata *m;
    Slice objects, symbols, scopes;
    size_t i;
    if (pack->nmeta != base->nmeta + GG_INDEX_KEYS)
        problem("INDEX_BASE", "base metadata count differs");
    m = pack->meta + base->nmeta;
    if (little32(extension(m, "engram.index.schema", GG_U32).data) != 1 ||
        !is_text(extension(m + 1, "engram.index.profile", GG_STRING), PROFILE))
        problem("INDEX_SCHEMA", "unsupported index version or profile");
    identity(m + 2, "engram.index.base", &index->base, "INDEX_BASE");
    identity(m + 3, "engram.index.tokenizer", &base->tokenizer, "INDEX_TOKENIZER");
    if (!hash_same(pack->tokenizer, base->tokenizer))
        problem("INDEX_TOKENIZER", "tokenizer bytes differ");
    if (!is_text(extension(m + 4, "engram.index.compiler", GG_STRING), COMPILER))
        problem("INDEX_COMPILER", "compiler semantics differ");
    if (!is_text(extension(m + 5, "engram.index.settings", GG_STRING), SETTINGS))
        problem("INDEX_SETTINGS", "index build settings differ");
    identity(m + 6, "engram.index.program", &index->program, "INDEX_WORLD");
    identity(m + 7, "engram.index.revision", &index->revision, "INDEX_WORLD");
    for (i = 0; i < base->nmeta; ++i)
        if (!same_bytes(base->meta[i].raw, pack->meta[i].raw))
            problem("INDEX_BASE", "base metadata differs at '%s'", base->meta[i].name);
    if (!same_bytes(base->descriptors, pack->descriptors))
        problem("INDEX_TENSOR", "model descriptors differ");
    /* Both directories have checked their own aligned data start. */
    if (!same_bytes(base->data, pack->data))
        problem("INDEX_TENSOR", "model tensor bytes differ");
    objects = extension(m + 8, "engram.index.objects", GG_ARRAY);
    symbols = extension(m + 9, "engram.index.symbols", GG_ARRAY);
    scopes = extension(m + 10, "engram.index.scopes", GG_ARRAY);
    if (objects.size > GG_TABLE_LIMIT || symbols.size > GG_TABLE_LIMIT - objects.size ||
        scopes.size > GG_TABLE_LIMIT - objects.size - symbols.size)
        problem("INDEX_SIZE", "index tables exceed %u bytes", GG_TABLE_LIMIT);
    restore_index(index, objects, symbols, scopes);
}

static void publish(const GGUF *base, Index *index, const char *path)
{
    static const char suffix[] = ".index-XXXXXX";
    Slice output;
    size_t done = 0, n = strlen(path);
    int fd;
    char *name;
    file_name = path;
    if (!n || n > 4096) problem("GGUF_IO", "invalid output path");
    output = encode(base, index);
    if (atexit(cleanup)) problem("GGUF_IO", "cannot install output cleanup");
    name = allocate(n + sizeof suffix, 1);
    memcpy(name, path, n);
    memcpy(name + n, suffix, sizeof suffix);
    fd = mkstemp(name);
    if (fd < 0) problem("GGUF_IO", "cannot create private output: %s", strerror(errno));
    temporary = name;
    while (done < output.size) {
        ssize_t wrote = write(fd, output.data + done, output.size - done);
        if (wrote < 0 && errno == EINTR) continue;
        if (wrote <= 0) problem("GGUF_IO", "incomplete write at byte %zu", done);
        done += (size_t)wrote;
    }
    if (fsync(fd) || close(fd)) problem("GGUF_IO", "cannot finish private output");
    validate(base, index, name);
    file_name = path;
    if (link(name, path)) {
        int error = errno;
        problem(error == EEXIST ? "GGUF_EXISTS" : "GGUF_IO",
                "cannot publish new file: %s", strerror(error));
    }
    if (unlink(name)) problem("GGUF_IO", "published output but private link remains");
    temporary = NULL;
}

void gguf_command(const char *db, int argc, char **argv)
{
    int args = db ? 3 : 4;
    const char *op = argc ? argv[0] : "";
    GGUF *base;
    Index *index;
    if (!db && is(op, "check") && argc == 2) {
        (void)read_gguf(argv[1], 0);
        puts("ok");
        return;
    }
    if (!((argc == args && (is(op, "write") || is(op, "verify") || is(op, "list"))) ||
          (argc == args + 1 && (is(op, "value") || is(op, "facts"))) ||
          (argc > args && is(op, "eval"))))
        problem("USAGE", "expected gguf check BASE or [--db DB] gguf "
                "write|verify|list|facts|value|eval BASE [FILE] PACK [NAME [ARGS...]]");
    base = read_gguf(argv[1], 0);
    index = freeze_index(base, db, db ? NULL : argv[2]);
    if (is(op, "write"))
        publish(base, index, argv[args - 1]);
    else
        validate(base, index, argv[args - 1]);
    if (is(op, "list"))
        show_index(index);
    else if (is(op, "facts"))
        show_facts(index, argv[args]);
    else if (is(op, "value"))
        show_instance(index, argv[args]);
    else if (is(op, "eval"))
        evaluate(argv[args], argc - args - 1, argv + args + 1);
    else
        puts("ok");
}
