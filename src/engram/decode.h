#ifndef ENGRAM_DECODE_H
#define ENGRAM_DECODE_H

#include "hole.h"
#include "law.h"

#define TEXT_IDS (GG_TOKEN_COUNT - FIRST_TEXT)
#define ACTIONS (TEXT_IDS + 1)
#define RESIDUAL_LIMIT 2u

struct Decode {
    const char *name;
    Tokens history;
    unsigned budget;
    Nat k;
    Exact alpha;
    unsigned empty, more;
    int print;
    Memory *additional[PROJECT_LIMIT - 1];
    Index *inputs[PROJECT_LIMIT - 1];
};

typedef struct {
    unsigned count;
    Coefficient word;
    Exact emitted;
} Rendering;

typedef struct {
    Language tree;
    Rendering *text;
    unsigned extent, legal, texts;
    Exact rho;
    Coefficient derivative;
    Hash observations, law;
} Oracle;

Oracle *decode(const Index *index, Memory *memory, Predictor *p, const Decode *d, int unshared);
MemorySet chosen_memory(Memory *memory, const Decode *d);
void show_mix(Memory *memory, Predictor *p, const Decode *d);
void write_oracle(FILE *stream, const Oracle *result);
void show_oracle(const Oracle *result);
Slice decode_fields(const GGUF *base, const Index *index, Memory *memory,
                    Predictor *p, const Decode *d, const Metadata *expected,
                    Oracle **out, int unshared);
void decode_request(const GGUF *base, Predictor *p, Decode *d, int argc, char **argv);
void decode_command(const char *db, int argc, char **argv);

#endif
