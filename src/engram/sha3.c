#include "sha3.h"
#include "kernel.h"
#include <string.h>

/* FIPS 202. SHA3-512 has a 576-bit rate and a 1024-bit capacity.
   The state uses a[x + 5*y]. Pack bytes into lanes explicitly. */
#define RATE 72

static uint64_t rotate(uint64_t x, unsigned n)
{
    return n ? (x << n) | (x >> (64 - n)) : x;
}

static void permute(uint64_t *a)
{
    static const uint64_t round_iota[24] = {
        0x0000000000000001ULL, 0x0000000000008082ULL,
        0x800000000000808aULL, 0x8000000080008000ULL,
        0x000000000000808bULL, 0x0000000080000001ULL,
        0x8000000080008081ULL, 0x8000000000008009ULL,
        0x000000000000008aULL, 0x0000000000000088ULL,
        0x0000000080008009ULL, 0x000000008000000aULL,
        0x000000008000808bULL, 0x800000000000008bULL,
        0x8000000000008089ULL, 0x8000000000008003ULL,
        0x8000000000008002ULL, 0x8000000000000080ULL,
        0x000000000000800aULL, 0x800000008000000aULL,
        0x8000000080008081ULL, 0x8000000000008080ULL,
        0x0000000080000001ULL, 0x8000000080008008ULL
    };
    static const unsigned rho[25] = {
         0,  1, 62, 28, 27, 36, 44,  6, 55, 20,  3, 10, 43,
        25, 39, 41, 45, 15, 21,  8, 18,  2, 61, 56, 14
    };
    int r, x, y;
    uint64_t c[5], b[25];

    for (r = 0; r < 24; ++r) {
        for (x = 0; x < 5; ++x)
            c[x] = a[x] ^ a[x+5] ^ a[x+10] ^ a[x+15] ^ a[x+20];
        for (x = 0; x < 5; ++x) {
            uint64_t d = c[(x+4)%5] ^ rotate(c[(x+1)%5], 1);
            for (y = 0; y < 5; ++y) {
                int i = x + 5*y;
                b[y + 5*((2*x + 3*y)%5)] = rotate(a[i] ^ d, rho[i]);
            }
        }
        for (y = 0; y < 25; y += 5)
            for (x = 0; x < 5; ++x)
                a[y+x] = b[y+x] ^ (~b[y+(x+1)%5] & b[y+(x+2)%5]);
        a[0] ^= round_iota[r];
    }
}

static void absorb(Sha3 *s, size_t pos, unsigned char byte)
{
    s->a[pos / 8] ^= (uint64_t)byte << (8 * (pos % 8));
}

void sha3_append(Sha3 *s, const void *data, size_t n)
{
    const unsigned char *p = data;
    while (n--) {
        absorb(s, s->at++, *p++);
        if (s->at == RATE) {
            permute(s->a);
            s->at = 0;
        }
    }
}

Hash sha3_finish(Sha3 *s)
{
    size_t i;
    Hash h;
    absorb(s, s->at, 0x06);
    absorb(s, RATE - 1, 0x80);
    permute(s->a);
    for (i = 0; i < HASH_BYTES; ++i)
        h.bytes[i] = (unsigned char)(s->a[i / 8] >> (8 * (i % 8)));
    return h;
}

int hash_same(Hash a, Hash b)
{
    return memcmp(a.bytes, b.bytes, HASH_BYTES) == 0;
}

static const char digits[] = "0123456789abcdef";

void hash_text(Hash h, char text[HASH_HEX + 1])
{
    int i;
    for (i = 0; i < HASH_BYTES; ++i) {
        text[2*i] = digits[h.bytes[i] >> 4];
        text[2*i+1] = digits[h.bytes[i] & 15];
    }
    text[HASH_HEX] = 0;
}

int hash_read(const char *text, Hash *out)
{
    int i;
    if (strlen(text) != HASH_HEX)
        return 0;
    for (i = 0; i < HASH_BYTES; ++i) {
        const char *a = strchr(digits, text[2*i]);
        const char *b = strchr(digits, text[2*i+1]);
        if (!a || !b)
            return 0;
        out->bytes[i] = (unsigned char)(16 * (a - digits) + (b - digits));
    }
    return 1;
}

/* Known answers for the empty input and the 1600-bit A3 example. */
void sha3_test(void)
{
    static const char empty[] =
        "a69f73cca23a9ac5c8b567dc185a756e97c982164fe25859e0d1dcc1475c80a6"
        "15b2123af1f5f94c11e3e9402c3ac558f500199d95b6d3e301758586281dcd26";
    static const char full[] =
        "e76dfad22084a8b1467fcf2ffa58361bec7628edf5f3fdc0e4805dc48caeeca8"
        "1b7c13c30adf52a3659584739a2df46be589c51ca1a4a8416df6545a1ce8ba00";
    unsigned char a3[200];
    Hash expected;
    Sha3 a = {{0}, 0}, b = {{0}, 0};
    memset(a3, 0xa3, sizeof a3);
    sha3_append(&b, a3, 71);
    sha3_append(&b, a3 + 71, sizeof a3 - 71);
    if (!hash_read(empty, &expected) || !hash_same(expected, sha3_finish(&a)) ||
        !hash_read(full, &expected) || !hash_same(expected, sha3_finish(&b)))
        problem("HASH_ENGINE", "SHA3-512 known answer failed");
}
