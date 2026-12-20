#include "decode.h"
#include <stdio.h>

static void masses(FILE *stream, Exact mass, Exact q, int certified)
{
    fputc(' ', stream);
    write_q(stream, mass);
    if (certified) {
        fputc(' ', stream);
        write_q(stream, q);
    }
    fputc('\n', stream);
}

static void suffix(FILE *stream, unsigned at, unsigned radix, int text)
{
    if (!at) fputc('-', stream);
    else {
        unsigned parent = (at - 1) / radix;
        unsigned item = (at - 1) % radix;
        if (parent) suffix(stream, parent, radix, text);
        if (text) fprintf(stream, "%02x", item);
        else fprintf(stream, "%s%u", parent ? "," : "", item + FIRST_TEXT);
    }
}

void write_oracle(FILE *stream, const Oracle *r)
{
    Vertex *v = r->tree.v;
    Verdict answer = verdict(v->total);
    int certified = answer == CERTIFIED;
    unsigned i;
    char hex[HASH_HEX + 1];
    switch (answer) {
    case NO_COMPLETION: fputs("no legal completion\n", stream); break;
    case UNSUPPORTED: fputs("legal but unsupported\n", stream); break;
    case CERTIFIED: fputs("certified\n", stream); break;
    }
    fprintf(stream, "nodes %u words %u texts %u\nrho ", r->tree.count, r->legal, r->texts);
    write_q(stream, r->rho);
    fputs(" derivative ", stream);
    write_q(stream, r->derivative.mass);
    fputs(" Z ", stream);
    write_q(stream, v->total.mass);
    fputc('\n', stream);
    if (v->close.legal) {
        fputs("live end", stream);
        masses(stream, v->close.mass, v->end_choice, certified);
    }
    if (r->tree.count > 1) {
        for (i = 1; i <= TEXT_IDS; ++i) {
            if (!v[i].branch.legal) continue;
            fprintf(stream, "live %u", i + EOS_ID);
            masses(stream, v[i].branch.mass, v[i].choice, certified);
        }
    }
    for (i = 0; i < r->tree.count; ++i) {
        if (!v[i].word.legal) continue;
        fputs("word ", stream);
        suffix(stream, i, TEXT_IDS, 0);
        masses(stream, v[i].word.mass, v[i].emitted, certified);
    }
    for (i = 0; i < r->extent; ++i) {
        if (!r->text[i].count) continue;
        fputs("text ", stream);
        suffix(stream, i, 256, 1);
        fprintf(stream, " %u", r->text[i].count);
        masses(stream, r->text[i].word.mass, r->text[i].emitted, certified);
    }
    hash_text(r->observations, hex);
    fprintf(stream, "observations %s\n", hex);
    hash_text(r->law, hex);
    fprintf(stream, "law %s\n", hex);
}

void show_oracle(const Oracle *r)
{
    write_oracle(stdout, r);
}
