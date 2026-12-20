#include "native.h"
#include <stdio.h>

static void usage(void)
{
    problem("USAGE", "expected check BASE [DIGEST], native|sidecar [BASE] PACK RECEIPT OP "
            "or ollama|stock DIR RECEIPT OP [ARGS]");
}

static int inspect_args(const char *op, int args)
{
    if (is(op, "list")) return args == 0;
    if (is(op, "facts") || is(op, "value")) return args == 1;
    return is(op, "eval") && args > 0;
}

static void inspect_world(Index *index, const char *op, int args, char **values)
{
    if (is(op, "list")) show_index(index);
    else if (is(op, "facts")) show_facts(index, values[0]);
    else if (is(op, "value")) show_instance(index, values[0]);
    else evaluate(values[0], args - 1, values + 1);
}

void consume_target(int argc, char **argv)
{
    const GGUF *base = NULL;
    const char *op;
    Hash receipt;
    Target *t;
    int at, args, draw, audit, inspect, proxy, ollama, stock, sidecar;
    if (argc == 1 && is(argv[0], "protocol")) {
        puts(PROXY_PROTOCOL ".runtime");
        return;
    }
    if ((argc == 2 || argc == 3) && is(argv[0], "check")) {
        if (argc == 3 && !hash_read(argv[2], &receipt))
            problem("TARGET_RECEIPT", "expected 128 lowercase hex digits");
        base = read_gguf(argv[1], BASE_ONLY);
        load_base(base, predictor(base), argc == 3 ? receipt : digest_bytes(base->file));
        puts("ok");
        return;
    }
    if (argc < 4) usage();
    ollama = is(argv[0], "ollama");
    stock = is(argv[0], "stock");
    sidecar = is(argv[0], "sidecar");
    if (!ollama && !stock && !sidecar && !is(argv[0], "native")) usage();
    at = sidecar ? 2 : 1;
    if (argc < at + 3) usage();
    op = argv[at+2];
    args = argc - at - 3;
    draw = is(op, "sample") || is(op, "replay");
    audit = is(op, "audit") || is(op, "replay");
    inspect = inspect_args(op, args);
    proxy = ollama && (is(op, "http") || is(op, "unix") || is(op, "verify-reply"));
    if (proxy) {
        if (args != (is(op, "http") ? 1 : 2)) usage();
    } else if (stock) {
        if (!inspect && !(is(op, "coverage") && !args) && !(is(op, "accept") && args == 1))
            usage();
    } else if (!inspect) {
        if (draw ? args != 1 : args || !(is(op, "step") || is(op, "audit") || is(op, "rows")))
            usage();
    }
    if (!hash_read(argv[at+1], &receipt))
        problem("TARGET_RECEIPT", "expected 128 lowercase hex digits");
    if (proxy) {
        proxy_request(argv[1], receipt, op, argv + 4);
        return;
    }
    prepare_fills();
    if (ollama || stock) {
        Directory dir = checked_directory(argv[1], stock ? STOCK_EXPORT : OLLAMA_BUNDLE, receipt);
        if (stock) {
            Stock *s = open_stock(NULL, &dir);
            if (inspect) inspect_world(s->index, op, args, argv + 4);
            else if (is(op, "accept")) stock_accept(s, argv[4]);
            else coverage(s, dir.member[0]);
            return;
        }
        t = open_ollama(NULL, &dir, audit);
    } else {
        if (sidecar) base = read_gguf(argv[1], BASE_ONLY);
        t = open_target(sidecar ? WITH_SIDECAR : WITH_NATIVE, base, argv[at], receipt, audit);
    }
    load_base(t->base, t->predict, t->index->base);
    if (inspect) inspect_world(t->index, op, args, argv + at + 3);
    else if (draw) sample_target(t, argv[at+3], audit);
    else if (is(op, "rows")) show_rows(t->memory);
    else show_oracle(t->result);
}
