#define _DARWIN_C_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include "gguf.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define STRING_LIMIT 65536u
#define ARRAY_LIMIT 65536u
#define ARRAY_WORK 131072u

Slice read_fd_limited(int fd, size_t limit)
{
    struct stat st;
    unsigned char *buf, extra;
    ssize_t n;
    size_t size, done = 0;
    if (fd < 0 || fstat(fd, &st) || !S_ISREG(st.st_mode)) {
        if (fd >= 0) (void)close(fd);
        problem("GGUF_IO", "expected a readable regular file");
    }
    if (st.st_size < 0 || (uint64_t)st.st_size > limit) {
        (void)close(fd);
        problem("GGUF_SIZE", "file exceeds %zu bytes", limit);
    }
    size = (size_t)st.st_size;
    buf = allocate(size + 1, 1);
    while (done < size) {
        n = read(fd, buf + done, size - done);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) {
            (void)close(fd);
            problem("GGUF_IO", "incomplete read at byte %zu", done);
        }
        done += (size_t)n;
    }
    do {
        n = read(fd, &extra, 1);
    } while (n < 0 && errno == EINTR);
    if (close(fd) || n != 0) problem("GGUF_IO", "read error or file grew");
    return (Slice){buf, size};
}

Slice read_limited(const char *path, size_t limit, int nofollow)
{
    int fd = open(path, O_RDONLY | O_NONBLOCK | (nofollow ? O_NOFOLLOW : 0));
    if (fd < 0) problem("GGUF_IO", "expected a readable regular file");
    return read_fd_limited(fd, limit);
}

Slice take(Reader *r, size_t n)
{
    Slice result;
    if (n > r->bytes.size - r->pos)
        problem(r->code, "need %zu bytes at byte %zu, have %zu",
                n, r->pos, r->bytes.size - r->pos);
    result.data = r->bytes.data + r->pos;
    result.size = n;
    r->pos += n;
    return result;
}

uint32_t little32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

uint32_t read32(Reader *r)
{
    return little32(take(r, 4).data);
}

uint64_t read64(Reader *r)
{
    const unsigned char *p = take(r, 8).data;
    return (uint64_t)little32(p) | ((uint64_t)little32(p + 4) << 32);
}

int same_bytes(Slice a, Slice b)
{
    return a.size == b.size && (!a.size || !memcmp(a.data, b.data, a.size));
}

int is_text(Slice a, const char *s)
{
    return same_bytes(a, (Slice){(const unsigned char *)s, strlen(s)});
}

size_t aligned_size(size_t n, size_t alignment)
{
    size_t mask = alignment - 1;
    if (n > GG_FILE_LIMIT || mask > SIZE_MAX - n)
        problem("GGUF_SIZE", "cannot align byte %zu", n);
    return (n + mask) & ~mask;
}

static void padding(Reader *r, size_t alignment)
{
    size_t i;
    Slice pad = take(r, aligned_size(r->pos, alignment) - r->pos);
    for (i = 0; i < pad.size; ++i)
        if (pad.data[i])
            problem("GGUF_PADDING", "nonzero padding at byte %zu", r->pos - pad.size + i);
}

/* Canonical UTF-8. Check the second byte against the leading byte
   before consuming the rest of a multibyte scalar. */
static int utf8(Slice s)
{
    size_t i = 0;
    while (i < s.size) {
        unsigned a = s.data[i++], b;
        size_t more_bytes;
        if (!a || a > 0xf4) return 0;
        if (a < 0x80) continue;
        if (a < 0xc2) return 0;
        more_bytes = a < 0xe0 ? 1u : a < 0xf0 ? 2u : 3u;
        if (more_bytes > s.size - i) return 0;
        b = s.data[i];
        if ((a == 0xe0 && b < 0xa0) || (a == 0xed && b >= 0xa0) ||
            (a == 0xf0 && b < 0x90) || (a == 0xf4 && b >= 0x90)) return 0;
        while (more_bytes) {
            if ((s.data[i++] & 0xc0) != 0x80) return 0;
            --more_bytes;
        }
    }
    return 1;
}

static Slice string_field(Reader *r, size_t limit)
{
    uint64_t n = read64(r);
    Slice s;
    if (n > limit)
        problem("GGUF_STRING", "string length at byte %zu exceeds %zu", r->pos - 8, limit);
    s = take(r, (size_t)n);
    if (!utf8(s)) problem("GGUF_STRING", "invalid UTF-8 or NUL at byte %zu", r->pos - s.size);
    return s;
}

static void read_name(Reader *r, char *out, size_t capacity, int reserved)
{
    Slice s = string_field(r, capacity - 1);
    size_t i;
    int empty = 1;
    for (i = 0; i < s.size; ++i) {
        unsigned c = s.data[i];
        if (c == '.') {
            if (empty) problem("GGUF_NAME", "empty name component at byte %zu", r->pos - s.size + i);
            empty = 1;
            continue;
        }
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-'))
            problem("GGUF_NAME", "invalid name byte at %zu", r->pos - s.size + i);
        empty = 0;
    }
    if (empty) problem("GGUF_NAME", "empty name component ending at byte %zu", r->pos);
    memcpy(out, s.data, s.size);
    out[s.size] = 0;
    if (reserved && (is(out, "engram") || !strncmp(out, "engram.", 7)))
        problem("GGUF_RESERVED", "reserved name '%s'", out);
}

static void finite_f32(Slice s, const char *name, size_t first)
{
    size_t i;
    for (i = 0; i < s.size; i += 4)
        if ((little32(s.data + i) & 0x7f800000u) == 0x7f800000u)
            problem("GGUF_FLOAT", "nonfinite F32 at '%s' element %zu", name, first + i / 4);
}

static Slice values(Reader *r, uint32_t tag, size_t n, const char *name)
{
    static const unsigned widths[] = {1, 1, 2, 2, 4, 4, 4, 1, 8, 0, 8, 8, 8};
    size_t i, start = r->pos;
    Slice v;
    if (tag > GG_F64 || tag == GG_ARRAY)
        problem("GGUF_TAG", "unsupported element tag %u for '%s'", (unsigned)tag, name);
    if (n > (r->bytes.size - start) / widths[tag])
        problem(r->code, "truncated '%s' at byte %zu", name, start);
    if (tag == GG_STRING) {
        for (i = 0; i < n; ++i) (void)string_field(r, STRING_LIMIT);
        return (Slice){r->bytes.data + start, r->pos - start};
    }
    v = take(r, n * widths[tag]);
    if (tag == GG_BOOL) {
        for (i = 0; i < n; ++i)
            if (v.data[i] > 1)
                problem("GGUF_BOOL", "invalid boolean at '%s' element %zu", name, i);
    } else if (tag == GG_F32) {
        finite_f32(v, name, 0);
    } else if (tag == GG_F64) {
        for (i = 0; i < n; ++i)
            if ((little32(v.data + 8*i + 4) & 0x7ff00000u) == 0x7ff00000u)
                problem("GGUF_FLOAT", "nonfinite F64 at '%s' element %zu", name, i);
    }
    return v;
}

static void metadata(Reader *r, GGUF *f, size_t i, size_t base_count)
{
    Metadata *m = &f->meta[i];
    size_t j, start = r->pos;
    read_name(r, m->name, sizeof m->name, i < base_count);
    for (j = 0; j < i; ++j)
        if (is(f->meta[j].name, m->name))
            problem("GGUF_DUPLICATE", "duplicate key '%s'", m->name);
    m->tag = read32(r);
    if (m->tag == GG_STRING) {
        m->value = string_field(r, STRING_LIMIT);
    } else if (m->tag == GG_ARRAY) {
        uint64_t count;
        m->element = read32(r);
        count = read64(r);
        if (m->element == GG_U8 || m->element == GG_I8) {
            if (count > GG_TABLE_LIMIT)
                problem("GGUF_COUNT", "byte array '%s' exceeds %u", m->name, GG_TABLE_LIMIT);
        } else {
            if (count > ARRAY_LIMIT || count > ARRAY_WORK - f->array_work)
                problem("GGUF_WORK", "array budget exceeded at '%s'", m->name);
            f->array_work += (size_t)count;
        }
        m->count = (size_t)count;
        m->value = values(r, m->element, m->count, m->name);
    } else {
        m->value = values(r, m->tag, 1, m->name);
    }
    m->raw = (Slice){r->bytes.data + start, r->pos - start};
    if (is(m->name, "general.alignment")) {
        if (i >= base_count || m->tag != GG_U32)
            problem("GGUF_ALIGNMENT", "alignment must be a base U32");
        f->alignment = little32(m->value.data);
        if (f->alignment < 8 || f->alignment > 128 || (f->alignment & (f->alignment - 1)))
            problem("GGUF_ALIGNMENT", "expected a power of two from 8 through 128");
    }
}

const Metadata *require_meta(const GGUF *f, const char *name, uint32_t tag)
{
    size_t i;
    for (i = 0; i < f->nmeta; ++i) {
        const Metadata *m = &f->meta[i];
        if (!is(name, m->name)) continue;
        if (m->tag != tag)
            problem("GGUF_TYPE", "key '%s' must have tag %u", name, (unsigned)tag);
        return m;
    }
    problem("GGUF_MISSING", "missing '%s'", name);
    return NULL;
}

static void descriptor(Reader *r, GGUF *f, size_t i, int keys)
{
    Tensor *t = &f->tensor[i];
    size_t j, elements = 1;
    uint64_t offset;
    read_name(r, t->name, sizeof t->name, !keys);
    if (keys == 1 && !is(t->name, GG_KEY_NAME))
        problem("MEMORY_TENSOR", "unexpected key tensor name");
    for (j = 0; j < i; ++j)
        if (is(f->tensor[j].name, t->name))
            problem("GGUF_DUPLICATE", "duplicate tensor '%s'", t->name);
    t->rank = read32(r);
    if (!t->rank || t->rank > 4)
        problem("GGUF_RANK", "invalid rank for '%s'", t->name);
    for (j = 0; j < t->rank; ++j) {
        t->axis[j] = read64(r);
        if (!t->axis[j] || t->axis[j] > f->limit / elements)
            problem("GGUF_EXTENT", "invalid extent %zu for '%s'", j, t->name);
        elements *= (size_t)t->axis[j];
    }
    if (read32(r) != (keys ? 26u : 0u))
        problem(keys ? "MEMORY_TENSOR" : "GGUF_BLOCK",
                "expected %s data for '%s'", keys ? "I32" : "F32", t->name);
    if (elements > f->limit / 4)
        problem("GGUF_EXTENT", "byte count too large for '%s'", t->name);
    t->size = elements * 4;
    offset = read64(r);
    /* An offset is relative to the data section. Validate the actual
       range there, after the entire directory and padding are present. */
    if (offset > f->limit || offset % f->alignment)
        problem("GGUF_OFFSET", "out of range or unaligned offset for '%s'", t->name);
    t->offset = (size_t)offset;
}

static void tensor_bytes(Reader *r, GGUF *f, size_t weights)
{
    size_t start, i;
    padding(r, f->alignment);
    start = r->pos;
    for (i = 0; i < f->ntensor; ++i) {
        const Tensor *t = &f->tensor[i];
        size_t expected = r->pos - start;
        if (t->offset < expected)
            problem("GGUF_OVERLAP", "overlap at tensor '%s'", t->name);
        if (t->offset != expected)
            problem("GGUF_OFFSET", "expected offset %zu for '%s'", expected, t->name);
        if (t->size > r->bytes.size - r->pos)
            problem("GGUF_TRUNCATED", "incomplete tensor '%s' at byte %zu", t->name, r->pos);
        if (i < weights) finite_f32(take(r, t->size), t->name, 0);
        else (void)take(r, t->size);
        padding(r, f->alignment);
    }
    if (r->pos != r->bytes.size)
        problem("GGUF_TRAILING", "unexpected bytes after offset %zu", r->pos);
    f->data = (Slice){r->bytes.data + start, r->pos - start};
}

#define STREAM_CHUNK (1024u * 1024u)

typedef struct {
    int fd;
    uint64_t pos, size;
    unsigned char *chunk;
    Sha3 hash;
} Stream;

/* Parse the header, the metadata and the tensor directory.
   Set f->limit before the call. Return the count of base keys. */
static size_t gguf_header(Reader *r, GGUF *f, PackageKind kind)
{
    uint64_t tensors, entries;
    size_t i, start, base_count, extra = kind == BASE_ONLY ? 0 : GG_INDEX_KEYS;
    int side = kind == WITH_SIDECAR;
    int target = side || kind == WITH_NATIVE;
    size_t weights = side ? 0 : GG_WEIGHTS;
    if (kind == WITH_MEMORY || kind == WITH_DECODE) extra += GG_MEMORY_KEYS;
    if (kind == WITH_DECODE) extra += GG_DECODE_KEYS;
    if (target) extra = GG_ADDITIONS;
    if (kind == WITH_STOCK) extra += GG_STOCK_KEYS;
    if (!is_text(take(r, 4), "GGUF")) problem("GGUF_MAGIC", "expected GGUF");
    if (read32(r) != 3) problem("GGUF_VERSION", "expected little-endian version 3");
    tensors = read64(r);
    entries = read64(r);
    if ((!side && !tensors) || tensors > GG_TENSOR_LIMIT)
        problem("GGUF_COUNT", "expected 1 to %u tensors", GG_TENSOR_LIMIT);
    if (target && (tensors < weights || tensors > weights + 4))
        problem("MEMORY_TENSOR", "wrong tensor count for target");
    if (side ? entries != extra : entries <= extra || entries > GG_META_LIMIT + extra)
        problem("GGUF_COUNT", "expected 1 to %u base keys and %zu additions",
                GG_META_LIMIT, extra);
    f->ntensor = (size_t)tensors;
    f->nmeta = (size_t)entries;
    f->alignment = 32;
    base_count = f->nmeta - extra;
    for (i = 0; i < f->nmeta; ++i) metadata(r, f, i, base_count);
    start = r->pos;
    for (i = 0; i < f->ntensor; ++i) {
        int key = (kind == WITH_MEMORY || kind == WITH_DECODE) && i == GG_WEIGHTS;
        descriptor(r, f, i, target && i >= weights ? 2 : key);
        if (i + 1 == weights) f->model_directory = r->pos - start;
    }
    f->descriptors = (Slice){r->bytes.data + start, r->pos - start};
    return base_count;
}

/* n is at most a file size, so the sum cannot wrap. */
static uint64_t aligned_wide(uint64_t n, size_t alignment)
{
    uint64_t mask = alignment - 1;
    return (n + mask) & ~mask;
}

/* Fill out with n bytes at file offset at. */
static void read_at(int fd, unsigned char *out, size_t n, uint64_t at)
{
    size_t done = 0;
    ssize_t got;
    while (done < n) {
        got = pread(fd, out + done, n - done, (off_t)(at + done));
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) {
            (void)close(fd);
            problem("GGUF_IO", "incomplete read at byte %zu", (size_t)(at + done));
        }
        done += (size_t)got;
    }
}

/* Hash the next n file bytes in chunks. A name with finite set asks
   for finite F32 values. No name asks for zero padding. */
static void stream_bytes(Stream *s, uint64_t n, const char *name, int finite)
{
    uint64_t done = 0;
    size_t i, step;
    while (done < n) {
        step = n - done < STREAM_CHUNK ? (size_t)(n - done) : STREAM_CHUNK;
        read_at(s->fd, s->chunk, step, s->pos);
        sha3_append(&s->hash, s->chunk, step);
        if (name && finite)
            finite_f32((Slice){s->chunk, step}, name, (size_t)(done / 4));
        for (i = 0; !name && i < step; ++i)
            if (s->chunk[i])
                problem("GGUF_PADDING", "nonzero padding at byte %zu",
                        (size_t)(s->pos + i));
        s->pos += step;
        done += step;
    }
}

static void stream_padding(Stream *s, size_t alignment)
{
    uint64_t pad = aligned_wide(s->pos, alignment) - s->pos;
    if (pad > s->size - s->pos)
        problem("GGUF_TRUNCATED", "need %zu bytes at byte %zu, have %zu",
                (size_t)pad, (size_t)s->pos, (size_t)(s->size - s->pos));
    stream_bytes(s, pad, NULL, 0);
}

/* A base above GG_FILE_LIMIT. Keep the header and the directory as a
   view. Walk the tensor data in chunks with the checks of
   tensor_bytes. The digest covers every file byte in order. */
static GGUF *stream_gguf(int fd, uint64_t size, PackageKind kind)
{
    GGUF *f = allocate(1, sizeof(GGUF));
    size_t view = size < GG_VIEW_LIMIT ? (size_t)size : GG_VIEW_LIMIT;
    unsigned char *bytes = allocate(view, 1), extra;
    size_t i, base_count, weights = kind == WITH_SIDECAR ? 0 : GG_WEIGHTS;
    uint64_t start;
    ssize_t got;
    Stream s = {fd, 0, size, NULL, {{0}, 0}};
    Reader r;
    read_at(fd, bytes, view, 0);
    f->size = size;
    f->limit = size;
    f->streamed = 1;
    r = (Reader){{bytes, view}, 0, size > view ? "GGUF_VIEW" : "GGUF_TRUNCATED"};
    base_count = gguf_header(&r, f, kind);
    start = aligned_wide(r.pos, f->alignment);
    if (start > view)
        problem(r.code, "header and directory exceed %zu bytes", view);
    for (i = r.pos; i < start; ++i)
        if (bytes[i]) problem("GGUF_PADDING", "nonzero padding at byte %zu", i);
    f->file = (Slice){bytes, (size_t)start};
    sha3_append(&s.hash, bytes, (size_t)start);
    s.pos = start;
    s.chunk = allocate(STREAM_CHUNK, 1);
    for (i = 0; i < f->ntensor; ++i) {
        const Tensor *t = &f->tensor[i];
        uint64_t expected = s.pos - start;
        if (t->offset < expected)
            problem("GGUF_OVERLAP", "overlap at tensor '%s'", t->name);
        if (t->offset != expected)
            problem("GGUF_OFFSET", "expected offset %zu for '%s'", (size_t)expected, t->name);
        if (t->size > size - s.pos)
            problem("GGUF_TRUNCATED", "incomplete tensor '%s' at byte %zu", t->name,
                    (size_t)s.pos);
        stream_bytes(&s, t->size, t->name, i < weights);
        stream_padding(&s, f->alignment);
    }
    if (s.pos != size)
        problem("GGUF_TRAILING", "unexpected bytes after offset %zu", (size_t)s.pos);
    do {
        got = pread(fd, &extra, 1, (off_t)size);
    } while (got < 0 && errno == EINTR);
    if (close(fd) || got != 0) problem("GGUF_IO", "read error or file grew");
    f->digest = sha3_finish(&s.hash);
    check_model(f, base_count, kind);
    /* Containment (AI choice, unreviewed). No consumer reads a streamed
       base yet, and f->data stays empty. A base above the limit that
       passes profile F keeps the old refusal. Remove this line when the
       consumers can take a streamed base. */
    problem("GGUF_SIZE", "file exceeds %zu bytes", (size_t)GG_FILE_LIMIT);
    return f;
}

/* SHA3-512 over every file byte. For an in-memory file this is
   digest_bytes(f->file). */
Hash base_digest(const GGUF *f)
{
    Sha3 s = {{0}, 0};
    if (f->streamed) return f->digest;
    sha3_append(&s, f->file.data, f->file.size);
    return sha3_finish(&s);
}

GGUF *read_gguf(const char *path, PackageKind kind)
{
    struct stat st;
    int fd;
    file_name = path;
    def_name = NULL;
    location = NULL;
    fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) problem("GGUF_IO", "expected a readable regular file");
    if (kind == BASE_ONLY && !fstat(fd, &st) && S_ISREG(st.st_mode) &&
        st.st_size > 0 && (uint64_t)st.st_size > GG_FILE_LIMIT)
        return stream_gguf(fd, (uint64_t)st.st_size, kind);
    return parse_gguf(read_fd_limited(fd, GG_FILE_LIMIT), kind);
}

GGUF *parse_gguf(Slice bytes, PackageKind kind)
{
    GGUF *f = allocate(1, sizeof(GGUF));
    size_t base_count;
    Reader r;
    if (bytes.size > GG_FILE_LIMIT) problem("GGUF_SIZE", "oversized model view");
    f->file = bytes;
    f->size = bytes.size;
    f->limit = GG_FILE_LIMIT;
    r = (Reader){f->file, 0, "GGUF_TRUNCATED"};
    base_count = gguf_header(&r, f, kind);
    check_model(f, base_count, kind);
    tensor_bytes(&r, f, kind == WITH_SIDECAR ? 0 : GG_WEIGHTS);
    return f;
}
