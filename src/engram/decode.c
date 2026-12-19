#include "decode.h"
#include <stdio.h>
#include <string.h>

static void check_body(const Index *index, Predictor *p, const char *name, const char *text)
{
    Memory goals = {0};
    Goal *g;
    Hole h;
    Tokens word = history_tokens(p, text);
    unsigned char rendered[CONTEXT];
    unsigned i;
    const char *code;
    render_goals(&goals, index);
    g = named_goal(&goals, name);
    if (strlen(g->header) + word.count >= CONTEXT)
        problem("CONTEXT_LIMIT", "header and word exceed 256 positions with BOS");
    h = body_hole(index, g);
    for (i = 0; i < word.count; ++i) rendered[i] = p->decode[word.id[i]];
    code = refusal(&h, rendered, word.count);
    if (code) printf("reject %s\n", code);
    else puts("accept");
}

static Exact strength(const char *s)
{
    const char *slash = strchr(s, '/');
    char text[21] = {0};
    Nat n = 0, d = 0;
    if (!slash || slash == s || (size_t)(slash - s) >= sizeof text)
        problem("DECODE_PRIOR", "expected a positive prior N/D");
    memcpy(text, s, (size_t)(slash - s));
    if (!decimal(text, &n) || !decimal(slash+1, &d) || !n || !d ||
        *text == '0' || slash[1] == '0')
        problem("DECODE_PRIOR", "expected two positive Nat limbs without leading zeros");
    return fraction(n, d);
}

/* Verify other bags first. Keep the primary snapshot installed while
   analyzing sites and checking the full program at each possible end. */
static void extra(const GGUF *base, Predictor *p, Decode *d, int argc, char **argv)
{
    int i;
    if (argc == 1 && is(argv[0], "none")) {
        d->empty = 1;
        return;
    }
    if (argc % 4 || argc / 4 >= (int)PROJECT_LIMIT)
        problem("USAGE", "expected none or up to three file|db PROJECT SOURCE PACK groups");
    for (i = 0; i < argc; i += 4) {
        int stored = is(argv[i], "db");
        Index *index;
        if (!stored && !is(argv[i], "file"))
            problem("USAGE", "expected a file or db memory group");
        index = freeze_index(base, stored ? argv[i+2] : NULL, stored ? NULL : argv[i+2]);
        d->inputs[d->more] = index;
        d->additional[d->more++] = verify_package(base, index, argv[i+3], argv[i+1], p, NULL);
    }
}

void decode_request(const GGUF *base, Predictor *p, Decode *d, int argc, char **argv)
{
    Nat b;
    if (argc < 5) problem("USAGE", "expected NAME HISTORY B K N/D and optional bags");
    d->name = argv[0];
    d->history = history_tokens(p, argv[1]);
    if (!decimal(argv[2], &b) || b >= CONTEXT)
        problem("DECODE_BUDGET", "expected total text budget from 0 through 255");
    d->budget = (unsigned)b;
    if (!decimal(argv[3], &d->k))
        problem("MEMORY_K", "expected a nonnegative integer k");
    d->alpha = strength(argv[4]);
    extra(base, p, d, argc - 5, argv + 5);
}

void decode_command(const char *db, int argc, char **argv)
{
    int start = db ? 2 : 3;
    const char *op = argc ? argv[0] : "";
    int mix = is(op, "mix");
    int raw = is(op, "oracle") || is(op, "audit") || mix;
    int select = is(op, "facts") || is(op, "value") || is(op, "eval");
    int reading = select || is(op, "list") || is(op, "rows");
    int args = start + (mix ? 6 : 7);
    int stop = argc;
    GGUF *base;
    Predictor *p;
    Index *index;
    Memory *memory;
    const char *project, *path;
    Decode d = {0};
    prepare_fills();
    if (argc == start + 2 && is(op, "accept")) {
        base = read_gguf(argv[1], BASE_ONLY);
        index = freeze_index(base, db, db ? NULL : argv[2]);
        check_body(index, predictor(base), argv[start], argv[start+1]);
        return;
    }
    if (select) {
        for (stop = args; stop < argc && !is(argv[stop], "--"); ++stop) {}
        if (argc - stop < 2 || (!is(op, "eval") && argc - stop != 2))
            problem("USAGE", "expected -- NAME and arguments only for eval");
    }
    if (argc < args || !(raw || reading || is(op, "write") || is(op, "verify") || is(op, "step")))
        problem("USAGE", "expected gguf decode COMMAND BASE [FILE] PROJECT PACK "
                "NAME HISTORY [BUDGET] K N/D [MORE]");
    project = argv[start];
    path = argv[start+1];
    d.name = argv[start+2];
    d.alpha = strength(argv[args-1]);
    if (!decimal(argv[args-2], &d.k))
        problem("MEMORY_K", "expected a nonnegative integer k");
    if (!mix) {
        Nat b;
        if (!decimal(argv[args-3], &b) || b >= CONTEXT)
            problem("DECODE_BUDGET", "expected total text budget from 0 through 255");
        d.budget = (unsigned)b;
    }
    base = read_gguf(argv[1], BASE_ONLY);
    p = predictor(base);
    d.history = history_tokens(p, argv[start+3]);
    extra(base, p, &d, stop - args, argv + args);
    index = freeze_index(base, db, db ? NULL : argv[2]);
    if (raw) {
        memory = verify_package(base, index, path, project, p, NULL);
        if (mix) show_mix(memory, p, &d);
        else show_oracle(decode(index, memory, p, &d, is(op, "audit")));
        return;
    }
    d.print = is(op, "step");
    if (is(op, "write")) {
        memory = build_memory(base, index, p, project);
        publish_package(base, index, path, memory, p, &d);
    } else memory = verify_package(base, index, path, project, p, &d);
    if (is(op, "rows")) show_rows(memory);
    else if (is(op, "list")) show_index(index);
    else if (is(op, "facts")) show_facts(index, argv[stop+1]);
    else if (is(op, "value")) show_instance(index, argv[stop+1]);
    else if (is(op, "eval")) evaluate(argv[stop+1], argc - stop - 2, argv + stop + 2);
    else if (!d.print) puts("ok");
}
