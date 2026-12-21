#include "evidence.h"
#include <string.h>

#define TAPE_CAP 4096u

typedef struct {
    unsigned action;
    Exact weight;
} Pick;

/* No library sampler here. Reconstruct the complete report with the
   actual fixed tape, then compare it to the caller's separate output. */
static Pick next_action(const Oracle *r, unsigned *node, const char *tape,
                        unsigned size, unsigned *cursor)
{
    unsigned first = *node * TEXT_IDS + 1;
    unsigned last = first < r->tree.count ? TEXT_IDS : 0;
    unsigned i, spent = 0;
    const Vertex *v = &r->tree.v[*node];
    Exact sum = q_zero;
    if (!positive(v->total.mass)) unknown("cannot draw on a zero residual");
    for (i = 0; i <= last; ++i) {
        unsigned child = i ? first+i-1 : *node;
        const Vertex *w = &r->tree.v[child];
        Exact width = i ? w->choice : w->end_choice;
        Coefficient branch = i ? w->branch : w->close;
        int hit;
        if (!positive(width)) continue;
        if (!branch.legal || !equal_q(times_q(width, v->total.mass), branch.mass))
            unknown("invalid live interval");
        sum = plus_q(sum, width);
        hit = below_q(sum, tape + *cursor, size - *cursor, &spent);
        if (hit < 0) unknown("incomplete execution tape");
        if (!hit) continue;
        if (spent > size - *cursor) unknown("execution tape cursor");
        event_word(EV_DRAW, i);
        event_word(EV_TAPE, spent);
        *cursor += spent;
        *node = child;
        ++recording->draws;
        return (Pick){i + EOS_ID, width};
    }
    unknown("no complete interval at a positive vertex");
    return (Pick){0, q_zero};
}

void execution_report(FILE *out, const Target *t, const char *tape)
{
    const Oracle *r = t->result;
    const Decode *d = &t->request;
    Tokens ids = d->history;
    unsigned char body[CONTEXT];
    Pick picks[RESIDUAL_LIMIT+1];
    unsigned size = 0, cursor = 0, node = 0, count = 0, group = 0, i;
    Exact product = q_one;
    Hole hole;
    if (!is(tape, "-")) {
        size_t len = strlen(tape);
        if (!len || len > TAPE_CAP || strspn(tape, "01") != len)
            problem("PROOF_TAPE", "expected - or at most 4096 binary digits");
        size = (unsigned)len;
    }
    unsigned visited = ids.count > d->budget ? 0 : r->tree.count;
    require_number(recording->sites, visited + ids.count);
    require_number(recording->fillings, visited);
    event_text(EV_TAPE, tape);
    write_oracle(out, r);
    if (verdict(r->tree.v[0].total) != CERTIFIED) return;
    for (;;) {
        Pick pick;
        if (count == RESIDUAL_LIMIT+1) unknown("execution did not close");
        pick = next_action(r, &node, tape, size, &cursor);
        picks[count++] = pick;
        product = times_q(product, pick.weight);
        if (pick.action == EOS_ID) break;
        if (ids.count >= d->budget || ids.count >= CONTEXT-1)
            unknown("execution beyond text budget");
        ids.id[ids.count++] = pick.action;
        group = group*256 + 1 + t->predict->decode[pick.action];
    }
    if (!r->tree.v[node].word.legal || !positive(product) ||
        !equal_q(product, r->tree.v[node].emitted) ||
        group >= r->extent || !r->text[group].count)
        unknown("execution path product or rendering");
    for (i = 0; i < ids.count; ++i) body[i] = t->predict->decode[ids.id[i]];
    hole = body_hole(t->index, named_goal(t->memory, d->name));
    if (refusal(&hole, body, ids.count)) unknown("execution failed the complete program");
    require_number(recording->fillings, visited+1);
    require_number(recording->draws, ids.count - d->history.count + 1);
    require_number(recording->draws, count);
    event_data(EV_OUTPUT_BYTES, (Slice){body, ids.count});
    fprintf(out, "bits %.*s\n", cursor ? (int)cursor : 1, cursor ? tape : "-");
    for (i = 0; i < count; ++i) {
        if (picks[i].action == EOS_ID) fputs("take end ", out);
        else fprintf(out, "take %u ", picks[i].action);
        write_q(out, picks[i].weight);
        fputc('\n', out);
    }
    fputs("ids ", out);
    if (!ids.count) fputc('-', out);
    for (i = 0; i < ids.count; ++i) fprintf(out, "%s%u", i ? "," : "", ids.id[i]);
    fputs("\nbody ", out);
    if (!ids.count) fputc('-', out);
    for (i = 0; i < ids.count; ++i) fprintf(out, "%02x", (unsigned)body[i]);
    fputs("\nemitted ", out);
    write_q(out, product);
    fputs(" rendered ", out);
    write_q(out, r->text[group].emitted);
    fputc('\n', out);
}
