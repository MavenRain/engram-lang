#ifndef ENGRAM_CANON_H
#define ENGRAM_CANON_H

#include "kernel.h"
#include "sha3.h"

/* One slot per free occurrence. Type slots come before body slots.
   Locations are parallel metadata. They never enter the digest. */
typedef struct {
    const char *sig, *body;
    int ntype, nref, nloc, tokens;
    Expr **use;
    Token **loc;
} Canon;

typedef struct { size_t bytes; int tokens; } ContentSize;
void measure(ContentSize *size, const Canon *c);
Canon canonical(Definition *d);
Hash identify(const Canon *c, const Hash *dependencies);
typedef struct {
    Canon form;
    Hash key, *dep;
    int *target;
} Resolved;

Resolved *resolve_file(void);
void hash_program(void);

#endif
