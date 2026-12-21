#include "evidence.h"
#include <stdio.h>
#include <string.h>

/* One token spells one byte. A legal comment can include arbitrary
   bytes. Refuse an unsupported language instead of losing such a word. */
static int printable(unsigned b)
{
    return b == '\t' || b == '\r' || b == '\n' || (b >= 32 && b <= 126);
}

static void literal(Buffer *b, const char *s)
{
    append_bytes(b, s, strlen(s));
}

static void escape_byte(Buffer *b, unsigned c)
{
    static const char digits[] = "0123456789ABCDEF";
    char escape[4] = {'\\', 'x', digits[c / 16], digits[c % 16]};
    if (!printable(c)) problem("STOCK_BYTE", "legal suffix outside the ASCII profile");
    append_bytes(b, escape, sizeof escape);
}

static void alternative(Buffer *b, int *seen)
{
    if (*seen) literal(b, " | ");
    *seen = 1;
}

/* Project the whole-program decision onto bytes, without consulting a
   forecast. At depth two, collect all second bytes for each first byte.
   A missing solution widens to epsilon. GBNF has no empty-language rule. */
static Slice upper_bound(Stock *s, unsigned char *body)
{
    Hole h = body_hole(s->index, s->goal);
    Buffer b = {allocate(GRAMMAR_LIMIT + 1, 1), 0, GRAMMAR_LIMIT};
    unsigned n = s->history.count, x, y;
    int any = 0;
    literal(&b, "root ::= ");
    if (!refusal(&h, body, n)) {
        literal(&b, "\"\"");
        any = 1;
    }
    if (n < s->budget) {
        for (x = 0; x < 256; ++x) {
            int child = 0;
            body[n] = (unsigned char)x;
            if (!refusal(&h, body, n + 1)) {
                alternative(&b, &any);
                literal(&b, "\"");
                escape_byte(&b, x);
                literal(&b, "\"");
            }
            if (n + 1 == s->budget) continue;
            for (y = 0; y < 256; ++y) {
                body[n+1] = (unsigned char)y;
                if (refusal(&h, body, n + 2)) continue;
                if (!child) {
                    alternative(&b, &any);
                    literal(&b, "\"");
                    escape_byte(&b, x);
                    literal(&b, "\" [");
                    child = 1;
                }
                escape_byte(&b, y);
            }
            if (child) literal(&b, "]");
        }
    }
    if (!any) literal(&b, "\"\"");
    literal(&b, "\n");
    return (Slice){b.data, b.used};
}

/* Render one literal history slot. Scope is a bounded prefix in checked
   declaration order. Reserve BOS, the tokenizer's extra space and EOS. */
static void template_for(Stock *s, const unsigned char *body)
{
    const Goal *g = s->goal;
    static const char slot[] = "{{ .Prompt }}";
    Buffer text = {allocate(CONTEXT + 1, 1), 0, CONTEXT};
    Buffer pattern = {allocate(CONTEXT + 1, 1), 0, CONTEXT};
    char heading[80];
    unsigned i;
    size_t header = strlen(g->header), room;
    int n = snprintf(heading, sizeof heading, "-- goal %u scope %u left %u\n",
                     g->owner, g->limit, s->budget - s->history.count);
    if (n <= 0 || (size_t)n >= sizeof heading) unknown("invalid stock heading");
    room = (size_t)s->budget + 3;
    if (room < sizeof slot - 1) room = sizeof slot - 1;
    if ((size_t)n + header + room > CONTEXT)
        problem("STOCK_CONTEXT", "compiler facts and completion exceed context");
    literal(&text, heading);
    for (i = 0; i < g->limit; ++i) {
        Symbol *sym = &world.symbols[i];
        const char *name = sym->name.text;
        const char *kind = declaration_kind(&sym->value->def);
        if (i + 1 == g->owner) continue;
        if (text.used + 5 + strlen(name) + strlen(kind) + header + room > CONTEXT) break;
        literal(&text, "-- ");
        literal(&text, name);
        literal(&text, ":");
        literal(&text, kind);
        literal(&text, "\n");
    }
    literal(&text, g->header);
    append_bytes(&pattern, text.data, text.used);
    literal(&pattern, slot);
    append_bytes(&text, body, s->history.count);
    s->pattern = (Slice){pattern.data, pattern.used};
    s->prompt = (Slice){text.data, text.used};
}

void stock_language(Stock *s)
{
    unsigned i;
    unsigned char body[CONTEXT];
    if (s->budget >= CONTEXT || s->history.count > s->budget ||
        s->budget - s->history.count > RESIDUAL_LIMIT)
        problem("STOCK_BUDGET", "expected zero to two remaining text actions");
    for (i = 0; i < s->history.count; ++i) {
        body[i] = s->predict->decode[s->history.id[i]];
        if (!printable(body[i])) problem("STOCK_BYTE", "unsupported history byte");
    }
    template_for(s, body);
    s->grammar = upper_bound(s, body);
}

void write_stock_result(FILE *out, const Stock *s, const char *suffix)
{
    Tokens ids = history_tokens(s->predict, suffix);
    unsigned n = s->history.count, i;
    unsigned char body[CONTEXT];
    Hole h = body_hole(s->index, s->goal);
    const char *code;
    if (ids.count > s->budget - n) problem("STOCK_BUDGET", "suffix exceeds the pinned budget");
    for (i = 0; i < n; ++i) body[i] = s->predict->decode[s->history.id[i]];
    for (i = 0; i < ids.count; ++i) body[n+i] = s->predict->decode[ids.id[i]];
    if (recording) {
        event_word(EV_BOUND, s->budget);
        event_word(EV_HISTORY_IDS, n);
        for (i = 0; i < n; ++i) event_word(EV_HISTORY_IDS, s->history.id[i]);
        event_word(EV_OUTPUT_BYTES, ids.count);
        for (i = 0; i < ids.count; ++i) event_word(EV_LABEL, ids.id[i]);
        event_data(EV_OUTPUT_BYTES, (Slice){body, n + ids.count});
    }
    code = refusal(&h, body, n + ids.count);
    if (code) fprintf(out, "reject %s\n", code);
    else fputs("accept\n", out);
}

void stock_accept(const Stock *s, const char *suffix)
{
    write_stock_result(stdout, s, suffix);
}
