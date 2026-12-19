#include "decode.h"
#include <stdio.h>

static void masses(Exact mass, Exact q, int certified)
{
    putchar(' ');
    print_q(mass);
    if (certified) {
        putchar(' ');
        print_q(q);
    }
    putchar('\n');
}

static void suffix(unsigned at, unsigned radix, int text)
{
    if (!at) putchar('-');
    else {
        unsigned parent = (at - 1) / radix;
        unsigned item = (at - 1) % radix;
        if (parent) suffix(parent, radix, text);
        if (text) printf("%02x", item);
        else printf("%s%u", parent ? "," : "", item + FIRST_TEXT);
    }
}

void show_oracle(const Oracle *r)
{
    Vertex *v = r->tree.v;
    Verdict answer = verdict(v->total);
    int certified = answer == CERTIFIED;
    unsigned i;
    char hex[HASH_HEX + 1];
    switch (answer) {
    case NO_COMPLETION: puts("no legal completion"); break;
    case UNSUPPORTED: puts("legal but unsupported"); break;
    case CERTIFIED: puts("certified"); break;
    }
    printf("nodes %u words %u texts %u\nrho ", r->tree.count, r->legal, r->texts);
    print_q(r->rho);
    fputs(" derivative ", stdout);
    print_q(r->derivative.mass);
    fputs(" Z ", stdout);
    print_q(v->total.mass);
    putchar('\n');
    if (v->close.legal) {
        fputs("live end", stdout);
        masses(v->close.mass, v->end_choice, certified);
    }
    if (r->tree.count > 1) {
        for (i = 1; i <= TEXT_IDS; ++i) {
            if (!v[i].branch.legal) continue;
            printf("live %u", i + EOS_ID);
            masses(v[i].branch.mass, v[i].choice, certified);
        }
    }
    for (i = 0; i < r->tree.count; ++i) {
        if (!v[i].word.legal) continue;
        fputs("word ", stdout);
        suffix(i, TEXT_IDS, 0);
        masses(v[i].word.mass, v[i].emitted, certified);
    }
    for (i = 0; i < r->extent; ++i) {
        if (!r->text[i].count) continue;
        fputs("text ", stdout);
        suffix(i, 256, 1);
        printf(" %u", r->text[i].count);
        masses(r->text[i].word.mass, r->text[i].emitted, certified);
    }
    hash_text(r->observations, hex);
    printf("observations %s\n", hex);
    hash_text(r->law, hex);
    printf("law %s\n", hex);
}
