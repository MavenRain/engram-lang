#include "rpc_json.h"
#include "report.h"
#include <string.h>

#define RPC_VALUES 4096
#define RPC_DEPTH 32

typedef struct {
    char *p, *end;
    size_t count;
    int duplicate;
} Reader;

static RpcValue nodes[RPC_VALUES];

static int take(Reader *r, char c)
{
    if (r->p == r->end || *r->p != c) return 0;
    ++r->p;
    return 1;
}

static void spaces(Reader *r)
{
    while (take(r, ' ') || take(r, '\t') || take(r, '\r') || take(r, '\n')) {}
}

static int hex(Reader *r, unsigned *code)
{
    int i;
    *code = 0;
    for (i = 0; i < 4; ++i) {
        unsigned c;
        if (r->p == r->end) return 0;
        c = (unsigned char)*r->p++;
        if (c >= '0' && c <= '9') c -= '0';
        else if (c >= 'a' && c <= 'f') c -= 'a' - 10;
        else if (c >= 'A' && c <= 'F') c -= 'A' - 10;
        else return 0;
        *code = 16 * *code + c;
    }
    return 1;
}

static int escape(Reader *r, char **dest)
{
    char *out = *dest;
    unsigned u;
    if (r->p == r->end) return 0;
    switch (*r->p++) {
    case '\\': case '/': case '"': *out++ = r->p[-1]; break;
    case 'b': *out++ = '\b'; break;
    case 'f': *out++ = '\f'; break;
    case 'n': *out++ = '\n'; break;
    case 'r': *out++ = '\r'; break;
    case 't': *out++ = '\t'; break;
    case 'u':
        if (!hex(r, &u)) return 0;
        if (u >= 0xd800 && u <= 0xdbff) {
            unsigned low;
            if (!take(r, '\\') || !take(r, 'u') || !hex(r, &low) ||
                low < 0xdc00 || low > 0xdfff) return 0;
            u = 0x10000 + ((u - 0xd800) << 10) + low - 0xdc00;
        } else if (u >= 0xdc00 && u <= 0xdfff) return 0;
        if (u < 0x80) *out++ = (char)u;
        else {
            if (u < 0x800) *out++ = (char)(0xc0 | (u >> 6));
            else {
                if (u < 0x10000) *out++ = (char)(0xe0 | (u >> 12));
                else {
                    *out++ = (char)(0xf0 | (u >> 18));
                    *out++ = (char)(0x80 | ((u >> 12) & 63));
                }
                *out++ = (char)(0x80 | ((u >> 6) & 63));
            }
            *out++ = (char)(0x80 | (u & 63));
        }
        break;
    default: return 0;
    }
    *dest = out;
    return 1;
}

/* Decoding never overtakes the input cursor. */
static int string_value(Reader *r, RpcValue *v)
{
    char *out = ++r->p;
    v->data = out;
    while (!take(r, '"')) {
        if (r->p == r->end || (unsigned char)*r->p < 32) return 0;
        if (take(r, '\\')) {
            if (!escape(r, &out)) return 0;
        } else {
            size_t n = utf8_width((unsigned char *)r->p, (size_t)(r->end - r->p));
            if (!n) return 0;
            while (n--) *out++ = *r->p++;
        }
    }
    v->length = (size_t)(out - v->data);
    return 1;
}

static int digits(Reader *r)
{
    char *start = r->p;
    while (r->p != r->end && *r->p >= '0' && *r->p <= '9') ++r->p;
    return start != r->p;
}

/* Preserve integer IDs exactly, without a host number conversion. */
static int number(Reader *r, RpcValue *v)
{
    v->data = r->p;
    v->kind = 'i';
    take(r, '-');
    if (!take(r, '0') && !digits(r)) return 0;
    if (take(r, '.')) {
        v->kind = 'd';
        if (!digits(r)) return 0;
    }
    if (take(r, 'e') || take(r, 'E')) {
        v->kind = 'd';
        if (!take(r, '+')) take(r, '-');
        if (!digits(r)) return 0;
    }
    v->length = (size_t)(r->p - v->data);
    return 1;
}

static int literal(Reader *r, const char *text)
{
    while (*text) if (!take(r, *text++)) return 0;
    return 1;
}

static int item(Reader *r, unsigned depth)
{
    RpcValue *v;
    spaces(r);
    if (r->count >= RPC_VALUES || depth > RPC_DEPTH || r->p == r->end)
        return 0;
    v = &nodes[r->count++];
    *v = (RpcValue){0};
    v->kind = *r->p;
    if (v->kind == '{' || v->kind == '[') {
        char end = v->kind == '{' ? '}' : ']';
        ++r->p;
        spaces(r);
        if (!take(r, end)) {
            do {
                if (v->kind == '{') {
                    const RpcValue *key = &nodes[r->count], *prev;
                    spaces(r);
                    if (r->p == r->end || *r->p != '"' || !item(r, depth+1))
                        return 0;
                    for (prev = v+1; prev < key; prev = (prev+1)->next)
                        if (prev->length == key->length &&
                            !memcmp(prev->data, key->data, key->length))
                            r->duplicate = 1;
                    spaces(r);
                    if (!take(r, ':')) return 0;
                }
                if (!item(r, depth+1)) return 0;
                ++v->length;
                spaces(r);
            } while (take(r, ','));
            if (!take(r, end)) return 0;
        }
    } else if (v->kind == '"') {
        if (!string_value(r, v)) return 0;
    } else if (v->kind == 't' || v->kind == 'f' || v->kind == 'n') {
        if (!literal(r, v->kind == 't' ? "true" :
                        v->kind == 'f' ? "false" : "null")) return 0;
    } else if (!number(r, v)) return 0;
    v->next = &nodes[r->count];
    return 1;
}

int rpc_parse(char *frame, size_t n, const RpcValue **result)
{
    Reader r = {frame, frame+n, 0, 0};
    if (!item(&r, 0)) return -32700;
    spaces(&r);
    if (r.p != r.end) return -32700;
    if (r.duplicate) return -32600;
    *result = nodes;
    return 0;
}

int rpc_is(const RpcValue *v, const char *text)
{
    return v && v->kind == '"' && v->length == strlen(text) &&
           !memcmp(v->data, text, v->length);
}

const RpcValue *rpc_field(const RpcValue *v, const char *name)
{
    const RpcValue *key;
    if (!v || v->kind != '{') return NULL;
    for (key = v+1; key < v->next; key = (key+1)->next)
        if (rpc_is(key, name)) return key+1;
    return NULL;
}
