#ifndef ENGRAM_LIMB_WITNESS_H
#define ENGRAM_LIMB_WITNESS_H

#include "evidence.h"

/* The reference uses little-endian base 2^32 digits. Only the
   arithmetic and its execution checker need this representation. */
#define LIMBS 32u
typedef struct { unsigned size; uint32_t digit[LIMBS]; } Big;
struct Large { Big n, d; };

void rational_gate(int sum, Exact x, Exact y, Exact z);
void boundary_gate(const Big *num, const Big *den, unsigned digit, const Big *rest);

#endif
