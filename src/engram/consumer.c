#include "native.h"
#include <stdio.h>

static void usage(void)
{
    problem("USAGE", "expected check BASE [DIGEST] or native|sidecar [BASE] PACK RECEIPT "
            "step|audit|sample|replay|rows|list|facts|value|eval [ARGS]");
}

void consume_target(int argc, char **argv)
{
    PackageKind kind;
    const GGUF *base = NULL;
    const char *op;
    Hash receipt;
    Target *t;
    int at, args, draw, select, eval;
    if ((argc == 2 || argc == 3) && is(argv[0], "check")) {
        if (argc == 3 && !hash_read(argv[2], &receipt))
            problem("TARGET_RECEIPT", "expected 128 lowercase hex digits");
        base = read_gguf(argv[1], BASE_ONLY);
        load_base(base, predictor(base), argc == 3 ? receipt : digest_bytes(base->file));
        puts("ok");
        return;
    }
    if (argc < 4 || (!is(argv[0], "native") && !is(argv[0], "sidecar"))) usage();
    kind = is(argv[0], "sidecar") ? WITH_SIDECAR : WITH_NATIVE;
    at = kind == WITH_NATIVE ? 1 : 2;
    if (argc < at + 3) usage();
    op = argv[at+2];
    args = argc - at - 3;
    draw = is(op, "sample") || is(op, "replay");
    select = is(op, "facts") || is(op, "value");
    eval = is(op, "eval");
    if (draw || select) {
        if (args != 1) usage();
    } else if (eval) {
        if (!args) usage();
    } else if (args || !(is(op, "step") || is(op, "audit") ||
                         is(op, "rows") || is(op, "list"))) usage();
    if (!hash_read(argv[at+1], &receipt))
        problem("TARGET_RECEIPT", "expected 128 lowercase hex digits");
    prepare_fills();
    if (kind == WITH_SIDECAR) base = read_gguf(argv[1], BASE_ONLY);
    t = open_target(kind, base, argv[at], receipt, is(op, "audit") || is(op, "replay"));
    load_base(t->base, t->predict, t->index->base);
    if (draw) sample_target(t, argv[at+3], is(op, "replay"));
    else if (is(op, "list")) show_index(t->index);
    else if (is(op, "facts")) show_facts(t->index, argv[at+3]);
    else if (is(op, "value")) show_instance(t->index, argv[at+3]);
    else if (is(op, "rows")) show_rows(t->memory);
    else if (eval) evaluate(argv[at+3], args - 1, argv + at + 4);
    else show_oracle(t->result);
}
