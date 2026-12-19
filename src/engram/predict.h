#ifndef ENGRAM_PREDICT_H
#define ENGRAM_PREDICT_H

#include "gguf.h"
#include "similarity.h"

#define CONTEXT 256u
#define HEADS 4u
#define HEAD_WIDTH 8u
#define FFN 64u
#define KEY_SCALE 256u
#define MASS_UNIT 16777216u
#define BOS_ID 1u
#define EOS_ID 2u
#define FIRST_TEXT 3u

typedef struct {
    unsigned count, id[CONTEXT - 1];
} Tokens;

/* position is the last observed model input. At zero it is BOS.
   Only rows through that position have a defined cache entry. */
typedef struct {
    unsigned position, token;
    double embedding[KEY_WIDTH], normalized[KEY_WIDTH], query[KEY_WIDTH];
    double attention[HEADS][CONTEXT], context[KEY_WIDTH], mixed[KEY_WIDTH];
    double input[KEY_WIDTH], gate[FFN], up[FFN], activated[FFN];
    double residual[KEY_WIDTH], hidden[KEY_WIDTH], logits[GG_TOKEN_COUNT];
    uint32_t mass[GG_TOKEN_COUNT];
    uint64_t total;
    IntegerKey key;
} Forecast;

typedef struct {
    const double *embedding, *attention_norm, *q, *k, *v, *wo;
    const double *ffn_norm, *gate, *up, *down, *final_norm, *output;
    double epsilon;
    unsigned encode[256];
    unsigned char decode[GG_TOKEN_COUNT];
    double keys[CONTEXT][KEY_WIDTH], values[CONTEXT][KEY_WIDTH];
    Forecast last;
    unsigned next;
} Predictor;

Predictor *predictor(const GGUF *base);
Tokens tokenize(const Predictor *p, const char *text);
Tokens history_tokens(const Predictor *p, const char *arg);
void begin_prompt(Predictor *p, const Tokens *left);
void advance(Predictor *p, unsigned id);
void forecast(Predictor *p);
void print_key(const IntegerKey *key);
void print_forecast(const Forecast *f);
void prediction_command(const char *op, int argc, char **argv);

#endif
