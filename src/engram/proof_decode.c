#include "evidence.h"
#include <string.h>

/* Compare signed cosines by Euclidean quotients. The production scan
   uses four-limb cross products. Neither path drops a boundary tie. */
static int ratios(uint64_t a, uint64_t b, uint64_t c, uint64_t d)
{
    int direction = 1;
    for (;;) {
        uint64_t x = a/b, y = c/d;
        if (x != y) return x > y ? direction : -direction;
        x = a % b;
        y = c % d;
        if (!x || !y) return x == y ? 0 : x ? direction : -direction;
        a = b;
        b = x;
        c = d;
        d = y;
        direction = -direction;
    }
}

static uint64_t square_gram(GramTriple g)
{
    return (uint64_t)(g.dot * g.dot);
}

static int rank_order(GramTriple a, GramTriple b)
{
    int sign_a = (a.dot > 0) - (a.dot < 0);
    int sign_b = (b.dot > 0) - (b.dot < 0);
    if (sign_a != sign_b) return sign_a - sign_b;
    return sign_a * ratios(square_gram(a), (uint64_t)a.left * a.right,
                           square_gram(b), (uint64_t)b.left * b.right);
}

static Fp coordinate(int32_t a)
{
    return a < 0 ? FP_P - (Fp)(-a) : (Fp)a;
}

static GramTriple gram_check(const IntegerKey *a, const Neighbor *v)
{
    GramTriple g = direct_gram(a, v->key);
    unsigned i;
    int64_t dot = 0;
    if (!g.left || !g.right) unknown("zero witness norm");
    for (i = 0; i < KEY_WIDTH; ++i) {
        int32_t x = a->part[i], y = v->key->part[i];
        int32_t term = x*y;
        if (x && y) equation(&recording->gates, coordinate(x), coordinate(y), coordinate(term));
        dot += term;
    }
    require_number((uint64_t)dot, (uint64_t)g.dot);
    require_number((uint64_t)g.dot, (uint64_t)v->gram.dot);
    require_number(g.left, v->gram.left);
    require_number(g.right, v->gram.right);
    return g;
}

void record_neighbors(const MemorySet *set, const Goal *goal, const Site *site,
                      const Forecast *f, const Neighborhood *n, Nat k, const Exact *votes)
{
    unsigned char eligible[PROJECT_LIMIT][MEMORY_LIMIT] = {{0}};
    unsigned i, j, count = 0, better = 0, selected = 0;
    Exact tally[ACTIONS];
    GramTriple previous = {0, 0, 0};
    ++recording->sites;
    for (i = 0; i < ACTIONS; ++i) tally[i] = q_zero;
    for (i = 0; i < set->count; ++i) {
        const Memory *m = set->bag[i];
        for (j = 0; j < m->count; ++j) {
            const Occurrence *row = &m->rows[j];
            if (row->key.norm && compatible_site(site, goal, row)) {
                eligible[i][j] = 1;
                event_word(EV_ELIGIBLE, i*MEMORY_LIMIT + j);
                ++count;
            }
        }
    }
    if (count != n->eligible) unknown("execution eligibility differs");
    for (i = 0; i < count; ++i) {
        const Neighbor *v = &n->rows[i];
        unsigned project = v->origin / MEMORY_LIMIT;
        unsigned origin = v->origin % MEMORY_LIMIT;
        const Occurrence *row;
        GramTriple g;
        int order;
        if (project >= set->count || !eligible[project][origin])
            unknown("missing or repeated execution origin");
        eligible[project][origin] = 0;
        row = &set->bag[project]->rows[origin];
        if (v->key != &row->key || v->action.end != row->label.end ||
            v->action.token != row->label.token)
            unknown("wrong evidence at execution origin");
        if (!k || !f->key.norm) continue;
        g = gram_check(&f->key, v);
        order = i ? rank_order(previous, g) : 1;
        if (order < 0 || (!order && n->rows[i-1].origin >= v->origin))
            unknown("rank or stable tie order");
        if (order) better = i;
        previous = g;
        if (better < k) {
            unsigned action = v->action.end ? 0 : v->action.token - EOS_ID;
            if (action >= ACTIONS) unknown("execution vote action");
            event_word(EV_SELECTED, v->origin);
            event_word(EV_LABEL, action);
            ++selected;
            if (g.dot > 0) {
                Exact vote = fraction(square_gram(g), (uint64_t)g.left * g.right);
                tally[action] = plus_q(tally[action], vote);
            }
        }
    }
    require_number(selected, n->scan.selected);
    for (i = 0; i < ACTIONS; ++i)
        if (!equal_q(tally[i], votes[i])) unknown("execution vote sum");
}

static void checked_branch(Coefficient branch, Exact z, Exact choice)
{
    unsigned legal = (unsigned)branch.legal;
    equation(&recording->gates, legal, legal, legal);
    equation(&recording->gates, (unsigned)positive(branch.mass), 1-legal, 0);
    if (positive(z)) {
        if (!equal_q(times_q(z, choice), branch.mass)) unknown("execution Z*q differs");
    } else if (positive(choice) || positive(branch.mass)) unknown("choice at zero mass");
}

/* Count every ID word before projecting to text. Reconstruct the
   complete-word products and the alias classes from the other end. */
void record_result(const Oracle *r, const Predictor *p)
{
    unsigned i, legal = 0, groups = 0;
    const Vertex *v = r->tree.v;
    size_t mark = arena_mark();
    Rendering *texts = allocate(r->extent, sizeof(Rendering));
    event_hash(EV_OBSERVATIONS, r->observations);
    event_hash(EV_DISTRIBUTION, r->law);
    event_word(EV_STEP, (unsigned)verdict(v->total));
    require_number((unsigned)r->derivative.legal, (unsigned)v->total.legal);
    if (!equal_q(times_q(r->rho, v->total.mass), r->derivative.mass))
        unknown("forced history derivative");
    for (i = 0; i < r->tree.count; ++i) {
        const Vertex *u = v+i;
        unsigned first = i*TEXT_IDS+1, j, at = i;
        unsigned group = 0, multiplier = 1;
        Exact q = u->end_choice, z = u->total.mass;
        Coefficient total = u->close;
        checked_branch(u->close, z, q);
        if (first < r->tree.count) {
            for (j = 0; j < TEXT_IDS; ++j) {
                const Vertex *child = v+first+j;
                unsigned a = (unsigned)total.legal, b = (unsigned)child->branch.legal;
                checked_branch(child->branch, z, child->choice);
                require_number(b, (unsigned)child->total.legal);
                if (!equal_q(times_q(child->incoming, child->total.mass), child->branch.mass))
                    unknown("execution child mass");
                total = sum_e(total, child->branch);
                equation(&recording->gates, 1-a, 1-b, 1-(unsigned)total.legal);
                q = plus_q(q, child->choice);
            }
        }
        if (!equal_q(total.mass, z) || total.legal != u->total.legal ||
            !equal_q(q, positive(z) ? q_one : q_zero))
            unknown("execution vertex normalization");
        if (!u->word.legal) continue;
        ++legal;
        q = u->end_choice;
        while (at) {
            unsigned id = FIRST_TEXT + (at-1) % TEXT_IDS;
            q = times_q(q, v[at].choice);
            group += multiplier * (1u + p->decode[id]);
            multiplier *= 256u;
            at = (at-1) / TEXT_IDS;
        }
        if (group >= r->extent || !equal_q(q, u->emitted))
            unknown("execution ID product");
        if (!texts[group].count) {
            ++groups;
            texts[group].emitted = q_zero;
            texts[group].word = exclude();
        }
        ++texts[group].count;
        texts[group].word = sum_e(texts[group].word, u->word);
        texts[group].emitted = plus_q(texts[group].emitted, q);
    }
    require_number(groups, r->texts);
    require_number(legal, r->legal);
    for (i = 0; i < r->extent; ++i) {
        const Rendering *t = &texts[i];
        if (t->count != r->text[i].count) unknown("alias multiplicity differs");
        if (!t->count) continue;
        if (!equal_q(t->word.mass, r->text[i].word.mass) ||
            !equal_q(t->emitted, r->text[i].emitted)) unknown("alias sums differ");
        checked_branch(t->word, v->total.mass, t->emitted);
    }
    release_since(mark);
}
