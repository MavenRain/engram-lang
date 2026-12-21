#include "evidence.h"
#include <float.h>
#include <math.h>
#include <string.h>

#ifdef __FAST_MATH__
#error "The forward relation requires separate rounded operations"
#endif

/* Pin the complete base, asym, angled, zero, tilted and aligned files. */
static const char *const fixture_hashes[] = {
    "5e7d8757c062b99c88dddcd88c0dee5906f9093a6d520e4426de4135c5c89bf5"
    "897d13a54d6acad33776185cbb5e381e5b0a03b4fdcb9614ce3ddfebe1c18b10",
    "391900b6bbde5991750ddb629c5505ecbbbee168163f76ef4ceceea068fb4c3d"
    "f372342daba7d40162f3b0844d22dd47f502c621c9a95859c5fb84cf8705d15b",
    "c610b74c979513d9a7423bf7204b04ffd0f3ef742b8e7fd5c395ed2dd6b9c9bf"
    "83d7a47f49f36eaf39b9b8cb319a61f7b880eaf36b9c25ae88c7dfc01d932b17",
    "aeae54e2afc944f76c20b94547f386a4c2ae15b0c9191342de6389debecb5074"
    "0b5c128a9442559ab3889ba6eacc2e490b11d5a7435051406164e8cf7e860e42",
    "8562030cfbc2b8281872ab110a3cede5aee715b85190cae54e5c8ac3b6a60f4b"
    "9c6ea28610bef83ed42d76a6c30c5fbb6a3aaaa13df8cade0adc54867dc34adc",
    "01591184351c1a063dd5920c054f888eb75e11ce2dbd84153608c480e4397df8"
    "5aba88e108455627a684d32481dc864ec0a7097fd11f994f52ea4666d809c594"
};

static Fp powers[2047];
static double keys[CONTEXT][KEY_WIDTH], values[CONTEXT][KEY_WIDTH];
static unsigned input_ids[CONTEXT];

static uint64_t binary(double x)
{
    uint64_t bits;
    memcpy(&bits, &x, sizeof bits);
    return bits;
}

static void tensor(const GGUF *base, const char *name, const double *value_)
{
    size_t i, j;
    for (i = 0; i < base->ntensor; ++i) {
        const Tensor *t = &base->tensor[i];
        if (!is(name, t->name)) continue;
        for (j = 0; j < t->size / 4; ++j) {
            uint32_t u = little32(base->data.data + t->offset + 4*j);
            float v;
            memcpy(&v, &u, sizeof v);
            require_number(binary(value_[j]), binary((double)v));
        }
        return;
    }
    unknown("missing public forward tensor");
}

void record_base(const GGUF *base, const Predictor *p)
{
    unsigned i;
    char hex[HASH_HEX+1];
    recording->model = digest_bytes(base->file);
    event_hash(EV_MODEL, recording->model);
    event_hash(EV_TOKENIZER, base->tokenizer);
    hash_text(recording->model, hex);
    recording->fixture = 0;
    for (i = 0; i < sizeof fixture_hashes / sizeof *fixture_hashes; ++i)
        if (is(hex, fixture_hashes[i])) recording->fixture = 1;
    if (recording->given == 2) {
        recording->fixture = 0; /* No forward judgment for stock. */
        return;
    }
    if (recording->given == recording->fixture)
        problem("PROOF_MODEL", "expected the declared fixture or observation profile");
    if (!recording->fixture) return;
    tensor(base, "token_embd.weight", p->embedding);
    tensor(base, "output_norm.weight", p->final_norm);
    tensor(base, "output.weight", p->output);
    tensor(base, "blk.0.attn_norm.weight", p->attention_norm);
    tensor(base, "blk.0.attn_q.weight", p->q);
    tensor(base, "blk.0.attn_k.weight", p->k);
    tensor(base, "blk.0.attn_v.weight", p->v);
    tensor(base, "blk.0.attn_output.weight", p->wo);
    tensor(base, "blk.0.ffn_norm.weight", p->ffn_norm);
    tensor(base, "blk.0.ffn_gate.weight", p->gate);
    tensor(base, "blk.0.ffn_up.weight", p->up);
    tensor(base, "blk.0.ffn_down.weight", p->down);
    powers[1] = fp_pow(2, FP_P-1-1074);
    powers[0] = powers[1];
    for (i = 2; i < 2047; ++i) powers[i] = fp_add(powers[i-1], powers[i-1]);
}

/* Field image of the exact dyadic. Raw bit comparisons remain mandatory,
   including signed zero. This map is not used as a floating-point codec. */
static Fp dyadic(double x)
{
    uint64_t bits = binary(x);
    uint64_t significand = bits & UINT64_C(0xfffffffffffff);
    unsigned e = (unsigned)((bits >> 52) & 2047u);
    Fp result;
    if (e == 2047) unknown("nonfinite forward witness");
    if (e) significand += (uint64_t)1 << 52;
    result = fp_mul((Fp)(significand % FP_P), powers[e]);
    return bits >> 63 ? fp_sub(0, result) : result;
}

/* Keep the exact rounding residual on the right. The supported fixtures
   stay far from underflow. Refuse instead of losing a low product bit. */
static void product_gate(double a, double b, double rounded)
{
    double err;
    if (a == 0 || b == 0) {
        if (rounded != 0) unknown("zero forward product");
        return;
    }
    if (fabs(a) < 0x1p-400 || fabs(b) < 0x1p-400 ||
        fabs(a) > 0x1p400 || fabs(b) > 0x1p400)
        unknown("forward witness exponent bound");
    err = fma(a, b, -rounded);
    equation(&recording->gates, dyadic(a), dyadic(b), fp_add(dyadic(rounded), dyadic(err)));
}

static double product64(double a, double b)
{
    volatile double z = a * b;
    product_gate(a, b, z);
    return z;
}

static double divide64(double x, double d)
{
    volatile double z = x / d;
    if (x != 0 && z == 0) unknown("forward quotient underflow");
    product_gate(z, d, x);
    return z;
}

static double sum64(double a, double b)
{
    volatile double v = a + b;
    if (a != 0 && b != 0) {
        double r = v - a;
        double err = (a - (v - r)) + (b - r);
        equation(&recording->gates, fp_add(dyadic(a), dyadic(b)), 1,
                 fp_add(dyadic(v), dyadic(err)));
    }
    return v;
}

static void agrees(double actual, double witness)
{
    if (binary(actual) != binary(witness)) unknown("forward witness disagrees with C");
    if (actual != 0) require_number(binary(actual), binary(witness));
}

static double dot64(const double *a, const double *b, unsigned count)
{
    unsigned i;
    double z = 0;
    for (i = 0; i < count; ++i) {
        if (a[i] != 0 && b[i] != 0) z = sum64(z, product64(a[i], b[i]));
    }
    return z;
}

static void norm64(const double *x, const double *weight, double eps, const double *out)
{
    double ss = dot64(x, x, KEY_WIDTH);
    double d = sqrt(sum64(divide64(ss, KEY_WIDTH), eps));
    unsigned i;
    if (!(d > 0)) unknown("forward norm divisor");
    for (i = 0; i < KEY_WIDTH; ++i)
        agrees(out[i], product64(divide64(x[i], d), weight[i]));
}

static void rotate_pair(double *out, double a, double b, unsigned pos, unsigned lane)
{
    static const unsigned divs[4] = {1, 10, 100, 1000};
    double angle = divide64(pos, divs[lane/2]);
    double s = sin(angle), c = cos(angle);
    double ac = product64(a, c), bs = product64(b, s);
    double as = product64(a, s), bc = product64(b, c);
    out[0] = sum64(ac, -bs);
    out[1] = sum64(as, bc);
}

static void head64(const Predictor *p, unsigned pos, unsigned start)
{
    double query[HEAD_WIDTH], score[CONTEXT];
    const Forecast *f = &p->last;
    const double *input = f->normalized;
    unsigned i, j;
    double top = -DBL_MAX, sum = 0;
    for (j = 0; j < HEAD_WIDTH; j += 2) {
        unsigned at = (start + j) * KEY_WIDTH;
        double qa = dot64(p->q+at, input, KEY_WIDTH);
        double qb = dot64(p->q+at+KEY_WIDTH, input, KEY_WIDTH);
        double ka = dot64(p->k+at, input, KEY_WIDTH);
        double kb = dot64(p->k+at+KEY_WIDTH, input, KEY_WIDTH);
        rotate_pair(query+j, qa, qb, pos, j);
        rotate_pair(keys[pos]+start+j, ka, kb, pos, j);
    }
    for (j = 0; j < HEAD_WIDTH; ++j) {
        unsigned col = start + j;
        values[pos][col] = dot64(p->v + col * KEY_WIDTH, input, KEY_WIDTH);
        agrees(p->values[pos][col], values[pos][col]);
        agrees(p->keys[pos][col], keys[pos][col]);
        agrees(f->query[col], query[j]);
    }
    for (i = 0; i <= pos; ++i) {
        double dot = dot64(query, keys[i]+start, HEAD_WIDTH);
        score[i] = divide64(dot, sqrt(8.0));
        if (score[i] > top) top = score[i];
    }
    for (i = 0; i <= pos; ++i) {
        score[i] = exp(sum64(score[i], -top));
        sum = sum64(sum, score[i]);
    }
    for (i = 0; i <= pos; ++i) {
        score[i] = divide64(score[i], sum);
        agrees(f->attention[start / HEAD_WIDTH][i], score[i]);
    }
    for (j = start; j < start + HEAD_WIDTH; ++j) {
        double v = 0;
        for (i = 0; i <= pos; ++i) {
            if (values[i][j] != 0) v = sum64(v, product64(score[i], values[i][j]));
        }
        agrees(f->context[j], v);
    }
}

void record_layer(const Predictor *p, unsigned id, unsigned pos)
{
    const Forecast *f = &p->last;
    unsigned i;
    ++recording->forward;
    input_ids[pos] = id;
    event_word(EV_POSITION, pos);
    event_word(EV_LABEL, id);
    require_number(p->next, pos+1);
    require_number(f->token, id);
    require_number(f->position, pos);
    for (i = 0; i < KEY_WIDTH; ++i)
        agrees(f->embedding[i], p->embedding[KEY_WIDTH*id+i]);
    norm64(f->embedding, p->attention_norm, p->epsilon, f->normalized);
    for (i = 0; i < KEY_WIDTH; i += HEAD_WIDTH) head64(p, pos, i);
    for (i = 0; i < KEY_WIDTH; ++i) {
        double v = dot64(p->wo + KEY_WIDTH*i, f->context, KEY_WIDTH);
        agrees(f->mixed[i], sum64(f->embedding[i], v));
    }
    norm64(f->mixed, p->ffn_norm, p->epsilon, f->input);
    for (i = 0; i < FFN; ++i) {
        double g = dot64(p->gate + KEY_WIDTH*i, f->input, KEY_WIDTH);
        double u = dot64(p->up + KEY_WIDTH*i, f->input, KEY_WIDTH);
        double z = exp(-fabs(g));
        double n = g >= 0 ? g : product64(g, z);
        double den = sum64(1, z);
        double silu = divide64(n, den);
        agrees(f->gate[i], g);
        agrees(f->up[i], u);
        agrees(f->activated[i], product64(silu, u));
    }
    for (i = 0; i < KEY_WIDTH; ++i) {
        double down = dot64(p->down + FFN*i, f->activated, FFN);
        agrees(f->residual[i], sum64(f->mixed[i], down));
    }
}

static uint32_t nearest(double magnitude)
{
    double whole = floor(magnitude);
    Fp above = (Fp)(magnitude - whole >= 0.5);
    uint32_t result;
    if (!(whole >= 0 && whole <= MASS_UNIT)) unknown("rounding witness range");
    result = (uint32_t)whole + above;
    equation(&recording->gates, above, above, above);
    equation(&recording->gates, (Fp)whole, 1, result - above);
    return result;
}

void record_forecast(const Predictor *p)
{
    const Forecast *f = &p->last;
    unsigned i;
    double top = -DBL_MAX;
    uint64_t total = 0, norm = 0;
    ++recording->forecast;
    event_hash(EV_OBSERVATION, observation(f));
    if (!recording->fixture) return;
    for (i = 0; i <= f->position; ++i) event_word(EV_PROMPT, input_ids[i]);
    norm64(f->residual, p->final_norm, p->epsilon, f->hidden);
    for (i = 0; i < KEY_WIDTH; ++i) {
        double scaled = product64(fabs(f->hidden[i]), KEY_SCALE);
        unsigned v = nearest(scaled);
        int32_t key;
        if (v > KEY_LIMIT) unknown("execution key bound");
        key = f->hidden[i] < 0 ? -(int32_t)v : (int32_t)v;
        require_number((uint32_t)key, (uint32_t)f->key.part[i]);
        equation(&recording->gates, v, v, v*v);
        norm += v*v;
    }
    require_number(norm, f->key.norm);
    for (i = 0; i < GG_TOKEN_COUNT; ++i) {
        double logit = dot64(p->output + KEY_WIDTH*i, f->hidden, KEY_WIDTH);
        agrees(f->logits[i], logit);
        if (i >= EOS_ID && logit > top) top = logit;
    }
    for (i = EOS_ID; i < GG_TOKEN_COUNT; ++i) {
        double z = exp(sum64(f->logits[i], -top));
        uint32_t units = nearest(product64(MASS_UNIT, z));
        require_number(units, f->mass[i]);
        total += units;
    }
    require_number(total, f->total);
}
