#ifndef ENGRAM_GGUF_H
#define ENGRAM_GGUF_H

#include "kernel.h"
#include "sha3.h"

/* All slices refer to immutable bytes in the checker arena. */
typedef struct {
    const unsigned char *data;
    size_t size;
} Slice;

typedef struct {
    Slice bytes;
    size_t pos;
    const char *code;
} Reader;

#define GG_FILE_LIMIT (16u * 1024u * 1024u)
#define GG_VIEW_LIMIT (64u * 1024u * 1024u)
#define GG_TABLE_LIMIT (8u * 1024u * 1024u)
#define GG_META_LIMIT 128u
#define GG_TENSOR_LIMIT 64u
#define GG_INDEX_KEYS 11u
#define GG_MEMORY_KEYS 19u
#define GG_DECODE_KEYS 28u
#define GG_TARGET_KEYS 9u
#define GG_STOCK_KEYS 10u
#define GG_ADDITIONS (GG_INDEX_KEYS + GG_MEMORY_KEYS + GG_DECODE_KEYS + GG_TARGET_KEYS)
#define GG_WEIGHTS 12u
#define GG_KEY_NAME "engram.memory.keys"
typedef enum {
    BASE_ONLY, WITH_INDEX, WITH_MEMORY, WITH_DECODE, WITH_NATIVE, WITH_SIDECAR, WITH_STOCK
} PackageKind;
#define GG_TOKEN_COUNT 264u

enum {
    GG_U8, GG_I8, GG_U16, GG_I16, GG_U32, GG_I32, GG_F32, GG_BOOL,
    GG_STRING, GG_ARRAY, GG_U64, GG_I64, GG_F64
};

typedef struct {
    char name[128];
    uint32_t tag, element;
    size_t count;
    Slice raw, value;
} Metadata;

typedef struct {
    char name[64];
    uint32_t rank;
    uint64_t axis[4];
    size_t offset, size;
} Tensor;

typedef struct {
    Slice file, descriptors, data;
    size_t nmeta, ntensor, alignment, model_directory;
    size_t array_work;
    uint64_t size, limit;
    int streamed;
    Hash digest;
    Metadata meta[GG_META_LIMIT + GG_ADDITIONS];
    Tensor tensor[GG_TENSOR_LIMIT];
    Hash tokenizer;
} GGUF;

Slice take(Reader *r, size_t n);
uint32_t read32(Reader *r);
uint64_t read64(Reader *r);
uint32_t little32(const unsigned char *p);
int same_bytes(Slice a, Slice b);
int is_text(Slice a, const char *s);
size_t aligned_size(size_t n, size_t alignment);
GGUF *parse_gguf(Slice bytes, PackageKind kind);
Slice read_fd_limited(int fd, size_t limit);
Slice read_limited(const char *path, size_t limit, int nofollow);
GGUF *read_gguf(const char *path, PackageKind kind);
Hash base_digest(const GGUF *f);
const Metadata *require_meta(const GGUF *f, const char *name, uint32_t tag);
void check_model(GGUF *f, size_t base_count, PackageKind kind);
void gguf_command(const char *db, int argc, char **argv);

#endif
