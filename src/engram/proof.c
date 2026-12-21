#include "evidence.h"
#include <stdlib.h>
#include <string.h>

#define REPORT_CAP (1024u * 1024u)
#define PROFILE "engram.execution.1"
#define SYSTEM "sha3-512,2013265921,u^4=31,n=1024,lde=16384,fri=2,queries=512"

typedef enum { NATIVE_RUN, SIDECAR_RUN, OLLAMA_RUN, STOCK_RUN, FORWARD_RUN } Role;

typedef struct {
    const char *label, *base_path, *member, *input, *position, *proof;
    Role role;
    unsigned given;
    const GGUF *base;
    Hash receipt, statement;
    Slice report;
} Public;

static void usage(void)
{
    problem("USAGE", "expected proof claim|prove|verify|current ROLE and complete public inputs");
}

static void part(Sha3 *s, Slice bytes)
{
    if (bytes.size > UINT32_MAX) unknown("statement field length");
    hash_word(s, (uint32_t)bytes.size);
    sha3_append(s, bytes.data, bytes.size);
}

static void text_part(Sha3 *s, const char *text)
{
    part(s, (Slice){(const unsigned char *)text, strlen(text)});
}

/* Construction needs no proof, private directory, input file or DB.
   The verifier takes both this pin and the actual public inputs. */
static Hash statement_digest(const Public *p)
{
    Sha3 s = {{0}, 0};
    text_part(&s, PROFILE);
    text_part(&s, SYSTEM);
    text_part(&s, p->label);
    part(&s, (Slice){p->receipt.bytes, HASH_BYTES});
    text_part(&s, p->input);
    text_part(&s, p->position ? p->position : "");
    part(&s, p->report);
    return sha3_finish(&s);
}

static Hash public_pin(const char *text)
{
    Hash h;
    if (!hash_read(text, &h)) problem("PROOF_PIN", "expected 128 lowercase hex digits");
    return h;
}

static Slice read_public(const char *path, size_t cap)
{
    Slice bytes;
    file_name = path;
    bytes = read_limited(path, cap, 1);
    if (!bytes.size) problem("PROOF_INPUT", "empty input");
    file_name = NULL;
    return bytes;
}

static void role_of(Public *p, const char *label)
{
    const char *kind = label;
    p->label = label;
    if (!strncmp(label, "given-", 6)) {
        p->given = 1;
        kind += 6;
    }
    if (is(kind, "native")) p->role = NATIVE_RUN;
    else if (is(kind, "sidecar")) p->role = SIDECAR_RUN;
    else if (is(kind, "ollama")) p->role = OLLAMA_RUN;
    else if (!p->given && is(kind, "stock")) {
        p->role = STOCK_RUN;
        p->given = 2;
    } else if (!p->given && is(kind, "forward")) p->role = FORWARD_RUN;
    else usage();
}

/* Use exactly the writing inputs after the public result, claim and
   proof. The final four parameters and all secondary inputs stay in
   the S8 order. Never let a portable receipt stand for a live store. */
static void current(Public *p, const char *db, int argc, char **argv)
{
    int at = db ? 3 : 4;
    int tail = argc - 5 - (p->role == OLLAMA_RUN ? 1 : 0);
    const char *proxy = NULL;
    size_t mark;
    if (p->role == FORWARD_RUN ||
        (p->role == STOCK_RUN ? tail != at+4 : tail < at+6)) usage();
    p->input = argv[2];
    p->report = read_public(argv[3], REPORT_CAP);
    p->statement = public_pin(argv[4]);
    p->proof = argv[5];
    argc -= 5;
    argv += 5;
    if (p->role == OLLAMA_RUN) {
        proxy = argv[1];
        --argc;
        ++argv;
    }
    p->member = argv[at];
    p->base = read_gguf(argv[1], BASE_ONLY);
    mark = arena_mark();
    if (p->role == STOCK_RUN) {
        Directory d = compile_stock(p->base, db, argv);
        p->receipt = directory_hash(&d);
    } else if (p->role == OLLAMA_RUN) {
        Directory d = compile_ollama(p->base, db, proxy, argc, argv);
        p->receipt = directory_hash(&d);
    } else {
        PackageKind kind = p->role == SIDECAR_RUN ? WITH_SIDECAR : WITH_NATIVE;
        p->receipt = digest_bytes(compile_target(p->base, db, kind, argc, argv));
    }
    release_since(mark);
    file_name = NULL;
    location = NULL;
    def_name = NULL;
}

static void portable(Public *p, int argc, char **argv, int claim)
{
    int at = 2;
    int forward = p->role == FORWARD_RUN, side = p->role == SIDECAR_RUN;
    if (argc != 5 + forward + (claim ? 0 : 3 + side)) usage();
    if (!claim) {
        if (side) p->base_path = argv[at++];
        p->member = argv[at++];
    }
    p->receipt = public_pin(argv[at++]);
    p->input = argv[at++];
    if (forward) p->position = argv[at++];
    p->report = read_public(argv[at++], REPORT_CAP);
    if (!claim) {
        p->statement = public_pin(argv[at++]);
        p->proof = argv[at];
    }
}

static void forward_report(FILE *out, const Public *p)
{
    const GGUF *base = parse_gguf(read_public(p->member, GG_FILE_LIMIT), BASE_ONLY);
    Predictor *model;
    Tokens tokens;
    Nat pos;
    unsigned i;
    if (!hash_same(p->receipt, digest_bytes(base->file)))
        problem("PROOF_MODEL", "forward base differs");
    model = predictor(base);
    tokens = history_tokens(model, p->input);
    if (!decimal(p->position, &pos) || pos > tokens.count ||
        (p->position[0] == '0' && p->position[1]))
        problem("POSITION", "expected an input position including BOS");
    for (i = 0; i <= pos; ++i) advance(model, i ? tokens.id[i-1] : BOS_ID);
    forecast(model);
    require_number(recording->forward, pos + 1);
    require_number(recording->forecast, 1);
    write_forward(out, model);
}

static void execute(FILE *out, const Public *p)
{
    Target *t;
    unsigned i;
    event_text(EV_POLICY, p->label);
    event_hash(EV_ARTIFACT, p->receipt);
    if (p->role == FORWARD_RUN) {
        forward_report(out, p);
        return;
    }
    if (p->role == OLLAMA_RUN || p->role == STOCK_RUN) {
        int stock = p->role == STOCK_RUN;
        Directory dir = checked_directory(p->member, stock ? STOCK_EXPORT : OLLAMA_BUNDLE,
                                          p->receipt);
        for (i = 0; i < (stock ? 5u : 3u); ++i)
            event_hash(EV_PROOF_MEMBER, digest_bytes(dir.member[i]));
        if (stock) {
            Stock *s = open_stock(p->base, &dir);
            unsigned before = recording->fillings;
            write_stock_result(out, s, p->input);
            require_number(recording->fillings, before + 1);
            if (recording->sites || recording->draws) unknown("D7 judgment in stock trace");
            return;
        }
        t = open_ollama(p->base, &dir, 0);
    } else {
        PackageKind kind = p->role == SIDECAR_RUN ? WITH_SIDECAR : WITH_NATIVE;
        const GGUF *base = p->base;
        Slice member;
        if (p->role == SIDECAR_RUN && !base)
            base = parse_gguf(read_public(p->base_path, GG_FILE_LIMIT), BASE_ONLY);
        member = read_public(p->member, GG_FILE_LIMIT);
        t = replay_target(parse_gguf(member, kind), kind, base, p->receipt, 0);
    }
    execution_report(out, t, p->input);
}

static void derive(Evidence *e, const Public *p)
{
    unsigned char *bytes = allocate(p->report.size, 1);
    FILE *out = tmpfile();
    int different;
    if (!out) problem("PROOF_IO", "cannot create private result stream");
    equations_init(&e->gates);
    e->given = p->given;
    recording = e;
    execute(out, p);
    if (ferror(out) || fflush(out) || fseek(out, 0, SEEK_SET))
        problem("PROOF_IO", "incomplete execution output");
    different = fread(bytes, 1, p->report.size, out) != p->report.size ||
                fgetc(out) != EOF || memcmp(bytes, p->report.data, p->report.size);
    if (ferror(out) || fclose(out)) problem("PROOF_IO", "cannot reread execution output");
    if (different) problem("PROOF_RESULT", "complete report differs");
    require_bytes((Slice){bytes, p->report.size}, p->report);
    if (p->role != STOCK_RUN && (!e->forecast || (e->fixture && !e->forward)))
        unknown("incomplete prediction trace");
    if (p->role != FORWARD_RUN && (!e->definitions || !e->checks || e->restored != 1))
        unknown("incomplete compilation trace");
    recording = NULL;
}

void proof_command(const char *db, int argc, char **argv)
{
    Public p = {0};
    Evidence e = {0};
    Slice proof = {NULL, 0};
    size_t mark;
    int claim, prove, fresh;
    if (argc < 2) usage();
    role_of(&p, argv[1]);
    claim = is(argv[0], "claim");
    prove = is(argv[0], "prove");
    fresh = is(argv[0], "current");
    if (db && !fresh) usage();
    if (!claim && !prove && !fresh && !is(argv[0], "verify")) usage();
    if (!claim && p.role != FORWARD_RUN) prepare_fills();
    if (fresh) current(&p, db, argc, argv);
    else portable(&p, argc, argv, claim);
    if (claim) {
        puts(show_hash(statement_digest(&p)));
        return;
    }
    if (!hash_same(p.statement, statement_digest(&p)))
        problem("PROOF_STATEMENT", "independent statement differs");
    if (!prove) proof = read_public(p.proof, PROOF_LIMIT);
    mark = arena_mark();
    derive(&e, &p);
    release_since(mark);
    file_name = p.proof;
    location = NULL;
    def_name = NULL;
    if (prove) {
        Slice generated = stark_prove(&e.gates, p.statement);
        const char *temp = write_private(p.proof, generated);
        proof = read_public(temp, PROOF_LIMIT);
        if (!same_bytes(generated, proof)) problem("PROOF_IO", "private proof differs");
    }
    stark_verify(&e.gates, p.statement, proof);
    equations_free(&e.gates);
    if (prove) publish_private(p.proof);
    puts("ok");
}
