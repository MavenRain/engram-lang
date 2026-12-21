#include "evidence.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

Hash observation(const Forecast *f)
{
    /* Commit every binary64 observation, plus the exact action masses.
       A printed trace is a display and has fewer significant digits. */
    unsigned char raw[(KEY_WIDTH + GG_TOKEN_COUNT) * 8 + GG_TOKEN_COUNT * 4 + 16];
    Buffer b = {raw, 0, sizeof raw};
    unsigned i;
    uint64_t bits;
    append32(&b, f->position);
    append32(&b, f->token);
    for (i = 0; i < KEY_WIDTH; ++i) {
        memcpy(&bits, &f->hidden[i], sizeof bits);
        append64(&b, bits);
    }
    for (i = 0; i < GG_TOKEN_COUNT; ++i) {
        memcpy(&bits, &f->logits[i], sizeof bits);
        append64(&b, bits);
    }
    for (i = EOS_ID; i < GG_TOKEN_COUNT; ++i) append32(&b, f->mass[i]);
    append64(&b, f->total);
    return digest_bytes((Slice){b.data, b.used});
}

static void examples(Memory *m, Predictor *p, Goal *goal)
{
    unsigned i;
    Tokens left = tokenize(p, goal->header);
    const unsigned char *body = (const unsigned char *)goal->body;
    begin_prompt(p, &left);
    for (i = 0; i < goal->count; ++i) {
        Occurrence *row = &m->rows[goal->first + i];
        charge();
        row->goal = goal;
        row->prefix = i;
        row->descriptor = describe(goal, body, i).descriptor;
        forecast(p);
        row->key = p->last.key;
        row->forecast = observation(&p->last);
        if (row->key.norm) {
            m->scan[m->present] = goal->first + i;
            row->slot = ++m->present;
        }
        /* The current label first enters the predictor on the next
           step. The last action is separate from every text token. */
        if (i + 1 == goal->count) row->label.end = 1;
        else {
            row->label.token = p->encode[body[i]];
            advance(p, row->label.token);
        }
    }
}

void check_project(const char *project)
{
    size_t i, length = strlen(project);
    if (!length || length > PROJECT_BYTES)
        problem("MEMORY_PROJECT", "expected a project ID of 1 to 63 bytes");
    for (i = 0; i < length; ++i) {
        char c = project[i];
        if ((c < 'a' || c > 'z') && (c < 'A' || c > 'Z') &&
            (c < '0' || c > '9') && c != '_' && c != '-')
            problem("MEMORY_PROJECT", "invalid project ID byte");
    }
}

Memory *build_memory(const GGUF *base, const Index *index, Predictor *p,
                     const char *project)
{
    unsigned i;
    Memory *m = allocate(1, sizeof(Memory));
    check_project(project);
    m->project = project;
    m->revision = index->revision;
    render_goals(m, index);
    m->rows = allocate(m->count, sizeof(Occurrence));
    m->scan = allocate(m->count, sizeof(unsigned));
    for (i = 0; i < m->goal_count; ++i) {
        def_name = m->goals[i].name;
        examples(m, p, &m->goals[i]);
    }
    def_name = NULL;
    freeze_memory(m, index->base, base->tokenizer);
    if (recording) record_memory(m);
    return m;
}

typedef struct {
    Goal *goal;
    Site site;
    Tokens header, tokens;
    unsigned char history[CONTEXT];
    Forecast forecast;
} Request;

static Request *request(Predictor *p, const Memory *m, const char *name, const char *word)
{
    unsigned i;
    Request *q = allocate(1, sizeof(Request));
    q->goal = named_goal(m, name);
    q->tokens = history_tokens(p, word);
    q->header = tokenize(p, q->goal->header);
    if (q->header.count + q->tokens.count >= CONTEXT)
        problem("CONTEXT_LIMIT", "header and prefix exceed the prompt budget");
    begin_prompt(p, &q->header);
    for (i = 0; i < q->tokens.count; ++i) {
        unsigned id = q->tokens.id[i];
        q->history[i] = p->decode[id];
        advance(p, id);
    }
    q->site = describe(q->goal, q->history, q->tokens.count);
    forecast(p);
    q->forecast = p->last;
    return q;
}

static void selected(const Memory *m, const Neighbor *neighbor)
{
    const Occurrence *row = &m->rows[neighbor->origin % MEMORY_LIMIT];
    GramTriple g = neighbor->gram;
    Weight w = kernel_weight(g);
    printf("selected %s %u %s %u %" PRId64 " %u %u %" PRIu64 "/%" PRIu64 "\n",
           m->project, row->goal->owner, row->goal->name, row->prefix,
           g.dot, (unsigned)g.left, (unsigned)g.right, w.numerator, w.denominator);
}

MemorySet memory_set(Memory **bags, unsigned count)
{
    MemorySet set = {0};
    unsigned i, j;
    if (count > PROJECT_LIMIT) problem("MEMORY_SIZE", "too many projects");
    for (i = 0; i < count; ++i) {
        const Memory *m = bags[i];
        if (!hash_same(m->space, bags[0]->space))
            problem("MEMORY_SPACE", "feature spaces differ");
        for (j = 0; j < set.count; ++j)
            if (is(m->project, set.bag[j]->project)) break;
        if (j < set.count) {
            if (!hash_same(m->revision, set.bag[j]->revision))
                problem("MEMORY_REVISION", "two revisions for project '%s'", m->project);
            /* Every input was verified before deduplication. */
            continue;
        }
        if (m->present > MEMORY_LIMIT - set.present)
            problem("MEMORY_SIZE", "combined scan exceeds 4096 rows");
        set.present += m->present;
        set.bag[set.count++] = m;
    }
    return set;
}

Neighborhood neighborhood(const MemorySet *set, const Goal *goal, const Site *site,
                          const IntegerKey *key, Nat k)
{
    Neighbor *rows = allocate(set->present, sizeof(Neighbor));
    unsigned i, j, size = 0;
    Scan scan;
    for (i = 0; i < set->count; ++i) {
        const Memory *m = set->bag[i];
        for (j = 0; j < m->present; ++j) {
            unsigned at = m->scan[j];
            const Occurrence *row = &m->rows[at];
            if (compatible_site(site, goal, row))
                rows[size++] = (Neighbor){&row->key, row->label, i * MEMORY_LIMIT + at, {0, 0, 0}};
        }
    }
    scan = lookup_exact(key->norm ? key : NULL, KEY_WIDTH, k, rows, size, GG_TOKEN_COUNT);
    return (Neighborhood){size, rows, scan};
}

static void retrieve(const Request *q, Memory **bags, unsigned count, Nat k)
{
    MemorySet set = memory_set(bags, count);
    Neighborhood n = neighborhood(&set, q->goal, &q->site, &q->forecast.key, k);
    Scan scan = n.scan;
    unsigned i;
    printf("present %u eligible %u selected %u\n", set.present, n.eligible, scan.selected);
    for (i = 0; i < scan.selected; ++i)
        selected(set.bag[n.rows[i].origin / MEMORY_LIMIT], &n.rows[i]);
    for (i = FIRST_TEXT; i <= GG_TOKEN_COUNT; ++i) {
        const Count *votes = &scan.votes[i];
        if (!votes->numerator.used ||
            (votes->numerator.used == 1 && !votes->numerator.digits[0])) continue;
        if (i == GG_TOKEN_COUNT) printf("vote end ");
        else printf("vote %u ", i);
        print_count(votes);
        putchar('\n');
    }
}

static void across(const GGUF *base, Memory *first, Predictor *p, int argc, char **argv)
{
    Memory *bags[PROJECT_LIMIT] = {first};
    Request *q = request(p, first, argv[0], argv[1]);
    Nat k;
    unsigned count = 1;
    int at;
    if (!decimal(argv[2], &k)) problem("MEMORY_K", "expected a nonnegative integer k");
    for (at = 3; at < argc; at += 4) {
        int stored = is(argv[at], "db");
        Index *index;
        if (count == PROJECT_LIMIT || (!stored && !is(argv[at], "file")))
            problem("USAGE", "expected up to three file|db PROJECT SOURCE PACK groups");
        index = freeze_index(base, stored ? argv[at+2] : NULL, stored ? NULL : argv[at+2]);
        bags[count++] = verify_package(base, index, argv[at+3], argv[at+1], p, NULL);
    }
    retrieve(q, bags, count, k);
}

void memory_command(const char *db, int argc, char **argv)
{
    const char *op = argc ? argv[0] : "";
    int start = db ? 4 : 5, rest = argc - start;
    const char *pack, *project;
    GGUF *base;
    Index *index;
    Predictor *p;
    Memory *m;
    if (!((rest == 0 && (is(op, "write") || is(op, "verify") || is(op, "list") ||
                        is(op, "rows"))) ||
          (rest == 1 && (is(op, "value") || is(op, "facts"))) ||
          (rest >= 1 && is(op, "eval")) || (rest == 2 && is(op, "site")) ||
          (rest >= 3 && (rest - 3) % 4 == 0 && is(op, "lookup"))))
        problem("USAGE", "expected gguf memory COMMAND BASE [FILE] PROJECT PACK [ARGS]");
    base = read_gguf(argv[1], BASE_ONLY);
    index = freeze_index(base, db, db ? NULL : argv[2]);
    project = argv[start-2];
    pack = argv[start-1];
    p = predictor(base);
    if (is(op, "write")) {
        m = build_memory(base, index, p, project);
        publish_package(base, index, pack, m, p, NULL);
        puts("ok");
        return;
    }
    m = verify_package(base, index, pack, project, p, NULL);
    if (is(op, "rows")) show_rows(m);
    else if (is(op, "list")) show_index(index);
    else if (is(op, "value")) show_instance(index, argv[start]);
    else if (is(op, "facts")) show_facts(index, argv[start]);
    else if (is(op, "eval")) evaluate(argv[start], rest-1, argv+start+1);
    else if (is(op, "site")) {
        Request *q = request(p, m, argv[start], argv[start+1]);
        print_site(m, q->goal, &q->site, &q->header, &q->tokens, q->history);
        print_forecast(&q->forecast);
    } else if (is(op, "lookup")) across(base, m, p, rest, argv+start);
    else puts("ok");
}
