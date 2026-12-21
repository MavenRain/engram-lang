#include "limb_witness.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    const Goal *goal;
    Predictor *p;
    const Decode *d;
    MemorySet set;
    Tokens header, tokens;
    unsigned char bytes[CONTEXT];
    Sha3 trace;
    Hole hole;
    Oracle *result;
    int unshared;
} Walk;

MemorySet chosen_memory(Memory *memory, const Decode *d)
{
    Memory *bags[PROJECT_LIMIT] = {memory};
    unsigned i;
    for (i = 0; i < d->more; ++i) bags[i+1] = d->additional[i];
    return memory_set(bags, d->empty ? 0 : d->more + 1);
}

static void start(Walk *w, Memory *memory, Predictor *p, const Decode *d)
{
    unsigned i;
    w->p = p;
    w->d = d;
    w->goal = named_goal(memory, d->name);
    w->set = chosen_memory(memory, d);
    w->header = tokenize(p, w->goal->header);
    if (w->header.count + d->history.count >= CONTEXT ||
        w->header.count + d->budget >= CONTEXT)
        problem("CONTEXT_LIMIT", "header, text and BOS exceed 256 positions");
    begin_prompt(p, &w->header);
    hash_word(&w->trace, BOS_ID);
    hash_word(&w->trace, w->header.count);
    for (i = 0; i < w->header.count; ++i) hash_word(&w->trace, w->header.id[i]);
}

/* No suffix, end label or detokenized replacement enters the prompt.
   The slow path reconstructs the exact input at every node. The other
   path keeps only the causal rows on the current recursion stack. */
static void observe(Walk *w, unsigned length)
{
    Predictor *p = w->p;
    unsigned i;
    if (w->unshared) {
        begin_prompt(p, &w->header);
        for (i = 0; i < length; ++i) advance(p, w->tokens.id[i]);
    } else if (length) {
        p->next = w->header.count + length;
        advance(p, w->tokens.id[length-1]);
    }
    forecast(p);
    if (p->last.position != w->header.count + length) unknown("wrong observation point");
}

static unsigned bucket(unsigned i)
{
    return i ? i + EOS_ID : GG_TOKEN_COUNT;
}

static void mix_line(unsigned first, unsigned last, Exact base, Exact v, Exact p)
{
    if (!first) fputs("end", stdout);
    else if (first == last) printf("%u", first + EOS_ID);
    else printf("%u..%u", first + EOS_ID, last + EOS_ID);
    putchar(' ');
    print_q(base);
    putchar(' ');
    print_q(v);
    putchar(' ');
    print_q(p);
    putchar('\n');
}

/* The base is already a normalized integer measure. At a leaf only
   end is observed. Its denominator still uses EVERY text vote and
   base score. The prior is never a second copy of the evidence. */
static void prediction(Walk *w, unsigned length, Exact *out, int all, int display)
{
    size_t mark = arena_mark();
    const Forecast *f = &w->p->last;
    Site site = describe(w->goal, w->bytes, length);
    Neighborhood n;
    Hash h;
    Mixture mix;
    Nat total = 0;
    Exact b[ACTIONS], votes[ACTIONS], sum = q_zero;
    unsigned i, size = all ? ACTIONS : 1;
    observe(w, length);
    h = observation(f);
    hash_word(&w->trace, length);
    for (i = 0; i < length; ++i) hash_word(&w->trace, w->tokens.id[i]);
    sha3_append(&w->trace, h.bytes, HASH_BYTES);
    hash_word(&w->trace, site.descriptor.known);
    hash_word(&w->trace, site.descriptor.locals);
    hash_word(&w->trace, site.descriptor.fragment);
    n = neighborhood(&w->set, w->goal, &site, &f->key, w->d->k);
    for (i = 0; i < ACTIONS; ++i) {
        uint32_t mass = f->mass[EOS_ID + i];
        if (mass > MASS_UNIT) unknown("bad frozen action mass");
        total += mass;
        votes[i] = from_count(&n.scan.votes[bucket(i)]);
        if (positive(votes[i])) {
            hash_word(&w->trace, i);
            commit_q(&w->trace, votes[i]);
        }
    }
    hash_word(&w->trace, ACTIONS);
    if (!total || total != f->total) unknown("frozen mass total changed");
    if (recording) {
        event_word(EV_HISTORY_IDS, length);
        for (i = 0; i < length; ++i) event_word(EV_HISTORY_IDS, w->tokens.id[i]);
        record_neighbors(&w->set, w->goal, &site, f, &n, w->d->k, votes);
    }
    mix = mixture(w->d->alpha, votes, ACTIONS);
    for (i = 0; i < size; ++i) {
        b[i] = fraction(f->mass[EOS_ID+i], total);
        if (recording)
            rational_gate(0, b[i], (Exact){total, 1, NULL},
                          (Exact){f->mass[EOS_ID+i], 1, NULL});
        out[i] = mixed(mix, b[i], votes[i]);
        sum = plus_q(sum, out[i]);
    }
    if (all && !equal_q(sum, q_one)) unknown("model mixture did not normalize");
    if (display) {
        char hex[HASH_HEX + 1];
        unsigned j;
        hash_text(h, hex);
        printf("forecast %s\n", hex);
        print_key(&f->key);
        printf("present %u eligible %u selected %u\n", w->set.present, n.eligible, n.scan.selected);
        fputs("alpha ", stdout);
        print_q(mix.prior);
        fputs(" normalizer ", stdout);
        print_q(mix.normalizer);
        puts("\naction base vote mixed");
        for (i = 0; i < size; i = j) {
            j = i + 1;
            while (i && j < size && equal_q(b[i], b[j]) && equal_q(votes[i], votes[j]))
                ++j;
            mix_line(i, j-1, b[i], votes[i], out[i]);
        }
    }
    keep_probabilities(mark, out, size);
}

void show_mix(Memory *memory, Predictor *p, const Decode *d)
{
    Walk w = {0};
    Exact probabilities[ACTIONS];
    unsigned i;
    start(&w, memory, p, d);
    w.tokens = d->history;
    for (i = 0; i < w.tokens.count; ++i) w.bytes[i] = p->decode[w.tokens.id[i]];
    w.unshared = 1;
    prediction(&w, w.tokens.count, probabilities, 1, 1);
}

static void enter(Walk *w, unsigned at, unsigned id)
{
    w->tokens.id[at] = id;
    w->bytes[at] = w->p->decode[id];
}

/* The D2 upper bound is universal. Even an invalid prefix or an
   incoming zero edge gets the complete search through the budget. */
static void visit(Walk *w, unsigned index, unsigned length)
{
    Exact p[ACTIONS];
    Language tree = w->result->tree;
    unsigned i;
    int children = length < w->d->budget;
    int legal = !refusal(&w->hole, w->bytes, length);
    prediction(w, length, p, children, 0);
    tree.v[index].close = legal ? (Coefficient){1, p[0]} : exclude();
    if (recording) {
        event_word(EV_STEP, index);
        require_number((unsigned)tree.v[index].close.legal, (unsigned)legal);
    }
    if (!children) return;
    for (i = 0; i < TEXT_IDS; ++i) {
        unsigned child = 1 + index * TEXT_IDS + i;
        tree.v[child].incoming = p[i+1];
        enter(w, length, i + FIRST_TEXT);
        visit(w, child, length+1);
    }
}

static unsigned render_index(const Predictor *p, unsigned at)
{
    unsigned weight = 1, index = 0;
    while (at) {
        unsigned id = (at - 1) % TEXT_IDS + FIRST_TEXT;
        index += weight * (1u + p->decode[id]);
        weight *= 256;
        at = (at - 1) / TEXT_IDS;
    }
    return index;
}

static void bind_e(Sha3 *trace, Coefficient e)
{
    hash_word(trace, (unsigned)e.legal);
    commit_q(trace, e.mass);
}

/* Count complete histories, never witnesses. Delay byte grouping
   until both the predictor and the conditional law have finished. */
static void results(Oracle *r, const Predictor *p)
{
    Sha3 trace = {{0}, 0};
    unsigned i;
    Coefficient total = exclude();
    Exact emitted = q_zero;
    Vertex *root = r->tree.v;
    r->derivative = scale_e(r->rho, root->total);
    commit_q(&trace, r->rho);
    hash_word(&trace, r->tree.count);
    r->text = allocate(r->extent, sizeof(Rendering));
    for (i = 0; i < r->tree.count; ++i) {
        Vertex *v = root + i;
        unsigned at;
        Rendering *group;
        bind_e(&trace, v->close);
        bind_e(&trace, v->total);
        bind_e(&trace, v->word);
        commit_q(&trace, v->emitted);
        if (i) {
            commit_q(&trace, v->incoming);
            bind_e(&trace, v->branch);
            commit_q(&trace, v->choice);
        }
        commit_q(&trace, v->end_choice);
        if (!v->word.legal) continue;
        ++r->legal;
        at = render_index(p, i);
        if (at >= r->extent) unknown("rendered text outside table");
        group = r->text + at;
        if (!group->count) {
            group->word = exclude();
            group->emitted = q_zero;
            ++r->texts;
        }
        ++group->count;
        group->word = sum_e(group->word, v->word);
        group->emitted = plus_q(group->emitted, v->emitted);
    }
    for (i = 0; i < r->extent; ++i) {
        Rendering *group = r->text + i;
        if (!group->count) continue;
        hash_word(&trace, i);
        hash_word(&trace, group->count);
        bind_e(&trace, group->word);
        commit_q(&trace, group->emitted);
        total = sum_e(total, group->word);
        emitted = plus_q(emitted, group->emitted);
        if (!equal_q(times_q(root->total.mass, group->emitted), group->word.mass))
            unknown("text probability certificate failed");
    }
    if (total.legal != root->total.legal || !equal_q(total.mass, root->total.mass) ||
        !equal_q(emitted, positive(total.mass) ? q_one : q_zero))
        unknown("rendered law differs from word law");
    r->law = sha3_finish(&trace);
}

Oracle *decode(const Index *index, Memory *memory, Predictor *p, const Decode *d, int unshared)
{
    Walk w = {0};
    Oracle *r = allocate(1, sizeof(Oracle));
    unsigned i, length = d->history.count, count = 1;
    start(&w, memory, p, d);
    if (recording) {
        Sha3 prior = {{0}, 0};
        event_text(EV_POLICY, d->name);
        event_word(EV_BOUND, d->budget);
        event_word(EV_BOUND, (uint32_t)d->k);
        event_word(EV_BOUND, (uint32_t)(d->k >> 32));
        event_word(EV_BOUND, d->empty);
        event_word(EV_BOUND, d->more);
        event_word(EV_HISTORY_IDS, length);
        for (i = 0; i < length; ++i) event_word(EV_HISTORY_IDS, d->history.id[i]);
        commit_q(&prior, d->alpha);
        event_hash(EV_WEIGHT, sha3_finish(&prior));
    }
    if (d->budget > length + RESIDUAL_LIMIT)
        unknown("at most two remaining text actions in the fixture oracle");
    r->extent = 1;
    for (i = length; i < d->budget; ++i) {
        count = 1 + TEXT_IDS * count;
        r->extent = 1 + 256 * r->extent;
    }
    r->tree = language(TEXT_IDS, count);
    w.result = r;
    w.hole = body_hole(index, w.goal);
    w.unshared = unshared;
    r->rho = q_one;
    for (i = 0; i < length; ++i) {
        Exact probabilities[ACTIONS];
        unsigned id = d->history.id[i];
        prediction(&w, i, probabilities, 1, 0);
        r->rho = times_q(r->rho, probabilities[id - EOS_ID]);
        enter(&w, i, id);
    }
    if (length > d->budget) r->tree.v[0].close = exclude();
    else visit(&w, 0, length);
    r->observations = sha3_finish(&w.trace);
    condition(r->tree);
    results(r, p);
    if (recording) record_result(r, p);
    return r;
}
