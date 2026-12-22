#include "kernel.h"
#include "canon.h"
#include "report.h"
#include "evidence.h"
#ifdef ENGRAM_SAMPLER
#include "native.h"
#endif
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARENA_BYTES (128u * 1024u * 1024u)
#define CHECK_BUDGET 4000000u

const char *file_name;
Token *location;
const char *def_name;
void (*diagnostic_context)(void);

static unsigned char *arena;
static size_t used;
static unsigned budget = CHECK_BUDGET;
static jmp_buf *catch_refusal;
static const char *refused;
CheckReport *progress;
static jmp_buf source_error;

static void save_error(int rc, const char *code)
{
    progress->status = rc;
    progress->code = code;
    progress->file = file_name;
    progress->name = def_name && *def_name ? def_name : NULL;
    progress->line = location ? location->line : 1;
    progress->column = location ? location->column : 1;
}

static void diagnostic(int rc, const char *code, const char *fmt, va_list ap)
{
    if (progress) {
        save_error(rc, code);
        vsnprintf(progress->message, sizeof progress->message, fmt, ap);
        return;
    }
    fprintf(stderr, "engram: %s: %s: %s:%u:%u: ", code,
            def_name && *def_name ? def_name : "-", file_name ? file_name : "-",
            location ? location->line : 1, location ? location->column : 1);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    if (diagnostic_context) diagnostic_context();
#ifdef ENGRAM_SAMPLER
    proxy_failure(rc, code);
#endif
    exit(rc);
}

void fail(const char *code, const char *fmt, ...)
{
    va_list ap;
    if (catch_refusal) {
        if (!strncmp(code, "ARITH_", 6) || is(code, "DENOMINATOR"))
            unknown("arithmetic refusal during a completion check");
        if (!strncmp(code, "BOUND_", 6))
            unknown("checker bound reached during a completion check");
        refused = code;
        longjmp(*catch_refusal, 1);
    }
    va_start(ap, fmt);
    diagnostic(1, code, fmt, ap);
    va_end(ap);
    longjmp(source_error, 1);
}

void problem(const char *code, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    diagnostic(2, code, fmt, ap);
    va_end(ap);
    longjmp(source_error, 1);
}

void unknown(const char *why)
{
    if (progress) {
        save_error(3, "INCONCLUSIVE");
        snprintf(progress->message, sizeof progress->message, "%s", why);
        longjmp(source_error, 1);
    }
    fprintf(stderr, "engram: INCONCLUSIVE: %s: %s:%u:%u: %s\n",
            def_name && *def_name ? def_name : "-", file_name ? file_name : "-",
            location ? location->line : 1, location ? location->column : 1, why);
    if (diagnostic_context) diagnostic_context();
#ifdef ENGRAM_SAMPLER
    proxy_failure(3, "INCONCLUSIVE");
#endif
    exit(3);
}

void charge(void)
{
    if (!budget)
        unknown("checker work limit reached");
    --budget;
}

void *allocate(size_t count, size_t width)
{
    size_t n;
    void *p;
    charge();
    if (!width || count > (ARENA_BYTES - used) / width)
        unknown("checker storage limit reached");
    n = (count * width + 15u) & ~(size_t)15u;
    p = arena + used;
    used += n;
    return p;
}

size_t arena_mark(void)
{
    return used;
}

void release_since(size_t mark)
{
    if (mark > used) unknown("invalid arena mark");
    memset(arena + mark, 0, used - mark);
    used = mark;
}

/* The only recoverable exception is an ordinary guest refusal.
   Candidate checks own no resources outside this arena. Input errors,
   exhaustion and internal faults still abort the entire query. */
const char *decide_filling(void (*check)(void *), void *data, unsigned *fuel)
{
    jmp_buf point_;
    unsigned saved = budget;
    size_t mark = arena_mark();
    const char *source = file_name, *name = def_name;
    Token *where = location;
    if (catch_refusal || diagnostic_context) unknown("nested candidate check");
    budget = CHECK_BUDGET;
    refused = NULL;
    catch_refusal = &point_;
    if (setjmp(point_) == 0) check(data);
    catch_refusal = NULL;
    file_name = source;
    def_name = name;
    location = where;
    release_since(mark);
    if (CHECK_BUDGET - budget > *fuel) unknown("decoder check limit reached");
    *fuel -= CHECK_BUDGET - budget;
    budget = saved;
    return refused;
}

int is(const char *x, const char *y)
{
    return !strcmp(x, y);
}

static void source_bytes(const char *source, size_t n)
{
    const char *nul;
    if (n > SOURCE_BYTES)
        problem("IO_SIZE", "source exceeds %d bytes", SOURCE_BYTES);
    nul = memchr(source, 0, n);
    if (nul) {
        Token at = {"", 1, 1, 0};
        if (progress) {
            const char *p;
            for (p = source; p < nul; ++p) {
                if (*p == '\n') {
                    ++at.line;
                    at.column = 1;
                } else ++at.column;
            }
            location = &at;
        }
        fail("LEX_BYTE", "NUL byte in source");
    }
}

char *read_source(void)
{
    FILE *in;
    size_t n;
    char *source = allocate(SOURCE_BYTES + 1, 1);
    in = fopen(file_name, "rb");
    if (!in)
        problem("IO", "cannot open input");
    n = fread(source, 1, SOURCE_BYTES + 1, in);
    if (ferror(in)) {
        fclose(in);
        problem("IO", "cannot read input");
    }
    if (fclose(in))
        problem("IO", "cannot read input");
    source_bytes(source, n);
    return source;
}

#ifndef ENGRAM_SAMPLER
/* A source request owns a fresh arena and has no store or model.
   Diagnostic fields and formatted text live until the next request. */
void inspect_source(CheckReport *report, const char *file,
                    const char *source, size_t n, const char **formatted)
{
    release_since(0);
    reset_values();
    memset(defs, 0, sizeof defs);
    def_count = 0;
    def_name = NULL;
    location = NULL;
    budget = CHECK_BUDGET;
    file_name = file;
    *report = (CheckReport){0};
    progress = report;
    if (setjmp(source_error) == 0) {
        if (source) {
            char *copy = allocate(SOURCE_BYTES + 1, 1);
            source_bytes(source, n);
            memcpy(copy, source, n);
            parse(copy);
        } else {
            if (!file) problem("USAGE", "expected check --json FILE");
            parse(read_source());
        }
        check_program();
        if (formatted) *formatted = format_source();
    }
    progress = NULL;
    location = NULL;
    def_name = NULL;
}

static int check_file(const char *file)
{
    CheckReport report;
    char *line;
    inspect_source(&report, file, NULL, 0, NULL);
    line = check_json(&report);
    if (!line) unknown("cannot allocate check report");
    fputs(line, stdout);
    sqlite3_free(line);
    return report.status;
}

static void format_file(int argc, char **argv)
{
    int compare = argc == 4 && is(argv[2], "--check");
    const char *source, *formatted;
    if (!compare && (argc != 3 || is(argv[2], "--check")))
        problem("USAGE", "expected fmt [--check] FILE");
    file_name = argv[argc-1];
    source = read_source();
    parse(source);
    check_program();
    formatted = format_source();
    if (!compare) {
        fputs(formatted, stdout);
    } else if (!is(source, formatted)) {
        def_name = NULL;
        location = NULL;
        fail("FMT_DIFF", "run fmt FILE to see the canonical source");
    }
}

static void commands(int argc, char **argv)
{
    int check = argc == 3 && is(argv[1], "check");
    int eval = argc >= 4 && is(argv[1], "eval");
    int hash = argc == 3 && is(argv[1], "hash");
    int db = argc >= 4 && is(argv[1], "--db");
    int gguf = argc >= 2 && is(argv[1], "gguf");
    if (argc >= 2 && is(argv[1], "fmt")) {
        format_file(argc, argv);
        return;
    }
    if (argc == 2 && is(argv[1], "mcp")) {
        serve_mcp();
        return;
    }
    if ((argc >= 2 && is(argv[1], "proof")) || (db && is(argv[3], "proof"))) {
        int at = db ? 4 : 2;
        proof_command(db ? argv[2] : NULL, argc - at, argv + at);
        return;
    }
    if (!check && !eval && !hash && !db && !gguf)
        problem("USAGE", "expected check FILE, hash FILE, eval FILE NAME [ARGS...], "
                "gguf COMMAND or --db DB COMMAND");
    file_name = argv[2];
    if (gguf) {
        gguf_command(NULL, argc - 2, argv + 2);
    } else if (db && is(argv[3], "gguf")) {
        gguf_command(argv[2], argc - 4, argv + 4);
    } else if (db) {
        store_command(argv[2], argc - 3, argv + 3);
    } else {
        parse(read_source());
        check_program();
        if (eval)
            evaluate(argv[3], argc - 4, argv + 4);
        else if (hash)
            hash_program();
        else
            puts("ok");
    }
}
#endif

int main(int argc, char **argv)
{
    int rc = 0;
    arena = calloc(1, ARENA_BYTES);
    if (!arena)
        unknown("cannot allocate checker arena");
#ifdef ENGRAM_SAMPLER
    consume_target(argc - 1, argv + 1);
#else
    if (argc >= 3 && is(argv[1], "check") && is(argv[2], "--json"))
        rc = check_file(argc == 4 ? argv[3] : NULL);
    else if (argc >= 2 && is(argv[1], "check-http"))
        rc = check_http(argc - 2, argv + 2);
    else
        commands(argc, argv);
#endif
    if (fflush(stdout) || ferror(stdout))
        problem("IO", "cannot write result");
    free(arena);
    return rc;
}
