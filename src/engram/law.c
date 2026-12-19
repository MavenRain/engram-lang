#include "law.h"

Mixture mixture(Exact alpha, const Exact *votes, unsigned size)
{
    unsigned i;
    Exact total = alpha;
    if (!positive(alpha)) fail("PRIOR", "prior strength must be positive");
    for (i = 0; i < size; ++i) total = plus_q(total, votes[i]);
    return (Mixture){alpha, total};
}

Exact mixed(Mixture mix, Exact base, Exact votes)
{
    if (equal_q(mix.normalizer, mix.prior)) return base;
    return over_q(plus_q(times_q(mix.prior, base), votes), mix.normalizer);
}

Coefficient exclude(void)
{
    return (Coefficient){0, q_zero};
}

Coefficient scale_e(Exact factor, Coefficient x)
{
    return (Coefficient){x.legal, times_q(factor, x.mass)};
}

Coefficient sum_e(Coefficient a, Coefficient b)
{
    return (Coefficient){a.legal || b.legal, plus_q(a.mass, b.mass)};
}

Verdict verdict(Coefficient total)
{
    if (!total.legal) {
        if (positive(total.mass)) unknown("illegal positive weight");
        return NO_COMPLETION;
    }
    return positive(total.mass) ? CERTIFIED : UNSUPPORTED;
}

Language language(unsigned letters, unsigned count)
{
    if (!count || (letters && count > (UINT32_MAX - 1u) / letters))
        unknown("decoder table size");
    return (Language){letters, count, allocate(count, sizeof(Vertex))};
}

static void agree(Coefficient a, Coefficient b)
{
    if (a.legal != b.legal || !equal_q(a.mass, b.mass))
        unknown("word and branch judgments disagree");
}

static Exact probability(Exact z, Coefficient branch)
{
    Exact q;
    if (!branch.legal && positive(branch.mass)) unknown("illegal positive branch");
    q = over_q(branch.mass, z);
    if (!equal_q(times_q(z, q), branch.mass)) unknown("branch certificate failed");
    return q;
}

/* D6 and D7. At a leaf the range of text children is empty.
   An unsupported node has Live but no choices. */
static void fold_vertex(Language tree, unsigned i)
{
    Vertex *v = tree.v + i;
    unsigned first = 1 + i * tree.letters;
    unsigned j, count = first < tree.count ? tree.letters : 0;
    Coefficient total = v->close;
    if (count && count > tree.count - first) unknown("partial decoder level");
    for (j = 0; j < count; ++j) {
        Vertex *w = tree.v + first + j;
        w->branch = scale_e(w->incoming, w->total);
        total = sum_e(total, w->branch);
    }
    v->total = total;
    v->end_choice = q_zero;
    if (verdict(total) == CERTIFIED) {
        Exact sum;
        v->end_choice = probability(total.mass, v->close);
        sum = v->end_choice;
        for (j = 0; j < count; ++j) {
            Vertex *w = tree.v + first + j;
            w->choice = probability(total.mass, w->branch);
            sum = plus_q(sum, w->choice);
        }
        if (!equal_q(sum, q_one)) unknown("conditional probabilities do not sum to one");
    }
}

/* Independent complete-word sum. Start at each possible end once.
   Walk back to the root, without using the fold or its totals. The
   same word is a suffix at every ancestor, in exactly one branch.
   Multiply actual step choices separately to check the emission law. */
void condition(Language tree)
{
    unsigned i;
    Vertex *v = tree.v;
    Coefficient *sums = allocate(tree.count, sizeof(Coefficient));
    Coefficient *branches = allocate(tree.count, sizeof(Coefficient));
    Exact emitted = q_zero;
    int supported;
    for (i = tree.count; i; --i) {
        v[i-1].choice = q_zero;
        sums[i-1] = branches[i-1] = exclude();
        fold_vertex(tree, i-1);
    }
    supported = verdict(v[0].total) == CERTIFIED;
    for (i = 0; i < tree.count; ++i) {
        unsigned at = i;
        Exact q = v[i].end_choice;
        Coefficient word = v[i].close;
        for (;;) {
            sums[at] = sum_e(sums[at], word);
            if (!at) break;
            word.mass = times_q(word.mass, v[at].incoming);
            branches[at] = sum_e(branches[at], word);
            q = times_q(q, v[at].choice);
            at = (at - 1) / tree.letters;
        }
        v[i].word = word;
        v[i].emitted = q;
        if (supported && !equal_q(q, over_q(word.mass, v[0].total.mass)))
            unknown("emission differs from conditional word mass");
        emitted = plus_q(emitted, q);
    }
    for (i = 0; i < tree.count; ++i) {
        agree(v[i].total, sums[i]);
        if (i) agree(v[i].branch, branches[i]);
    }
    if (!equal_q(emitted, supported ? q_one : q_zero))
        unknown("emission normalization failed");
}
