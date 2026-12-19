#include "store.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

Workspace world;

/* No successful row escapes before the entire query has finished. */
static char result[4 * SOURCE_BYTES];
static size_t used;

void answer(const char *fmt, ...)
{
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(result + used, sizeof result - used, fmt, ap);
    va_end(ap);
    if (n < 0) problem("IO", "cannot format result");
    if ((size_t)n >= sizeof result - used) unknown("query result limit reached");
    used += (size_t)n;
}

static void explain(void)
{
    int i, n = 0, site = -1;
    Symbol *s;
    Symbol *active = world.at;
    int detail = active && active->value && active->link && !active->pinned &&
                 world.obligation == active->value->form.sig;
    fprintf(stderr, "obligation: %s\n", world.obligation ?
            world.obligation : "check database request");
    if (detail && active->value->form.nref) {
        fputs("references:", stderr);
        for (i = 0; i < active->value->form.nref; ++i) {
            const char *label_name = active->link[i] ? active->link[i]->name.text :
                                     active->value->form.use[i]->at->text;
            if (active->value->form.use[i]->at == location) site = i;
            fprintf(stderr, " r%d=%s", i, label_name);
        }
        fputc('\n', stderr);
    }
    fputs("chain: ", stderr);
    for (i = 0; i < world.depth; ++i) {
        if (n++) fputs(" -> ", stderr);
        fputs(world.chain[i], stderr);
    }
    for (s = active; s && n < 2 * MAX_DEFS;) {
        if (n++) fputs(" -> ", stderr);
        fputs(s->name.text, stderr);
        /* An operand diagnostic identifies the exact edge. A failure
           at a proof or operator can instead follow the edit chain. */
        if (s == active && site >= 0) {
            s = s->link[site];
            if (!s) fprintf(stderr, " -> %s", location->text);
        } else if (s->cause) s = s->cause;
        else if (detail && s == active && s->value->form.nref == 1) s = s->link[0];
        else break;
    }
    if (!n) fputs(def_name ? def_name : "-", stderr);
    fputc('\n', stderr);
}

static void usage(void)
{
    problem("USAGE", "expected --db DB [--stats] add FILE, rename OLD NEW, "
            "import SOURCE HASH NAME [FILE], check, eval NAME [ARGS...] or query FORM [ARG]");
}

void begin_world(const char *path, int writing, int create)
{
    sha3_test();
    if (atexit(abandon_stores)) problem("DB_IO", "cannot install transaction cleanup");
    diagnostic_context = explain;
    open_store(&world.local, path, writing, create);
}

void store_command(const char *path, int argc, char **argv)
{
    const char *verb;
    Symbol *entry = NULL;
    int add, rename_op, importing, writing, stats;
    stats = is(argv[0], "--stats");
    if (stats) {
        --argc;
        ++argv;
    }
    if (!argc) usage();
    verb = argv[0];
    add = is(verb, "add") && argc == 2;
    rename_op = is(verb, "rename") && argc == 3;
    importing = is(verb, "import") && (argc == 4 || argc == 5);
    writing = add || rename_op || importing;
    if (!writing && (stats || !((is(verb, "check") && argc == 1) ||
        (is(verb, "eval") && argc >= 2) ||
        (is(verb, "query") && (argc == 2 || argc == 3))))) usage();

    begin_world(path, writing, add || importing);
    if (rename_op) {
        rename_binding(argv[1], argv[2]);
    } else {
        read_world();
        if (add) {
            edit_world(argv[1], NULL);
        } else if (importing) {
            import_object(argv[1], argv[2], argv[3]);
            edit_world(argc == 5 ? argv[4] : NULL, argv[3]);
        } else if (is(verb, "query")) {
            query(argv[1], argc == 3 ? argv[2] : NULL);
        } else if (is(verb, "eval")) {
            entry = lookup_name(argv[1]);
        }
    }
    if (stats) {
        answer("ok restored=%d imported=%d checked=%d signature_reuse=%d "
               "reused=%d affected=%d inserted=%d events=%d writes=%d",
               world.local.count, world.source.count, world.checked, world.signatures,
               world.reused, world.affected, world.inserted, world.events,
               sqlite3_total_changes(world.local.db));
        if (rename_op) answer(" bindings=%d", world.count);
        answer("\n");
    } else if (writing || is(verb, "check")) {
        answer("ok\n");
    }
    close_store(&world.local);
    diagnostic_context = NULL;
    if (is(verb, "eval")) {
        if (entry) {
            file_name = entry->file;
            defs[0] = entry->value->def;
            defs[0].name = &entry->name;
            def_count = 1;
        }
        evaluate(argv[1], argc - 2, argv + 2);
    } else if (used && fwrite(result, 1, used, stdout) != used) {
        problem("IO", "cannot write database result");
    }
}
