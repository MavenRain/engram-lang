#include "evidence.h"
#include <float.h>
#include <math.h>
#include <string.h>

#ifdef __FAST_MATH__
#error "The frozen predictor requires ordered binary64 arithmetic"
#endif

static double finite_number(double x)
{
    if (!(x >= -DBL_MAX && x <= DBL_MAX))
        problem("FORWARD_RANGE", "nonfinite forward intermediate");
    return x;
}

/* Round each product before adding. In particular do not contract
   a multiply and an add inside a matrix row or a rotary pair. */
static double times(double x, double y)
{
    volatile double p = x * y;
    return p;
}

static double dot(const double *x, const double *y, unsigned n)
{
    unsigned i;
    double s = 0;
    for (i = 0; i < n; ++i) s += times(x[i], y[i]);
    return finite_number(s);
}

static void matrix(double *out, const double *weights, unsigned rows,
                   const double *x, unsigned columns)
{
    unsigned i;
    for (i = 0; i < rows; ++i)
        out[i] = dot(weights + i * columns, x, columns);
}

static void rms(double *out, const double *x, const double *weights, double epsilon)
{
    unsigned i;
    double divisor = sqrt(dot(x, x, KEY_WIDTH) / KEY_WIDTH + epsilon);
    for (i = 0; i < KEY_WIDTH; ++i)
        out[i] = finite_number(times(x[i] / divisor, weights[i]));
}

static void rotate(double *v, unsigned position)
{
    static const double period[4] = {1.0, 10.0, 100.0, 1000.0};
    unsigned j, h;
    for (j = 0; j < HEAD_WIDTH / 2; ++j) {
        double angle = (double)position / period[j];
        double c = cos(angle), s = sin(angle);
        for (h = 0; h < HEADS; ++h) {
            unsigned i = h * HEAD_WIDTH + 2 * j;
            double a = v[i], b = v[i+1];
            v[i] = finite_number(times(a, c) - times(b, s));
            v[i+1] = finite_number(times(a, s) + times(b, c));
        }
    }
}

static void attention(Predictor *p, unsigned head_id)
{
    Forecast *f = &p->last;
    unsigned begin = head_id * HEAD_WIDTH, i, j;
    double *w = f->attention[head_id];
    double top = -DBL_MAX, sum = 0;
    for (i = 0; i <= f->position; ++i) {
        w[i] = dot(f->query + begin, p->keys[i] + begin, HEAD_WIDTH) / sqrt(8.0);
        if (w[i] > top) top = w[i];
    }
    for (i = 0; i <= f->position; ++i) {
        w[i] = exp(finite_number(w[i] - top));
        sum += w[i];
    }
    /* At least one exponent is zero. Underflow contributes zero. */
    if (!(sum >= 1 && sum <= CONTEXT))
        problem("FORWARD_RANGE", "invalid attention denominator");
    for (i = 0; i <= f->position; ++i) w[i] /= sum;
    for (j = begin; j < begin + HEAD_WIDTH; ++j) {
        double out = 0;
        for (i = 0; i <= f->position; ++i)
            out += times(w[i], p->values[i][j]);
        f->context[j] = finite_number(out);
    }
}

static double silu(double gate)
{
    double z = exp(gate < 0 ? gate : -gate);
    return gate < 0 ? times(gate, z) / (1.0 + z) : gate / (1.0 + z);
}

void advance(Predictor *p, unsigned id)
{
    Forecast *f = &p->last;
    unsigned i, pos = p->next;
    double out[KEY_WIDTH];
    if (pos >= CONTEXT) problem("CONTEXT_LIMIT", "at most 256 positions including BOS");
    if (pos ? (id < FIRST_TEXT || id >= GG_TOKEN_COUNT) : id != BOS_ID)
        problem("TOKEN_ID", "invalid input token %u at position %u", id, pos);
    f->position = pos;
    f->token = id;
    memcpy(f->embedding, p->embedding + id * KEY_WIDTH, sizeof f->embedding);
    rms(f->normalized, f->embedding, p->attention_norm, p->epsilon);
    matrix(f->query, p->q, KEY_WIDTH, f->normalized, KEY_WIDTH);
    matrix(p->keys[pos], p->k, KEY_WIDTH, f->normalized, KEY_WIDTH);
    matrix(p->values[pos], p->v, KEY_WIDTH, f->normalized, KEY_WIDTH);
    rotate(f->query, pos);
    rotate(p->keys[pos], pos);
    for (i = 0; i < HEADS; ++i) attention(p, i);
    matrix(out, p->wo, KEY_WIDTH, f->context, KEY_WIDTH);
    for (i = 0; i < KEY_WIDTH; ++i)
        f->mixed[i] = finite_number(f->embedding[i] + out[i]);
    rms(f->input, f->mixed, p->ffn_norm, p->epsilon);
    matrix(f->gate, p->gate, FFN, f->input, KEY_WIDTH);
    matrix(f->up, p->up, FFN, f->input, KEY_WIDTH);
    for (i = 0; i < FFN; ++i)
        f->activated[i] = finite_number(times(silu(f->gate[i]), f->up[i]));
    matrix(out, p->down, KEY_WIDTH, f->activated, FFN);
    for (i = 0; i < KEY_WIDTH; ++i)
        f->residual[i] = finite_number(f->mixed[i] + out[i]);
    ++p->next;
    if (recording && recording->fixture) record_layer(p, id, pos);
}

void begin_prompt(Predictor *p, const Tokens *left)
{
    unsigned i;
    p->next = 0;
    advance(p, BOS_ID);
    for (i = 0; i < left->count; ++i) advance(p, left->id[i]);
}

void forecast(Predictor *p)
{
    Forecast *f = &p->last;
    double top = -DBL_MAX;
    unsigned i;
    if (!p->next) unknown("prediction before the first prompt token");
    rms(f->hidden, f->residual, p->final_norm, p->epsilon);
    f->key.dimension = KEY_WIDTH;
    for (i = 0; i < KEY_WIDTH; ++i)
        if (!round_component(f->hidden[i], KEY_SCALE, &f->key.part[i]))
            problem("KEY_RANGE", "hidden coordinate %u exceeds the fixed-point bound", i);
    f->key.norm = squared_norm(&f->key);
    matrix(f->logits, p->output, GG_TOKEN_COUNT, f->hidden, KEY_WIDTH);
    for (i = EOS_ID; i < GG_TOKEN_COUNT; ++i)
        if (f->logits[i] > top) top = f->logits[i];
    f->total = 0;
    for (i = EOS_ID; i < GG_TOKEN_COUNT; ++i) {
        double a = times(MASS_UNIT, exp(finite_number(f->logits[i] - top)));
        uint32_t m;
        if (!(a >= 0 && a <= MASS_UNIT))
            problem("FORWARD_RANGE", "invalid action score");
        m = (uint32_t)a;
        if (a - (double)m >= 0.5) ++m;
        f->mass[i] = m;
        f->total += m;
    }
    if (f->total < MASS_UNIT) problem("FORWARD_RANGE", "missing maximum mass");
    if (recording) record_forecast(p);
}
