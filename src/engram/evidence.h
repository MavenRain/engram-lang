#ifndef ENGRAM_EVIDENCE_H
#define ENGRAM_EVIDENCE_H

#include "bundle.h"
#include "stark.h"

/* The single-command driver installs this observer only while deriving
   the public execution instance. No user code can construct the table. */
typedef struct {
    Equations gates;
    unsigned fixture, forward, forecast, definitions, fillings, sites, draws;
    unsigned given, checks, restored;
    Hash model;
} Evidence;

extern Evidence *recording;

enum RecordKind {
    EV_MODEL = 1, EV_TOKENIZER, EV_INPUT_FILE, EV_STORED_WORLD, EV_PROGRAM, EV_REVISION,
    EV_DECLARATIONS, EV_SYMBOLS, EV_SCOPES, EV_SCHEME, EV_EXPRESSION, EV_OBJECT_KIND,
    EV_BINDING_NAME, EV_ARTIFACT, EV_PROOF_MEMBER, EV_PROMPT, EV_POSITION, EV_OBSERVATION,
    EV_SITES, EV_OCCURRENCES, EV_VECTOR_DATA, EV_SCAN_TABLE, EV_MEMORY_ID, EV_ELIGIBLE,
    EV_SELECTED, EV_CANDIDATE, EV_DECISION, EV_OBSERVATIONS, EV_DISTRIBUTION, EV_LABEL,
    EV_TAPE, EV_OUTPUT_BYTES, EV_DRAW, EV_PROOF_BASE, EV_POLICY, EV_STEP, EV_RATIONAL,
    EV_HISTORY_IDS, EV_GRAM_COORDINATES, EV_WEIGHT, EV_ORACLE_TOTAL, EV_FORWARD_BITS,
    EV_CHECKED, EV_SIGNATURE, EV_BOUND, EV_INSTANCE, EV_LOCAL_USES
};

void event_data(unsigned tag, Slice data);
void event_word(unsigned tag, unsigned value);
void event_hash(unsigned tag, Hash value);
void event_text(unsigned tag, const char *text);
void require_bytes(Slice actual, Slice expected);
void require_number(uint64_t actual, uint64_t expected);
void record_base(const GGUF *base, const Predictor *p);
void record_layer(const Predictor *p, unsigned id, unsigned pos);
void record_forecast(const Predictor *p);
void record_index(const Index *index);
void record_definition(const Definition *d);
void record_restored(const Index *index);
void record_memory(const Memory *m);
void record_neighbors(const MemorySet *set, const Goal *goal, const Site *site,
                      const Forecast *f, const Neighborhood *n, Nat k, const Exact *votes);
void record_result(const Oracle *r, const Predictor *p);
void proof_command(const char *db, int argc, char **argv);
void execution_report(FILE *out, const Target *t, const char *tape);
void write_forward(FILE *out, const Predictor *p);
void write_stock_result(FILE *out, const Stock *s, const char *suffix);

#endif
