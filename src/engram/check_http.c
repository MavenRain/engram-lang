#include "report.h"
#ifndef ENGRAM_SAMPLER
#include "kernel.h"
#include "rpc_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define HEADER_CAP 4096u
#define BODY_CAP (8u * 1024u * 1024u)
#define EVENT_CAP 65536u

/* Only a process option can select a simulated payment. No request
   carries a credential. A completed refusal also costs one test cent. */
typedef enum {
    QUOTE, ACCEPTED, REFUSED, CUTOFF, INVALID, TOO_LARGE, EVENT_COUNT
} Event;

static const char *const labels[EVENT_COUNT] = {
    "quote", "accepted", "refused", "inconclusive", "invalid", "too-large"
};
static const char quote[] =
    "{\"error\":\"payment_required\",\"mode\":\"synthetic\",\"payable\":false,"
    "\"price\":{\"currency\":\"USD\",\"amount\":\"0.01\","
    "\"unit\":\"completed_check\"}}\n";

static void respond(Event event, const char *status, const char *body)
{
    printf("HTTP/1.1 %s\r\n"
           "Content-Type: application/json\r\n"
           "Cache-Control: no-store\r\n"
           "Connection: close\r\n"
           "X-Engram-Mode: synthetic\r\n"
           "X-Engram-Event: %s\r\n"
           "Content-Length: %zu\r\n\r\n%s", status, labels[event],
           strlen(body), body);
}

static int bad_request(int large)
{
    if (large)
        respond(TOO_LARGE, "413 Content Too Large", "{\"error\":\"too_large\"}\n");
    else
        respond(INVALID, "400 Bad Request", "{\"error\":\"invalid_request\"}\n");
    return 2;
}

/* Accept a single fixed method, path and local host. The decimal
   parser stops accumulating at the cap but checks every digit. */
static int length_field(const char *s, size_t *length)
{
    size_t n = 0;
    if (*s < '1' || *s > '9') return 0;
    for (; *s; ++s) {
        if (*s < '0' || *s > '9') return 0;
        if (n <= BODY_CAP) n = n * 10u + (unsigned)(*s - '0');
    }
    *length = n;
    return 1;
}

static int fields(char *head, size_t *length)
{
    static const char *const names[] = {
        "Host", "Content-Type", "Content-Length", "Connection", "Accept"
    };
    static const char *const values[] = {
        "localhost", "application/json", NULL, "close", "application/json"
    };
    char *end = strstr(head, "\r\n");
    unsigned seen = 0;
    *end = 0;
    if (strcmp(head, "POST /v1/check HTTP/1.1")) return 0;
    for (head = end + 2; *head != '\r'; head = end + 2) {
        char *colon, *value, *last;
        unsigned i;
        end = strstr(head, "\r\n");
        if (!end) return 0;
        *end = 0;
        colon = strchr(head, ':');
        if (!colon) return 0;
        *colon = 0;
        for (i = 0; i < sizeof names / sizeof *names; ++i)
            if (!strcasecmp(head, names[i])) break;
        if (i == sizeof names / sizeof *names || (seen & (1u << i))) return 0;
        seen |= 1u << i;
        value = colon + 1;
        while (*value == ' ' || *value == '\t') ++value;
        last = end;
        while (last > value && (last[-1] == ' ' || last[-1] == '\t')) --last;
        *last = 0;
        if (values[i]) {
            if (strcasecmp(value, values[i])) return 0;
        } else if (!length_field(value, length)) return 0;
    }
    return !strcmp(head, "\r\n") && (seen & 7u) == 7u;
}

static int check_body(char *body, size_t n, int simulate)
{
    const RpcValue *object, *source;
    CheckReport report;
    char *line;
    if (rpc_parse(body, n, &object) || object->kind != '{' || object->length != 1)
        return bad_request(0);
    source = rpc_field(object, "source");
    if (!source || source->kind != '"') return bad_request(0);
    if (source->length > SOURCE_BYTES) return bad_request(1);
    if (!simulate) {
        respond(QUOTE, "402 Payment Required", quote);
        return 0;
    }
    inspect_source(&report, NULL, source->data, source->length, NULL);
    if (report.status == 2) return bad_request(0);
    line = check_json(&report);
    if (!line) unknown("cannot allocate check report");
    if (report.status == 3)
        respond(CUTOFF, "503 Service Unavailable", line);
    else
        respond(report.status ? REFUSED : ACCEPTED, "200 OK", line);
    sqlite3_free(line);
    return report.status == 3 ? 3 : 0;
}

static int request(int simulate)
{
    char head[HEADER_CAP + 1u], *body;
    size_t n = 0, length = 0, got;
    int c, rc;
    for (;;) {
        c = getc(stdin);
        if (c == EOF) {
            if (ferror(stdin)) problem("IO", "cannot read request");
            return bad_request(0);
        }
        if (n == HEADER_CAP) return bad_request(1);
        if (c != '\r' && c != '\n' && c != '\t' && (c < 32 || c > 126))
            return bad_request(0);
        head[n++] = (char)c;
        if (n >= 4 && !memcmp(head + n - 4, "\r\n\r\n", 4)) break;
    }
    head[n] = 0;
    if (!fields(head, &length)) return bad_request(0);
    if (length > BODY_CAP) return bad_request(1);
    body = malloc(length);
    if (!body) unknown("cannot allocate request");
    got = fread(body, 1, length, stdin);
    c = getc(stdin);
    if (ferror(stdin)) {
        free(body);
        problem("IO", "cannot read request");
    }
    rc = (got == length && c == EOF) ? check_body(body, length, simulate)
                                      : bad_request(0);
    free(body);
    return rc;
}

/* Accept only the exact event vocabulary. Never echo a rejected row.
   Counts cover the supplied rows, with no deduplication or attribution. */
static int measure(void)
{
    unsigned totals[EVENT_COUNT] = {0}, count = 0, completed, i;
    char label[16];
    size_t n = 0;
    int c;
    while ((c = getc(stdin)) != EOF) {
        if (c != '\n') {
            if (c < 33 || c > 126 || n == sizeof label - 1) goto invalid;
            label[n++] = (char)c;
            continue;
        }
        label[n] = 0;
        for (i = 0; i < EVENT_COUNT; ++i) if (!strcmp(labels[i], label)) break;
        if (i == EVENT_COUNT || count == EVENT_CAP) goto invalid;
        ++totals[i];
        ++count;
        n = 0;
    }
    if (ferror(stdin)) problem("IO", "cannot read measurement");
    if (n) goto invalid;
    completed = totals[ACCEPTED] + totals[REFUSED];
    printf("{\"schema\":\"engram-measure-v1\",\"mode\":\"synthetic\","
           "\"requests\":%u,\"events\":{", count);
    for (i = 0; i < EVENT_COUNT; ++i)
        printf("%s\"%s\":%u", i ? "," : "", labels[i], totals[i]);
    printf("},\"completed\":%u,\"simulated_usd_cents\":%u,"
           "\"actual_agent_requests\":null,\"actual_payments_usd_cents\":null}\n",
           completed, completed);
    return 0;
invalid:
    problem("MEASURE_INPUT", "expected at most 65536 complete synthetic event lines");
    return 2;
}

int check_http(int argc, char **argv)
{
    if (!argc) return request(0);
    if (argc == 1 && is(*argv, "--simulate-payment")) return request(1);
    if (argc == 1 && is(*argv, "--measure")) return measure();
    if (argc == 1 && is(*argv, "--example")) {
        const char body[] = "{\"source\":\"def valid : Path Bool true true := refl\"}\n";
        printf("POST /v1/check HTTP/1.1\r\nHost: localhost\r\n"
               "Content-Type: application/json\r\nContent-Length: %zu\r\n\r\n%s",
               sizeof body - 1, body);
        return 0;
    }
    problem("USAGE", "expected check-http [--example|--simulate-payment|--measure]");
    return 2;
}
#endif
