#include "native.h"
#include <llama.h>
#include <stdio.h>
#include <string.h>

#define TAPE_LIMIT 4096u

typedef struct {
    unsigned id, child, bits;
    Exact probability;
} Choice;

typedef struct {
    const Target *target;
    const char *bits;
    unsigned size, used, node, count;
    int pending, ended;
    Choice path[RESIDUAL_LIMIT + 1];
} Draw;

/* The exact oracle has already checked every word, including end, and
   each Live branch. A positive branch owns the interval between the
   preceding cumulative probability and its own right endpoint. All
   comparisons at this node inspect the same fresh tail of the tape. */
static int choose(Draw *d)
{
    Language tree = d->target->result->tree;
    const Vertex *v = &tree.v[d->node];
    unsigned first = 1 + d->node * TEXT_IDS;
    unsigned last = first < tree.count ? TEXT_IDS : 0;
    unsigned i, used = 0;
    Exact sum = q_zero;
    if (verdict(v->total) != CERTIFIED || d->count > RESIDUAL_LIMIT)
        unknown("no positive residual to sample");
    for (i = 0; i <= last; ++i) {
        unsigned child = i ? first + i - 1 : d->node;
        const Vertex *w = &tree.v[child];
        Exact q = i ? w->choice : v->end_choice;
        Coefficient branch = i ? w->branch : v->close;
        int take;
        if (!positive(q)) continue;
        if (!branch.legal || !equal_q(times_q(v->total.mass, q), branch.mass))
            unknown("uncertified sampler branch");
        sum = plus_q(sum, q);
        take = below_q(sum, d->bits + d->used, d->size - d->used, &used);
        if (take < 0) return 0;
        if (take) {
            d->path[d->count] = (Choice){i + EOS_ID, child, used, q};
            d->pending = 1;
            return 1;
        }
    }
    unknown("conditional intervals do not cover the draw");
    return 0;
}

static const char *sampler_name(const struct llama_sampler *s)
{
    (void)s;
    return "engram-exact";
}

/* A terminal llama.cpp sampler. Only selected carries the choice.
   Neither input logits nor float probabilities represent the law.
   Check the full ID permutation. The output is a candidate index. */
static void apply_choice(struct llama_sampler *s, llama_token_data_array *a)
{
    Draw *d = s->ctx;
    int positions[GG_TOKEN_COUNT] = {0};
    unsigned i;
    if (!a || !a->data || a->size != GG_TOKEN_COUNT || d->ended || d->pending)
        problem("SAMPLER_STATE", "expected one fresh full vocabulary");
    for (i = 0; i < GG_TOKEN_COUNT; ++i) {
        llama_token id = a->data[i].id;
        if (id < 0 || (unsigned)id >= GG_TOKEN_COUNT || positions[id])
            problem("SAMPLER_IDS", "invalid or repeated token ID");
        positions[id] = (int)i + 1;
    }
    a->selected = -1;
    if (choose(d)) a->selected = positions[d->path[d->count].id] - 1;
}

static void accept_choice(struct llama_sampler *s, llama_token token)
{
    Draw *d = s->ctx;
    const Choice *c;
    if (!d->pending || d->ended || token < 0 || d->count > RESIDUAL_LIMIT)
        problem("SAMPLER_STATE", "no open choice");
    c = &d->path[d->count];
    if (c->id != (unsigned)token) problem("SAMPLER_STATE", "choice changed before acceptance");
    d->used += c->bits;
    d->node = c->child;
    d->ended = c->id == EOS_ID;
    ++d->count;
    d->pending = 0;
}

static void reset_draw(struct llama_sampler *s)
{
    Draw *d = s->ctx;
    d->used = d->node = d->count = 0;
    d->pending = d->ended = 0;
}

static struct llama_sampler *copy_draw(const struct llama_sampler *s)
{
    Draw *copy = allocate(1, sizeof(Draw));
    *copy = *(const Draw *)s->ctx;
    return llama_sampler_init(s->iface, copy);
}

static void free_draw(struct llama_sampler *s)
{
    /* The checked arena owns both the trace and the immutable law. */
    s->ctx = NULL;
}

static struct llama_sampler_i interface = {
    .name = sampler_name,
    .accept = accept_choice,
    .apply = apply_choice,
    .reset = reset_draw,
    .clone = copy_draw,
    .free = free_draw
};

static int run(struct llama_sampler *s, int reverse)
{
    Draw *d = s->ctx;
    unsigned step;
    for (step = 0; step <= RESIDUAL_LIMIT && !d->ended; ++step) {
        llama_token_data data[GG_TOKEN_COUNT];
        llama_token_data_array a = {data, GG_TOKEN_COUNT, -1, false};
        unsigned i;
        for (i = 0; i < GG_TOKEN_COUNT; ++i) {
            unsigned id = reverse ? GG_TOKEN_COUNT - 1 - i : i;
            data[i] = (llama_token_data){(llama_token)id, 0, 0};
        }
        llama_sampler_apply(s, &a);
        if (a.selected < 0) return 0;
        if ((uint64_t)a.selected >= a.size) unknown("sampler returned an invalid index");
        llama_sampler_accept(s, a.data[a.selected].id);
        if (d->count != step + 1 || d->pending) unknown("sampler failed to advance");
    }
    if (!d->ended) unknown("sampler did not reach end");
    return 1;
}

/* The library drives apply and accept on both candidate orders.
   Reset must return the same trace, including consumed tape length. */
static void sample(Draw *d)
{
    struct llama_sampler *s = llama_sampler_init(&interface, d);
    struct llama_sampler *copy;
    const Draw *other;
    unsigned i;
    if (!s) unknown("cannot allocate sampler");
    if (!run(s, 1)) {
        llama_sampler_free(s);
        unknown("insufficient bits for an exact choice");
    }
    copy = llama_sampler_clone(s);
    if (!copy) unknown("cannot clone sampler");
    llama_sampler_reset(copy);
    if (!run(copy, 0)) unknown("tape replay did not finish");
    other = copy->ctx;
    if (d->node != other->node || d->count != other->count || d->used != other->used)
        unknown("sampler state changed on replay");
    for (i = 0; i < d->count; ++i) {
        const Choice *a = &d->path[i], *b = &other->path[i];
        if (a->id != b->id || a->bits != b->bits || a->child != b->child ||
            !equal_q(a->probability, b->probability))
            unknown("sampler path changed on replay");
    }
    llama_sampler_free(copy);
    llama_sampler_free(s);
}

static unsigned tape(const char *source, int replay, char *bits)
{
    unsigned i;
    size_t size;
    if (is(source, "random") && !replay) {
        unsigned char bytes[TAPE_LIMIT / 8];
        FILE *file = fopen("/dev/urandom", "rb");
        int ok;
        if (!file) unknown("cannot open random source");
        ok = fread(bytes, 1, sizeof bytes, file) == sizeof bytes && !ferror(file);
        if (fclose(file) || !ok) unknown("incomplete random input");
        for (i = 0; i < TAPE_LIMIT; ++i)
            bits[i] = (char)('0' + ((bytes[i/8] >> (7 - i%8)) & 1));
        return TAPE_LIMIT;
    }
    if (is(source, "-")) return 0;
    size = strlen(source);
    if (!size || size > TAPE_LIMIT || strspn(source, "01") != size)
        problem("SAMPLER_BITS", "expected - or up to 4096 binary digits");
    memcpy(bits, source, size);
    return (unsigned)size;
}

static unsigned write_draw(FILE *stream, const Draw *d, unsigned char *suffix)
{
    const Target *t = d->target;
    const Vertex *leaf = &t->result->tree.v[d->node];
    Tokens ids = t->request.history;
    unsigned char body[CONTEXT];
    unsigned i, group = 0;
    Exact emitted = q_one;
    Hole hole = body_hole(t->index, named_goal(t->memory, t->request.name));
    for (i = 0; i < d->count; ++i) {
        const Choice *c = &d->path[i];
        emitted = times_q(emitted, c->probability);
        if (c->id == EOS_ID) {
            if (i + 1 != d->count) unknown("early end in sampler trace");
        } else {
            if (ids.count >= t->request.budget || ids.count >= CONTEXT-1)
                unknown("text action beyond budget");
            ids.id[ids.count++] = c->id;
            group = 1 + group * 256 + t->predict->decode[c->id];
        }
    }
    for (i = 0; i < ids.count; ++i) body[i] = t->predict->decode[ids.id[i]];
    if (!d->ended || !leaf->word.legal || !positive(emitted) ||
        !equal_q(emitted, leaf->emitted) || group >= t->result->extent ||
        !t->result->text[group].count || refusal(&hole, body, ids.count))
        unknown("completed trace did not pass whole-program replay");
    write_oracle(stream, t->result);
    fprintf(stream, "bits %.*s\n", d->used ? (int)d->used : 1, d->used ? d->bits : "-");
    for (i = 0; i < d->count; ++i) {
        if (d->path[i].id == EOS_ID) fputs("take end ", stream);
        else fprintf(stream, "take %u ", d->path[i].id);
        write_q(stream, d->path[i].probability);
        fputc('\n', stream);
    }
    fputs("ids ", stream);
    if (!ids.count) fputc('-', stream);
    for (i = 0; i < ids.count; ++i) fprintf(stream, "%s%u", i ? "," : "", ids.id[i]);
    fputs("\nbody ", stream);
    if (!ids.count) fputc('-', stream);
    for (i = 0; i < ids.count; ++i) fprintf(stream, "%02x", (unsigned)body[i]);
    fputs("\nemitted ", stream);
    write_q(stream, emitted);
    fputs(" rendered ", stream);
    write_q(stream, t->result->text[group].emitted);
    fputc('\n', stream);
    i = ids.count - t->request.history.count;
    if (i > RESIDUAL_LIMIT) unknown("trace exceeded suffix bound");
    if (suffix) memcpy(suffix, body + t->request.history.count, i);
    return i;
}

unsigned write_sample(FILE *stream, const Target *t, const char *source,
                      int replay, unsigned char *suffix)
{
    char bits[TAPE_LIMIT];
    Draw d = {0};
    d.target = t;
    d.bits = bits;
    d.size = tape(source, replay, bits);
    if (verdict(t->result->tree.v->total) != CERTIFIED) {
        write_oracle(stream, t->result);
        return 0;
    }
    sample(&d);
    return write_draw(stream, &d, suffix);
}

void sample_target(const Target *t, const char *source, int replay)
{
    (void)write_sample(stdout, t, source, replay, NULL);
}
