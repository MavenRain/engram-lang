#include "fri.h"
#include <stdlib.h>
#include <string.h>

void *proof_space(size_t count, size_t width)
{
    void *p;
    if (!width || !count || count > SIZE_MAX / width) unknown("execution table size");
    p = calloc(count, width);
    if (!p) unknown("execution table allocation");
    return p;
}

void require_proof(int condition, const char *why)
{
    if (!condition) problem("PROOF_INVALID", "%s", why);
}

static void domain(Sha3 *s, const char *tag)
{
    static const char prefix[] = "engram.fri.1";
    sha3_append(s, prefix, sizeof prefix);
    hash_word(s, (uint32_t)strlen(tag));
    sha3_append(s, tag, strlen(tag));
}

void equations_init(Equations *e)
{
    memset(e, 0, sizeof *e);
    domain(&e->trace, "execution");
    e->slots = proof_space(2u * GATE_LIMIT, sizeof *e->slots);
}

void equations_free(Equations *e)
{
    free(e->slots);
    free(e->eq);
    memset(e, 0, sizeof *e);
}

void qualified(Equations *e, unsigned section, Slice bytes)
{
    if (!section || bytes.size > UINT32_MAX) unknown("unframed execution input");
    hash_word(&e->trace, section);
    hash_word(&e->trace, (uint32_t)bytes.size);
    sha3_append(&e->trace, bytes.data, bytes.size);
}

void equation(Equations *e, Fp a, Fp b, Fp c)
{
    /* The table index is only a search hint. Compare all three values. */
    uint32_t x = (a * 0x9e3779b1u) ^ (b * 0x85ebca6bu) ^ (c * 0xc2b2ae35u);
    unsigned i, steps = 0;
    if (a >= FP_P || b >= FP_P || c >= FP_P) unknown("noncanonical gate");
    if (e->uses >= USE_LIMIT) unknown("execution gate use limit");
    ++e->uses;
    x ^= x >> 16;
    i = x % (2u * GATE_LIMIT);
    while (e->slots[i]) {
        Equation v = e->eq[e->slots[i]-1];
        if (a == v.a && b == v.b && c == v.c) break;
        if (++steps > 4096u) unknown("execution table probe limit");
        i = (i + 1) % (2u * GATE_LIMIT);
    }
    if (!e->slots[i]) {
        if (e->count == GATE_LIMIT) unknown("execution equation limit");
        if (e->count == e->capacity) {
            unsigned cap = e->capacity ? 2 * e->capacity : TRACE_N;
            Equation *p = realloc(e->eq, cap * sizeof *p);
            if (!p) unknown("execution equation allocation");
            e->eq = p;
            e->capacity = cap;
        }
        e->eq[e->count] = (Equation){a, b, c};
        e->slots[i] = ++e->count;
    }
    hash_word(&e->trace, 0);
    hash_word(&e->trace, e->slots[i]);
}

static Hash schedule(const Equations *e)
{
    Sha3 s = e->trace;
    unsigned j;
    hash_word(&s, UINT32_MAX);
    hash_word(&s, e->uses);
    hash_word(&s, e->count);
    for (j = 0; j < e->count; ++j) {
        hash_word(&s, e->eq[j].a);
        hash_word(&s, e->eq[j].b);
        hash_word(&s, e->eq[j].c);
    }
    return sha3_finish(&s);
}

void exchange(Argument *arg, unsigned char *p, size_t n)
{
    if (arg->random) append_bytes(&arg->sent, p, n);
    else {
        Slice input = take(&arg->received, n);
        memcpy(p, input.data, n);
    }
}

void message(Argument *arg, const char *tag, const void *p, size_t n)
{
    Sha3 s = {{0}, 0};
    if (n > UINT32_MAX || arg->step == UINT32_MAX) unknown("proof framing limit");
    domain(&s, tag);
    hash_word(&s, arg->step++);
    sha3_append(&s, arg->chain.bytes, HASH_BYTES);
    hash_word(&s, (uint32_t)n);
    sha3_append(&s, p, n);
    arg->chain = sha3_finish(&s);
}

void expect_hash(Argument *arg, const char *tag, Hash value)
{
    Hash h = value;
    exchange(arg, h.bytes, HASH_BYTES);
    require_proof(hash_same(h, value), tag);
    message(arg, tag, h.bytes, HASH_BYTES);
}

void absorb_ext(Sha3 *s, Ext x)
{
    unsigned i;
    for (i = 0; i < 4; ++i) hash_word(s, x.x[i]);
}

Ext wire_ext(Argument *arg, Ext x)
{
    unsigned j;
    for (j = 0; j < 4; ++j) {
        if (arg->random) append32(&arg->sent, x.x[j]);
        else {
            x.x[j] = read32(&arg->received);
            require_proof(x.x[j] < FP_P, "field element");
        }
    }
    return x;
}

void random_bytes(Argument *arg, void *p, size_t n)
{
    if (!arg->random || fread(p, 1, n, arg->random) != n || ferror(arg->random))
        unknown("execution mask entropy");
}

Ext random_ext(Argument *arg)
{
    Ext x;
    unsigned i;
    for (i = 0; i < 4; ++i) {
        uint32_t v;
        unsigned tries = 0;
        do {
            if (++tries > 128) unknown("mask rejection limit");
            random_bytes(arg, &v, sizeof v);
        } while (v >= 2u * FP_P);
        x.x[i] = v % FP_P;
    }
    return x;
}

Ext challenge(Argument *arg, const char *tag)
{
    Ext z;
    unsigned used = 0, attempt;
    for (attempt = 0; attempt < 32; ++attempt) {
        unsigned i;
        message(arg, tag, NULL, 0);
        for (i = 0; i < HASH_BYTES; i += 4) {
            uint32_t v = little32(arg->chain.bytes + i);
            if (v < 2u * FP_P) {
                z.x[used++] = v % FP_P;
                if (used == 4) return z;
            }
        }
    }
    unknown("proof challenge limit");
    return ext_base(0);
}

static void argument(Argument *arg, const Equations *e, Hash statement)
{
    static const unsigned char magic[] = "EGRFRI10";
    unsigned char header[40];
    Buffer frame = {header, 0, sizeof header};
    unsigned char other[sizeof header];
    Reduced *r;
    if (!e->count || e->count > GATE_LIMIT) unknown("empty or oversized execution");
    append_bytes(&frame, magic, sizeof magic - 1);
    append32(&frame, 1);
    append32(&frame, FP_P);
    append32(&frame, FP_GEN);
    append32(&frame, TRACE_N);
    append32(&frame, DOMAIN);
    append32(&frame, PROBES);
    append32(&frame, e->count);
    append32(&frame, e->uses);
    memcpy(other, header, sizeof header);
    exchange(arg, other, sizeof other);
    require_proof(!memcmp(header, other, sizeof header), "header");
    message(arg, "profile", header, sizeof header);
    expect_hash(arg, "statement", statement);
    expect_hash(arg, "execution", schedule(e));
    r = proof_space(1, sizeof *r);
    reduce_equations(arg, e, r);
    argument_fri(arg, r);
    free(r);
    expect_hash(arg, "transcript", arg->chain);
    if (!arg->random)
        require_proof(arg->received.pos == arg->received.bytes.size, "trailing proof bytes");
}

Slice stark_prove(const Equations *e, Hash statement)
{
    Argument arg = {0};
    arg.sent.data = allocate(PROOF_LIMIT, 1);
    arg.sent.limit = PROOF_LIMIT;
    arg.random = fopen("/dev/urandom", "rb");
    if (!arg.random) unknown("cannot open execution mask entropy");
    argument(&arg, e, statement);
    if (fclose(arg.random)) unknown("execution mask entropy close");
    return (Slice){arg.sent.data, arg.sent.used};
}

void stark_verify(const Equations *e, Hash statement, Slice proof)
{
    Argument arg = {0};
    require_proof(proof.size <= PROOF_LIMIT, "proof size");
    arg.received = (Reader){proof, 0, "PROOF_INVALID"};
    argument(&arg, e, statement);
}
