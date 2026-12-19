#include "index.h"
#include <string.h>

/* GGUF and index records are little endian. Definition key framing
   remains the separate version 1 encoding in canon.c. */
static void encode32(unsigned char *p, uint32_t n)
{
    int i;
    for (i = 0; i < 4; ++i) {
        p[i] = (unsigned char)n;
        n >>= 8;
    }
}

void append_bytes(Buffer *b, const void *p, size_t n)
{
    if (n > b->limit - b->used) {
        if (!b->data)
            problem("GGUF_SIZE", "output would exceed %u bytes", GG_FILE_LIMIT);
        unknown("index byte limit reached");
    }
    if (n && b->data) memcpy(b->data + b->used, p, n);
    b->used += n;
}

void append32(Buffer *b, uint32_t n)
{
    unsigned char p[4];
    encode32(p, n);
    append_bytes(b, p, sizeof p);
}

void append64(Buffer *b, uint64_t n)
{
    append32(b, (uint32_t)n);
    append32(b, (uint32_t)(n >> 32));
}

void append_text(Buffer *b, const char *s)
{
    size_t n = strlen(s);
    if (n > UINT32_MAX) unknown("oversized index text");
    append32(b, (uint32_t)n);
    append_bytes(b, s, n);
}

void append_key(Buffer *b, Hash key)
{
    append_bytes(b, key.bytes, HASH_BYTES);
}

size_t open_field(Buffer *b)
{
    size_t start = b->used;
    append32(b, 0);
    return start;
}

void fill_word(Buffer *b, size_t at, uint32_t n)
{
    if (at > b->used || b->used - at < 4) unknown("missing index field");
    encode32(b->data + at, n);
}

Slice close_field(Buffer *b, size_t at)
{
    if (at > b->used || b->used - at < 4 || b->used - at - 4 > UINT32_MAX)
        unknown("invalid index field length");
    fill_word(b, at, (uint32_t)(b->used - at - 4));
    return (Slice){b->data + at + 4, b->used - at - 4};
}

void hash_word(Sha3 *s, uint32_t n)
{
    unsigned char p[4];
    encode32(p, n);
    sha3_append(s, p, sizeof p);
}

Hash digest_bytes(Slice data)
{
    Sha3 s = {{0}, 0};
    sha3_append(&s, data.data, data.size);
    return sha3_finish(&s);
}
