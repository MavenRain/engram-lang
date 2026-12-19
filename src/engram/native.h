#ifndef ENGRAM_NATIVE_H
#define ENGRAM_NATIVE_H

#include "target.h"

void load_base(const GGUF *base, const Predictor *predict, Hash expected);
void sample_target(const Target *t, const char *source, int replay);
void consume_target(int argc, char **argv);

#endif
