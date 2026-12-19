#ifndef ENGRAM_STORE_H
#define ENGRAM_STORE_H

#include "canon.h"
#include <sqlite3.h>

/* Checked content is immutable. A symbol holds a separate, editable
   choice of binding for each reference. Imports pin by hash. */
typedef struct Object Object;
typedef struct Symbol Symbol;
typedef sqlite3_stmt Statement;

struct Object {
    Hash key;
    Definition def;
    Canon form;
    Hash *dep;
    int visiting, retained;
    unsigned ordinal; /* Local to one frozen index. */
    Object **children;
};

struct Symbol {
    int id, pinned, input, state, relink, metadata;
    Token name;
    const char *file;
    const unsigned char *spans;
    int span_bytes;
    Object *old, *value;
    Symbol **link;
    Symbol *cause;
};

typedef struct {
    sqlite3 *db;
    const char *path;
    Object *objects[MAX_DEFS];
    int count, fuel;
    ContentSize size;
} Store;

typedef struct {
    Store local, source;
    Symbol symbols[MAX_DEFS];
    int count, checked, reused, signatures, affected, inserted, events;
    sqlite3_int64 tx;
    const char *obligation;
    Symbol *at;
    const char *chain[MAX_DEFS];
    int depth;
} Workspace;

extern Workspace world;

void open_store(Store *s, const char *path, int writing, int create);
void close_store(Store *s);
void abandon_stores(void);
void run_sql(Store *s, const char *sql);
Statement *statement(Store *s, const char *sql);
void set_text(Statement *q, int i, const char *text);
void set_int(Statement *q, int i, sqlite3_int64 n);
void set_blob(Statement *q, int i, const void *p, int length);
void set_hash(Statement *q, int i, Hash key);
int more(Statement *q);
void finish(Statement *q);
void change(Statement *q);
const char *get_text(Statement *q, int col, int limit);
const unsigned char *get_bytes(Statement *q, int col, int limit, int *size);
Hash get_hash(Statement *q, int col);
sqlite3_int64 get_int(Statement *q, int col);
int bounded(Statement *q, int col, int min, int max);
void history(int id, const char *action, const char *before, const char *after,
             const Hash *old, Hash key);

Hash parse_hash(const char *text);
const char *show_hash(Hash key);
Object *restore(Store *s, Hash key);
void save_object(Object *o);
int same_signature(Object *a, Object *b);
void bind_ref(Object *o, int i, Object *target);
void begin_world(const char *path, int writing, int create);
void read_world(void);
Symbol *lookup_name(const char *name);
Symbol *require_name(const char *name);
void edit_world(const char *file, const char *imported);
void import_object(const char *path, const char *key, const char *name);
void rename_binding(const char *old, const char *name);
typedef void (*RevisionVisitor)(uint64_t seq, uint64_t tx, unsigned binding,
                                const char *action, const char *name, Hash key);
void visit_revisions(const char *arg, RevisionVisitor visit);
void query(const char *form, const char *arg);
void answer(const char *fmt, ...);

#endif
