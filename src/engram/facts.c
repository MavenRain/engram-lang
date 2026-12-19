#include "index.h"
#include <stdio.h>

/* Query only restored declarations and views of the checked package. */
static int binding_named(const char *name)
{
    int i;
    def_name = name;
    for (i = 0; i < def_count; ++i)
        if (is(defs[i].name->text, name)) return i;
    problem("ENTRY", "no definition with this name");
    return 0;
}

void show_index(const Index *index)
{
    int i, j;
    for (i = 0; i < def_count; ++i) {
        const FrozenBinding *b = &index->bindings[i];
        const Object *o = b->value;
        Reader links = {b->links, 0, "INDEX_SLOT"};
        char key[HASH_HEX + 1];
        hash_text(o->key, key);
        printf("%d\t%s\t%u\t%s\t%s\t%s\t%d\t", i + 1, defs[i].name->text,
               o->ordinal, key, declaration_kind(&defs[i]), o->form.sig, o->form.ntype);
        if (b->pinned) putchar('*');
        else for (j = 0; j < o->form.nref; ++j)
            printf("%s%u", j ? "," : "", (unsigned)read32(&links));
        putchar('\n');
    }
}

static void show_locals(const FrozenBinding *b)
{
    Reader events = {b->events, 0, "INDEX_SCOPE"};
    Reader positions = {b->positions, 0, "INDEX_SYMBOL"};
    unsigned i, count = read32(&events);
    for (i = 0; i < count; ++i) {
        unsigned tag = read32(&events);
        unsigned at = read32(&events);
        unsigned parent = read32(&events);
        unsigned n = read32(&events);
        Slice name = take(&events, n);
        unsigned line = 0, column = 0;
        if (!b->pinned) {
            /* The validated location ID is one-based and strictly increasing. */
            size_t offset = ((size_t)at - 1) * 8;
            (void)take(&positions, offset - positions.pos);
            line = read32(&positions);
            column = read32(&positions);
        }
        printf("local\t%u\t%u\t%u\t%u\t%u\t%.*s\n", tag, at, parent, line, column,
               n ? (int)n : 1, n ? (const char *)name.data : "-");
    }
}

void show_facts(const Index *index, const char *name)
{
    int i = binding_named(name), j;
    const FrozenBinding *b = &index->bindings[i];
    const Object *o = b->value;
    const Token *t = defs[i].name;
    Reader links = {b->links, 0, "INDEX_SLOT"};
    char key[HASH_HEX + 1];
    hash_text(o->key, key);
    printf("binding\t%d\t%s\t%u\t%s\t%u\t%u\t%u\t%u\n", i + 1, t->text,
           o->ordinal, b->pinned ? "pin" : "live", b->unit, t->line, t->column, b->limit);
    printf("checked\t%s\t%s\ntype\t%s\nbody\t%s\n",
           declaration_kind(&defs[i]), key, o->form.sig, o->form.body);
    for (j = 0; j < o->form.nref; ++j) {
        unsigned target = b->pinned ? 0 : read32(&links);
        hash_text(o->dep[j], key);
        printf("slot\t%d\t%s\t%u\t%u\t%s\n", j, j < o->form.ntype ? "type" : "body",
               o->children[j]->ordinal, target, key);
    }
    show_locals(b);
}

void show_instance(const Index *index, const char *name)
{
    const Object *o = index->bindings[binding_named(name)].value;
    Slice bytes = index->instances[o->ordinal - 1];
    size_t i;
    if (!bytes.size) problem("NO_INSTANCE", "no closed first-order instance");
    for (i = 0; i < bytes.size; ++i) printf("%02x", (unsigned)bytes.data[i]);
    putchar('\n');
}
