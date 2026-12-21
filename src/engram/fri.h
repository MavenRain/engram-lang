#ifndef ENGRAM_FRI_H
#define ENGRAM_FRI_H

#include "stark.h"
#include <stdio.h>

#define TRACE_LOG 10u
#define TRACE_N (1u << TRACE_LOG)
#define RATE_INV 8u
#define DOMAIN (2u * RATE_INV * TRACE_N)
#define STRIDE (DOMAIN / TRACE_N)
#define PROBES 512u
#define SALT 32u
#define LEAVES (2u * DOMAIN)

/* A single encoder defines the prover messages and the verifier reads.
   No count or offset from the proof determines an allocation. */
typedef struct {
    Buffer sent;
    Reader received;
    Hash chain;
    unsigned step;
    FILE *random;
} Argument;

typedef struct {
    Ext state[DOMAIN], blind[DOMAIN];
    Hash tree[2u * LEAVES];
    unsigned char salt[LEAVES][SALT];
    unsigned char known[2u * LEAVES];
    unsigned query[PROBES];
} Openings;

typedef struct {
    Ext a[DOMAIN], b[DOMAIN], c[DOMAIN], w[DOMAIN];
    Ext mean;
} Reduced;

void *proof_space(size_t count, size_t width);
void require_proof(int condition, const char *why);
void exchange(Argument *arg, unsigned char *p, size_t n);
void message(Argument *arg, const char *tag, const void *p, size_t n);
void expect_hash(Argument *arg, const char *tag, Hash value);
Ext wire_ext(Argument *arg, Ext x);
void absorb_ext(Sha3 *s, Ext x);
Ext challenge(Argument *arg, const char *tag);
void random_bytes(Argument *arg, void *p, size_t n);
Ext random_ext(Argument *arg);
void commit_rows(Argument *arg, Openings *o);
void open_rows(Argument *arg, Openings *o);
void argument_fri(Argument *arg, Reduced *r);
void reduce_equations(Argument *arg, const Equations *e, Reduced *r);

#endif
