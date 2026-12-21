#ifndef ENGRAM_FIELD_H
#define ENGRAM_FIELD_H

#include <stdint.h>

/* p - 1 = 15 * 2^27. The constant in u^4 = 31 is a nonsquare.
   The FFT twiddles stay in the ground field even on the shifted domain. */
#define FP_P 2013265921u
#define FP_GEN 31u

typedef uint32_t Fp;
typedef struct { Fp x[4]; } Ext;

static inline Fp fp_add(Fp a, Fp b)
{
    Fp s = a + b;
    return s < FP_P ? s : s - FP_P;
}

static inline Fp fp_sub(Fp a, Fp b)
{
    return a >= b ? a - b : a + FP_P - b;
}

static inline Fp fp_mul(Fp a, Fp b)
{
    return (Fp)(((uint64_t)a * b) % FP_P);
}

static inline Fp fp_pow(Fp a, unsigned power)
{
    Fp result = 1;
    while (power) {
        if (power & 1u) result = fp_mul(result, a);
        a = fp_mul(a, a);
        power >>= 1;
    }
    return result;
}

static inline Ext ext_base(Fp a)
{
    Ext r = {{a, 0, 0, 0}};
    return r;
}

static inline Ext ext_scale(Ext a, Fp v)
{
    unsigned i;
    for (i = 0; i < 4; ++i) a.x[i] = fp_mul(a.x[i], v);
    return a;
}

static inline Ext ext_add(Ext a, Ext b)
{
    unsigned i;
    for (i = 0; i < 4; ++i) a.x[i] = fp_add(a.x[i], b.x[i]);
    return a;
}

static inline Ext ext_sub(Ext a, Ext b)
{
    unsigned i;
    for (i = 0; i < 4; ++i) a.x[i] = fp_sub(a.x[i], b.x[i]);
    return a;
}

static inline int ext_same(Ext a, Ext b)
{
    unsigned i;
    for (i = 0; i < 4; ++i) if (a.x[i] != b.x[i]) return 0;
    return 1;
}

static inline Ext ext_mul(Ext a, Ext b)
{
    /* At most four terms, each below 2^62. Reduce before the twist. */
    uint64_t c[7] = {0};
    unsigned i, j;
    Ext z;
    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j) c[i+j] += (uint64_t)a.x[i] * b.x[j];
    for (i = 0; i < 3; ++i)
        z.x[i] = fp_add((Fp)(c[i] % FP_P), fp_mul(FP_GEN, (Fp)(c[i+4] % FP_P)));
    z.x[3] = (Fp)(c[3] % FP_P);
    return z;
}

#endif
