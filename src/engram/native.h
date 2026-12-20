#ifndef ENGRAM_NATIVE_H
#define ENGRAM_NATIVE_H

#include "bundle.h"

void load_base(const GGUF *base, const Predictor *predict, Hash expected);
unsigned write_sample(FILE *stream, const Target *t, const char *source,
                      int replay, unsigned char *suffix);
void sample_target(const Target *t, const char *source, int replay);
struct llama_vocab;
const char *measure_grammar(const Stock *s, const struct llama_vocab *vocab);
void coverage(const Stock *s, Slice model);
void proxy_failure(int rc, const char *code);
void proxy_request(const char *path, Hash receipt, const char *op, char **argv);
void consume_target(int argc, char **argv);

#endif
