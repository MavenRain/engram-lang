#include "http.h"
#include <string.h>
#include <strings.h>

static void bad(void)
{
    problem("HTTP_REQUEST", "expected one local POST /api/generate");
}

static int local_host(const char *s)
{
    Nat port = 0;
    if (!strncasecmp(s, "localhost", 9) || !strncmp(s, "127.0.0.1", 9)) s += 9;
    else return 0;
    return !*s || (*s == ':' && decimal(s + 1, &port) && port && port <= 65535);
}

static int content_length(const char *s, Nat *out)
{
    Nat n = 0;
    if (*s < '1' || *s > '9') return 0;
    for (; *s; ++s) {
        if (*s < '0' || *s > '9') return 0;
        if (n <= REQUEST_BODY) n = 10u * n + (Nat)(*s - '0');
    }
    *out = n;
    return 1;
}

/* One request per connection. No continuation lines, duplicate fields,
   transfer encodings, header folding or unbounded reads. */
static size_t headers(FILE *input)
{
    static const char *const names[] = {
        "Host", "Content-Length", "Content-Type", "Connection",
        "User-Agent", "Accept", "Accept-Encoding"
    };
    char head[REQUEST_HEAD + 1], *line, *end;
    size_t at = 0;
    unsigned seen = 0;
    Nat length = 0;
    for (;;) {
        int c;
        if (at == REQUEST_HEAD) problem("HTTP_LIMIT", "header too large");
        c = getc(input);
        if (c == EOF || (c != '\r' && c != '\n' && c != '\t' && (c < 32 || c > 126))) bad();
        head[at++] = (char)c;
        if (at >= 4 && !memcmp(head + at - 4, "\r\n\r\n", 4)) break;
    }
    head[at] = 0;
    end = strstr(head, "\r\n");
    *end = 0;
    if (!is(head, "POST /api/generate HTTP/1.1")) bad();
    line = end + 2;
    while (*line != '\r') {
        char *value, *next;
        unsigned i;
        end = strstr(line, "\r\n");
        if (!end || strcspn(line, "\r\n") != (size_t)(end - line)) bad();
        next = end + 2;
        *end = 0;
        value = strchr(line, ':');
        if (!value) bad();
        *value++ = 0;
        value += strspn(value, " \t");
        while (end > value && (end[-1] == ' ' || end[-1] == '\t')) *--end = 0;
        if (!*value) bad();
        for (i = 0; i < sizeof names / sizeof names[0]; ++i)
            if (!strcasecmp(line, names[i])) break;
        if (i == sizeof names / sizeof names[0] || (seen & (1u << i))) bad();
        seen |= 1u << i;
        if (!i && !local_host(value)) bad();
        if (i == 1 && !content_length(value, &length)) bad();
        if (i == 2 && strcasecmp(value, "application/json")) bad();
        if (i == 3 && strcasecmp(value, "close")) bad();
        line = next;
    }
    if (line != head + at - 2 || (seen & 7u) != 7u || !length) bad();
    if (length > REQUEST_BODY) problem("HTTP_LIMIT", "body too large");
    return (size_t)length;
}

static void invalid(void)
{
    problem("HTTP_JSON", "expected model, prompt and stream false");
}

static void space(const char **at)
{
    *at += strspn(*at, " \t\r\n");
}

static int consume(const char **at, char c)
{
    space(at);
    if (**at != c) return 0;
    ++*at;
    return 1;
}

static unsigned escaped(const char **at)
{
    static const char marks[] = "\"\\/bfnrt";
    static const char values[] = "\"\\/\b\f\n\r\t";
    const char *mark;
    unsigned i, code = 0;
    if (!**at) invalid();
    mark = strchr(marks, **at);
    ++*at;
    if (mark) return (unsigned char)values[mark - marks];
    if ((*at)[-1] != 'u') invalid();
    for (i = 0; i < 4; ++i) {
        char c = **at;
        unsigned d = 0;
        if (c >= '0' && c <= '9') d = (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (unsigned)(c - 'a') + 10;
        else if (c >= 'A' && c <= 'F') d = (unsigned)(c - 'A') + 10;
        else invalid();
        code = 16 * code + d;
        ++*at;
    }
    if (!code || code > 127) invalid();
    return code;
}

static void string(const char **at, char *out, size_t cap, int *overflow)
{
    size_t n = 0;
    if (!consume(at, '"')) invalid();
    while (**at != '"') {
        unsigned c = (unsigned char)**at;
        if (c < 32 || c > 126) invalid();
        ++*at;
        if (c == '\\') c = escaped(at);
        if (n + 1 < cap) out[n++] = (char)c;
        else if (overflow) *overflow = 1;
        else invalid();
    }
    ++*at;
    out[n] = 0;
}

static void object(const char *at, Generate *request)
{
    unsigned seen = 0;
    memset(request, 0, sizeof *request);
    if (!consume(&at, '{')) invalid();
    do {
        char key[16];
        unsigned bit;
        string(&at, key, sizeof key, NULL);
        if (!consume(&at, ':')) invalid();
        space(&at);
        if (is(key, "model")) {
            bit = 1;
            string(&at, request->model, sizeof request->model, &request->model_overflow);
        } else if (is(key, "prompt")) {
            bit = 2;
            string(&at, request->prompt, sizeof request->prompt, &request->prompt_overflow);
        } else if (is(key, "stream") && !strncmp(at, "false", 5)) {
            bit = 4;
            at += 5;
        } else if (is(key, "raw") && !strncmp(at, "true", 4)) {
            bit = 8;
            at += 4;
        } else {
            invalid();
            return;
        }
        if (bit & seen) invalid();
        seen |= bit;
    } while (consume(&at, ','));
    if ((seen & 7u) != 7u || !consume(&at, '}')) invalid();
    space(&at);
    if (*at) invalid();
}

void read_generate(FILE *input, int framed, Generate *request)
{
    size_t size = headers(input);
    char body[REQUEST_BODY + 1];
    if (fread(body, 1, size, input) != size || (framed && getc(input) != EOF) ||
        ferror(input)) bad();
    if (memchr(body, 0, size)) invalid();
    body[size] = 0;
    object(body, request);
}

size_t format_http_head(char *buf, size_t cap, int status, size_t size)
{
    const char *reason = status == 200 ? "OK" : status == 400 ? "Bad Request" :
        status == 404 ? "Not Found" : status == 409 ? "Conflict" :
        status == 413 ? "Content Too Large" : status == 422 ? "Unprocessable Entity" :
        "Service Unavailable";
    int n = snprintf(buf, cap, "HTTP/1.1 %d %s\r\nContent-Type: application/json\r\n"
                     "Connection: close\r\nContent-Length: %zu\r\n\r\n",
                     status, reason, size);
    if (n <= 0 || (size_t)n >= cap) problem("HTTP_IO", "could not format HTTP header");
    return (size_t)n;
}

void write_http(FILE *stream, int status, Slice json)
{
    char head[160];
    size_t head_size = format_http_head(head, sizeof head, status, json.size);
    if (fwrite(head, 1, head_size, stream) != head_size ||
        fwrite(json.data, 1, json.size, stream) != json.size ||
        fflush(stream) || ferror(stream))
        problem("HTTP_IO", "could not finish HTTP frame");
}
