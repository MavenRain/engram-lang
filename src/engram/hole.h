#ifndef ENGRAM_HOLE_H
#define ENGRAM_HOLE_H

#include "memory.h"

typedef struct {
    const Index *index;
    const Goal *goal;
    unsigned remaining_checks;
    size_t file_size;
    Definition *saved;
    int count;
} Hole;

void prepare_fills(void);
Hole body_hole(const Index *index, const Goal *goal);
const char *refusal(Hole *hole, const unsigned char *bytes, unsigned length);

#endif
