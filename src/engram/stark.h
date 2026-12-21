#ifndef ENGRAM_STARK_H
#define ENGRAM_STARK_H

#include "field.h"
#include "index.h"

/* A public, specialized constraint is a*b = c. Hashing the schedule
   binds all uses, including repeats. Only exact triples can share. */
typedef struct { Fp a, b, c; } Equation;
typedef struct {
    Sha3 trace;
    Equation *eq;
    unsigned *slots;
    unsigned count, capacity, uses;
} Equations;

#define PROOF_LIMIT (2u * 1024u * 1024u)
#define GATE_LIMIT (1u << 20)
#define USE_LIMIT (1u << 28)

void equations_init(Equations *e);
void equations_free(Equations *e);
void equation(Equations *e, Fp a, Fp b, Fp c);
void qualified(Equations *e, unsigned section, Slice bytes);
Slice stark_prove(const Equations *e, Hash statement);
void stark_verify(const Equations *e, Hash statement, Slice proof);

#endif
