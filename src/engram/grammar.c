#include "native.h"
#include <llama.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Read back each piece. The stock tokenizer may prepend one space.
   The prompt is a text projection, never the exact predictor input. */
static unsigned prompt_ids(const Stock *s, const struct llama_vocab *vocab)
{
    llama_token ids[CONTEXT];
    int32_t i, n = llama_tokenize(vocab, (const char *)s->prompt.data,
                                   (int32_t)s->prompt.size, ids, CONTEXT, true, false);
    size_t at = 0;
    if (n <= 0 || (unsigned)n + s->budget - s->history.count + 1 > CONTEXT ||
        ids[0] != BOS_ID) problem("STOCK_PROMPT", "stock tokenizer rejected prompt");
    for (i = 1; i < n; ++i) {
        unsigned char b;
        if (ids[i] < (llama_token)FIRST_TEXT || ids[i] >= (llama_token)GG_TOKEN_COUNT)
            problem("STOCK_PROMPT", "unexpected special ID");
        b = s->predict->decode[ids[i]];
        if (i == 1 && b == ' ') continue;
        if (at >= s->prompt.size || b != s->prompt.data[at++])
            problem("STOCK_PROMPT", "prompt round trip changed a byte");
    }
    if (at != s->prompt.size) problem("STOCK_PROMPT", "incomplete prompt");
    return (unsigned)n;
}

typedef struct {
    int allowed[GG_TOKEN_COUNT];
} Mask;

static void mask(struct llama_sampler *grammar, Mask *out)
{
    llama_token_data data[GG_TOKEN_COUNT];
    llama_token_data_array a = {data, GG_TOKEN_COUNT, -1, false};
    unsigned i;
    int seen[GG_TOKEN_COUNT] = {0};
    for (i = 0; i < GG_TOKEN_COUNT; ++i)
        data[i] = (llama_token_data){(llama_token)i, 0, 0};
    llama_sampler_apply(grammar, &a);
    if (!a.data || a.size != GG_TOKEN_COUNT) problem("STOCK_MASK", "incomplete mask");
    for (i = 0; i < GG_TOKEN_COUNT; ++i) {
        unsigned id = (unsigned)a.data[i].id;
        float logit = a.data[i].logit;
        if (id >= GG_TOKEN_COUNT || seen[id] || (logit != 0 && logit != -INFINITY))
            problem("STOCK_MASK", "unexpected grammar output");
        seen[id] = 1;
        out->allowed[id] = logit == 0;
    }
}

typedef struct {
    const Stock *stock;
    struct llama_sampler *grammar;
    Hole hole;
    unsigned char body[CONTEXT];
    unsigned ids[RESIDUAL_LIMIT];
    unsigned words, legal, admitted, extra, missed, texts, rendered, overflow;
    unsigned char groups[1 + 256 + 256*256];
} Audit;

/* Visit every ID word, even under a blocked prefix. Accept it in the
   grammar only if every ID and the subsequent EOS pass real masks.
   The checker runs on the full replacement with its own work budget. */
static void visit(Audit *a, unsigned depth, unsigned group, int reachable)
{
    const Stock *s = a->stock;
    unsigned n = s->history.count + depth;
    unsigned i;
    int legal = refusal(&a->hole, a->body, n) == NULL;
    Mask next = {{0}};
    if (reachable) {
        llama_sampler_reset(a->grammar);
        for (i = 0; i < depth; ++i)
            llama_sampler_accept(a->grammar, (llama_token)a->ids[i]);
        mask(a->grammar, &next);
    }
    ++a->words;
    if (legal) {
        ++a->legal;
        if (!(a->groups[group] & 1)) ++a->texts;
        a->groups[group] |= 1;
        if (!next.allowed[EOS_ID]) ++a->missed;
    }
    if (next.allowed[EOS_ID]) {
        ++a->admitted;
        if (!(a->groups[group] & 2)) ++a->rendered;
        a->groups[group] |= 2;
        if (!legal) ++a->extra;
    }
    for (i = FIRST_TEXT; i < GG_TOKEN_COUNT; ++i) {
        if (n == s->budget) {
            if (next.allowed[i]) ++a->overflow;
        } else {
            a->ids[depth] = i;
            a->body[n] = s->predict->decode[i];
            visit(a, depth + 1, group * 256 + 1 + a->body[n], next.allowed[i]);
        }
    }
}

const char *measure_grammar(const Stock *s, const struct llama_vocab *vocab)
{
    Audit *a = allocate(1, sizeof(Audit));
    char *report = allocate(256, 1);
    int n;
    unsigned i, prompt = prompt_ids(s, vocab);
    a->stock = s;
    a->hole = body_hole(s->index, s->goal);
    for (i = 0; i < s->history.count; ++i)
        a->body[i] = s->predict->decode[s->history.id[i]];
    a->grammar = llama_sampler_init_grammar(vocab, (const char *)s->grammar.data, "root");
    if (!a->grammar) problem("STOCK_GRAMMAR", "runtime rejected GBNF");
    visit(a, 0, 0, 1);
    llama_sampler_free(a->grammar);
    if (a->missed) problem("STOCK_COVERAGE", "missed %u legal words", a->missed);
    if (a->overflow) problem("STOCK_COVERAGE", "grammar permits text past the budget");
    n = snprintf(report, 256, "law " STOCK_LAW " prompt %u words %u legal %u texts %u\n"
                 "admitted %u rendered %u missed %u extra %u beyond %u\n",
                 prompt, a->words, a->legal, a->texts,
                 a->admitted, a->rendered, a->missed, a->extra, a->overflow);
    if (n < 1 || n >= 256) unknown("incomplete coverage report");
    return report;
}
