#ifndef ENGRAM_MEMORY_H
#define ENGRAM_MEMORY_H

#include "index.h"
#include "predict.h"

typedef struct Decode Decode;

#define POSITION_LIMIT 8192u
#define PROJECT_LIMIT 4u
#define SITE_LOCALS 16u
#define PROJECT_BYTES 63u

/* A goal is one declaration body. The binding number joins its entire
   checked signature, its constraints and its scope to the S5 tables. */
typedef struct {
    unsigned owner, limit, unit, first, count;
    const char *name;
    char header[CONTEXT], body[CONTEXT];
    Type *root;
} Goal;

typedef struct {
    Type *expected;
    unsigned known, locals, fragment;
} Descriptor;

typedef struct {
    Descriptor descriptor;
    char names[SITE_LOCALS][NAME_BYTES + 1];
    Type *types[SITE_LOCALS];
} Site;

typedef struct {
    Goal *goal;
    unsigned prefix, slot;
    Descriptor descriptor;
    Action label;
    IntegerKey key;
    Hash forecast;
} Occurrence;

typedef struct {
    const char *project;
    Hash space, revision;
    Goal *goals;
    unsigned goal_count, count, present, positions;
    Occurrence *rows;
    unsigned *scan;
    Slice goal_bytes, row_bytes, scan_bytes, vectors;
} Memory;

typedef struct {
    unsigned count, present;
    const Memory *bag[PROJECT_LIMIT];
} MemorySet;

typedef struct {
    unsigned eligible;
    Neighbor *rows;
    Scan scan;
} Neighborhood;

Hash observation(const Forecast *f);
MemorySet memory_set(Memory **bags, unsigned count);
Neighborhood neighborhood(const MemorySet *set, const Goal *goal, const Site *site,
                          const IntegerKey *key, Nat k);
void check_project(const char *project);
void render_goals(Memory *m, const Index *index);
Goal *named_goal(const Memory *m, const char *name);
Site describe(const Goal *goal, const unsigned char *prefix, unsigned length);
void print_site(const Memory *m, const Goal *goal, const Site *site,
                const Tokens *header, const Tokens *history,
                const unsigned char *rendered);
int compatible_site(const Site *site, const Goal *goal, const Occurrence *row);
void show_rows(const Memory *m);
void memory_command(const char *db, int argc, char **argv);
Memory *build_memory(const GGUF *base, const Index *index, Predictor *p,
                     const char *project);
void freeze_memory(Memory *m, Hash base, Hash tokenizer);
void encode_memory(Buffer *b, const Memory *m);
void encode_keys(Buffer *b, const Memory *m, const char *name, size_t offset);
void read_memory_rows(Memory *m, Slice rows, Slice scan, Slice keys);
void verify_memory(const GGUF *base, const GGUF *pack, Memory *m);
void publish_package(const GGUF *base, Index *index, const char *path,
                     Memory *memory, Predictor *p, const Decode *d);
Memory *verify_package(const GGUF *base, Index *index, const char *path,
                       const char *project, Predictor *p, const Decode *d);

#endif
