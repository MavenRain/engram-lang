#ifndef ENGRAM_SHA3_H
#define ENGRAM_SHA3_H

#include <stddef.h>
#include <stdint.h>

#define HASH_BYTES 64
#define HASH_HEX (2 * HASH_BYTES)

typedef struct { unsigned char bytes[HASH_BYTES]; } Hash;
typedef struct { uint64_t a[25]; size_t at; } Sha3;

void sha3_append(Sha3 *s, const void *data, size_t n);
Hash sha3_finish(Sha3 *s);
void sha3_test(void);
int hash_read(const char *text, Hash *out);
void hash_text(Hash h, char text[HASH_HEX + 1]);
int hash_same(Hash a, Hash b);

#endif
