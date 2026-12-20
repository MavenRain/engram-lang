#define _DARWIN_C_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include "native.h"
#include "http.h"
#include <string.h>
#include <unistd.h>

static FILE *pending;

void proxy_failure(int rc, const char *code)
{
    FILE *stream = pending;
    int status, size;
    char text[128];
    if (!stream) return;
    pending = NULL;
    status = rc == 3 ? 503 : is(code, "HTTP_MODEL") ? 404 :
        is(code, "HTTP_LIMIT") ? 413 :
        is(code, "HTTP_JSON") || is(code, "HTTP_REQUEST") || is(code, "SAMPLER_BITS") ? 400 : 409;
    size = snprintf(text, sizeof text, "{\"error\":\"%s\"}\n", code);
    if (size > 0 && (size_t)size < sizeof text)
        write_http(stream, status, (Slice){(const unsigned char *)text, (size_t)size});
}

static void check_prompt(const Target *t, const Generate *request)
{
    char prompt[PROMPT_NAME];
    unsigned i;
    int n = snprintf(prompt, sizeof prompt, "%s ids:", t->request.name);
    if (n < 0 || (size_t)n >= sizeof prompt) unknown("goal length");
    for (i = 0; i < t->request.history.count; ++i) {
        size_t left = sizeof prompt - (size_t)n;
        int wrote = snprintf(prompt + n, left, "%s%u", i ? "," : "", t->request.history.id[i]);
        if (wrote < 0 || (size_t)wrote >= left) unknown("prompt length");
        n += wrote;
    }
    if (request->prompt_overflow || !is(prompt, request->prompt))
        problem("HTTP_PROMPT", "goal or history IDs differ");
}

static void literal(Buffer *out, const char *s)
{
    append_bytes(out, s, strlen(s));
}

/* Map one byte to one scalar. This also gives arbitrary comment bytes
   a reversible JSON representation. The full trace retains the hex. */
static void quoted(Buffer *out, const unsigned char *p, size_t size)
{
    size_t i;
    static const char hex[] = "0123456789abcdef";
    literal(out, "\"");
    for (i = 0; i < size; ++i) {
        unsigned char c = p[i];
        if (c == '\n') literal(out, "\\n");
        else if (c == '\t') literal(out, "\\t");
        else if (c == '\r') literal(out, "\\r");
        else if (c == '"') literal(out, "\\\"");
        else if (c == '\\') literal(out, "\\\\");
        else if (c < 32 || c > 126) {
            char escape[6] = {'\\', 'u', '0', '0', hex[c >> 4], hex[c & 15]};
            append_bytes(out, escape, sizeof escape);
        } else append_bytes(out, p + i, 1);
    }
    literal(out, "\"");
}

static size_t finish_frame(FILE *stream)
{
    int failed = fflush(stream) || ferror(stream);
    long n = ftell(stream);
    if (fclose(stream) || failed || n < 1 || (unsigned long)n > REPLY_BYTES)
        unknown("incomplete or oversized reply");
    return (size_t)n;
}

static Slice response(const Target *t, const char *tape, int verify, const char *model)
{
    Verdict v = verdict(t->result->tree.v->total);
    unsigned char suffix[RESIDUAL_LIMIT];
    unsigned char *trace = allocate(REPLY_BYTES + 1, 1);
    unsigned char *frame = allocate(REPLY_BYTES + 1, 1);
    Buffer json = {allocate(REPLY_BYTES, 1), 0, REPLY_BYTES};
    FILE *stream = fmemopen(trace, REPLY_BYTES + 1, "w");
    char head[160];
    unsigned n;
    size_t size, head_size;
    if (!stream) unknown("cannot open trace buffer");
    n = write_sample(stream, t, tape, verify, suffix);
    size = finish_frame(stream);
    if (v == CERTIFIED) {
        literal(&json, "{\"model\":\"");
        literal(&json, model);
        literal(&json, "\",\"response\":");
        quoted(&json, suffix, n);
        literal(&json, ",\"done_reason\":\"stop\",");
    } else {
        literal(&json, v == NO_COMPLETION ? "{\"error\":\"no legal completion\"," :
                                               "{\"error\":\"legal but unsupported\",");
    }
    literal(&json, "\"engram_trace\":");
    quoted(&json, trace, size);
    literal(&json, v == CERTIFIED ? ",\"done\":true}\n" : "}\n");
    head_size = format_http_head(head, sizeof head, v == CERTIFIED ? 200 : 422, json.used);
    if (head_size > REPLY_BYTES || json.used > REPLY_BYTES - head_size)
        unknown("incomplete or oversized reply");
    memcpy(frame, head, head_size);
    memcpy(frame + head_size, json.data, json.used);
    return (Slice){frame, head_size + json.used};
}

void proxy_request(const char *path, Hash receipt, const char *op, char **argv)
{
    int local = is(op, "unix");
    int verify = is(op, "verify-reply");
    FILE *input = stdin, *output = stdout;
    Generate request;
    char model[MODEL_NAME];
    Directory dir;
    Target *t;
    Slice reply;
    if (local) local_stream(argv[0], &input, &output);
    if (!verify) pending = output;
    if (local) (void)alarm(15);
    read_generate(input, !local, &request);
    if (local) (void)alarm(0);
    snprintf(model, sizeof model, "engram-%s", show_hash(receipt));
    if (request.model_overflow || !is(model, request.model))
        problem("HTTP_MODEL", "model receipt differs");
    prepare_fills();
    dir = checked_directory(path, OLLAMA_BUNDLE, receipt);
    t = open_ollama(NULL, &dir, verify);
    check_prompt(t, &request);
    load_base(t->base, t->predict, t->index->base);
    reply = response(t, argv[local ? 1 : 0], verify, model);
    pending = NULL;
    if (verify) {
        if (!same_bytes(reply, read_limited(argv[1], REPLY_BYTES, 1)))
            problem("HTTP_REPLY", "reply differs from unshared replay");
        puts("ok");
    } else {
        if (local) (void)alarm(15);
        if (fwrite(reply.data, 1, reply.size, output) != reply.size || fflush(output) ||
            ferror(output)) problem("HTTP_IO", "incomplete HTTP output");
        if (local && (fclose(output) || fclose(input)))
            problem("HTTP_IO", "cannot close client streams");
    }
}
