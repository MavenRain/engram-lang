#ifndef ENGRAM_INDEX_H
#define ENGRAM_INDEX_H

#include "gguf.h"
#include "store.h"

typedef struct {
    unsigned char *data; /* NULL only for the append-only file sizing pass. */
    size_t used, limit;
} Buffer;

/* All views are slices of the validated package. Display names and
   their coordinates are in the corresponding restored definitions. */
typedef struct {
    Object *value;
    unsigned unit, limit, pinned;
    Slice links, positions, events;
} FrozenBinding;

typedef struct {
    int stored;
    const char *text; /* File world, including original lexical boundaries. */
    unsigned count;
    Object *objects[MAX_DEFS];
    Object *restored[MAX_DEFS];
    unsigned units[MAX_DEFS];
    FrozenBinding bindings[MAX_DEFS];
    Slice instances[MAX_DEFS];
    Hash base, source, program, revision;
    Slice declarations, symbols, scopes;
} Index;

void wire_string(Buffer *b, const char *s);
void wire_text(Buffer *b, const char *name, const char *value);
void wire_array(Buffer *b, const char *name, Slice data);
void append_bytes(Buffer *b, const void *p, size_t n);
void append32(Buffer *b, uint32_t n);
void append64(Buffer *b, uint64_t n);
void append_text(Buffer *b, const char *s);
void append_key(Buffer *b, Hash key);
size_t open_field(Buffer *b);
void fill_word(Buffer *b, size_t at, uint32_t n);
Slice close_field(Buffer *b, size_t at);
Hash digest_bytes(Slice s);
void hash_word(Sha3 *s, uint32_t n);
void write_instance(Buffer *b, Definition *d);
void check_instance(Slice bytes, Definition *d);
const char *declaration_kind(Definition *d);
unsigned scope_limit(const Index *index, const Symbol *s);
void index_scopes(Buffer *b, Symbol *s);
void index_symbols(Index *index, Buffer *b);
Index *freeze_index(const GGUF *base, const char *db, const char *file);
void restore_index(Index *index, Slice objects, Slice symbols, Slice scopes);
void read_snapshot(Index *index, Slice objects, Slice symbols);
Index *replay_file(const GGUF *base, Slice source);
Index *replay_store(const GGUF *base, Hash history, Slice objects, Slice symbols);
void encode_index(Buffer *b, const GGUF *base, const Index *index);
const char *write_private(const char *path, Slice output);
void publish_private(const char *path);
void show_index(const Index *index);
void show_facts(const Index *index, const char *name);
void show_instance(const Index *index, const char *name);

#endif
