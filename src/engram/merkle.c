#include "fri.h"
#include <string.h>

/* Two separate leaves per point. Only a state leaf is needed at the
   shifted point. Opening its blind as well would spend another mask. */
static Ext *cell(Openings *o, unsigned i)
{
    return (i & 1u) ? &o->blind[i/2] : &o->state[i/2];
}

static Hash leaf(Openings *o, unsigned i)
{
    static const char label[] = "engram.fri.1.leaf";
    Sha3 s = {{0}, 0};
    sha3_append(&s, label, sizeof label);
    hash_word(&s, i);
    sha3_append(&s, o->salt[i], SALT);
    absorb_ext(&s, *cell(o, i));
    return sha3_finish(&s);
}

static Hash parent(const Openings *o, unsigned i)
{
    static const char label[] = "engram.fri.1.node";
    Sha3 s = {{0}, 0};
    sha3_append(&s, label, sizeof label);
    hash_word(&s, i);
    sha3_append(&s, o->tree[2*i].bytes, HASH_BYTES);
    sha3_append(&s, o->tree[2*i+1].bytes, HASH_BYTES);
    return sha3_finish(&s);
}

void commit_rows(Argument *arg, Openings *o)
{
    unsigned i;
    if (arg->random) {
        random_bytes(arg, o->salt, sizeof o->salt);
        for (i = 0; i < LEAVES; ++i) o->tree[LEAVES+i] = leaf(o, i);
        for (i = LEAVES-1; i; --i) o->tree[i] = parent(o, i);
    }
    exchange(arg, o->tree[1].bytes, HASH_BYTES);
    message(arg, "trace-root", o->tree[1].bytes, HASH_BYTES);
}

static void queries(Argument *arg, Openings *o)
{
    unsigned i;
    for (i = 0; i < PROBES; ++i) {
        unsigned at = 2 * (i % (HASH_BYTES/2));
        const unsigned char *p;
        unsigned j;
        if (!at) message(arg, "queries", NULL, 0);
        p = arg->chain.bytes + at;
        j = ((unsigned)p[0] + 256u * p[1]) % DOMAIN;
        o->query[i] = j;
        o->known[LEAVES + 2*j] = 1;
        o->known[LEAVES + 2*j+1] = 1;
        o->known[LEAVES + 2*((j + STRIDE) % DOMAIN)] = 1;
    }
}

/* Sorted leaves, then missing siblings from the bottom up.
   Their coordinates are implicit. No supplied path or flag is used. */
void open_rows(Argument *arg, Openings *o)
{
    Hash root = o->tree[1], h;
    Sha3 s = {{0}, 0};
    unsigned i, width;
    queries(arg, o);
    for (i = 0; i < LEAVES; ++i) {
        Ext *v;
        if (!o->known[LEAVES+i]) continue;
        v = cell(o, i);
        exchange(arg, o->salt[i], SALT);
        *v = wire_ext(arg, *v);
        o->tree[LEAVES+i] = leaf(o, i);
        sha3_append(&s, o->tree[LEAVES+i].bytes, HASH_BYTES);
    }
    for (width = LEAVES; width > 1; width /= 2) {
        for (i = width; i < 2*width; i += 2) {
            unsigned j;
            if (!o->known[i] && !o->known[i+1]) continue;
            if (!o->known[i] || !o->known[i+1]) {
                j = o->known[i] ? i + 1 : i;
                exchange(arg, o->tree[j].bytes, HASH_BYTES);
                sha3_append(&s, o->tree[j].bytes, HASH_BYTES);
            }
            o->tree[i/2] = parent(o, i/2);
            o->known[i/2] = 1;
        }
    }
    require_proof(hash_same(root, o->tree[1]), "trace authentication");
    h = sha3_finish(&s);
    message(arg, "openings", h.bytes, HASH_BYTES);
}
