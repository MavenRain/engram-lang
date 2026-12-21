#include "evidence.h"
#include <string.h>

Evidence *recording;

void event_data(unsigned tag, Slice data)
{
    qualified(&recording->gates, tag, data);
}

void event_word(unsigned tag, unsigned value)
{
    unsigned char raw[4];
    Buffer b = {raw, 0, sizeof raw};
    append32(&b, value);
    event_data(tag, (Slice){raw, sizeof raw});
}

void event_hash(unsigned tag, Hash h)
{
    event_data(tag, (Slice){h.bytes, HASH_BYTES});
}

void event_text(unsigned tag, const char *text)
{
    event_data(tag, (Slice){(const unsigned char *)text, strlen(text)});
}

void require_number(uint64_t actual, uint64_t expected)
{
    do {
        equation(&recording->gates, (Fp)(actual & 0xffffffu), 1, (Fp)(expected & 0xffffffu));
        actual >>= 24;
        expected >>= 24;
    } while (actual || expected);
}

/* An injective decomposition. A whole u32 does not fit in the field. */
void require_bytes(Slice actual, Slice expected)
{
    size_t i;
    if (actual.size != expected.size) problem("PROOF_INPUT", "byte lengths differ");
    require_number(actual.size, expected.size);
    for (i = 0; i < actual.size; i += 3) {
        Fp a = 0, b = 0;
        unsigned j;
        for (j = 0; j < 3 && i+j < actual.size; ++j) {
            a += (Fp)actual.data[i+j] << (8*j);
            b += (Fp)expected.data[i+j] << (8*j);
        }
        equation(&recording->gates, a, 1, b);
    }
}

static void key_equations(Hash actual, Hash expected)
{
    require_bytes((Slice){actual.bytes, HASH_BYTES}, (Slice){expected.bytes, HASH_BYTES});
}

/* Visit the frozen DAG before another project can replace world.
   Object slots pin content. Live slots also pin the binding identity. */
void record_index(const Index *index)
{
    unsigned i;
    int j, k;
    Sha3 roots = {{0}, 0};
    event_hash(index->stored ? EV_STORED_WORLD : EV_INPUT_FILE, index->source);
    event_hash(EV_PROGRAM, index->program);
    event_hash(EV_REVISION, index->revision);
    event_data(EV_DECLARATIONS, index->declarations);
    event_data(EV_SYMBOLS, index->symbols);
    event_data(EV_SCOPES, index->scopes);
    key_equations(index->base, recording->model);
    if (!index->stored) {
        Slice file = {(const unsigned char *)index->text, strlen(index->text)};
        key_equations(index->source, digest_bytes(file));
    }
    for (i = 0; i < index->count; ++i) {
        Object *o = index->objects[i];
        event_text(EV_SCHEME, o->form.sig);
        event_text(EV_EXPRESSION, o->form.body);
        event_text(EV_OBJECT_KIND, declaration_kind(&o->def));
        require_number(o->ordinal, i+1);
        if (o->form.ntype < 0 || o->form.ntype > o->form.nref)
            unknown("bad execution slot counts");
        event_word(EV_SIGNATURE, (unsigned)o->form.ntype);
        event_word(EV_BOUND, (unsigned)o->form.nref);
        for (j = 0; j < o->form.nref; ++j) {
            const Object *child = o->children[j];
            if (!child->ordinal || child->ordinal > i) unknown("unordered execution dependency");
            key_equations(o->dep[j], index->objects[child->ordinal-1]->key);
        }
        key_equations(o->key, identify(&o->form, o->dep));
        ++recording->definitions;
    }
    hash_word(&roots, (unsigned)world.count);
    for (k = 0; k < world.count; ++k) {
        const Symbol *s = &world.symbols[k];
        const Object *o = s->value;
        event_text(EV_BINDING_NAME, s->name.text);
        event_word(EV_LABEL, (unsigned)s->id);
        event_word(EV_LABEL, (unsigned)s->pinned);
        sha3_append(&roots, o->key.bytes, HASH_BYTES);
        if (!s->pinned) {
            for (j = 0; j < o->form.nref; ++j) {
                const Symbol *target = s->link[j];
                event_word(EV_LABEL, (unsigned)target->id);
                key_equations(o->dep[j], target->value->key);
            }
        }
    }
    key_equations(index->program, sha3_finish(&roots));
}

/* Called only after the kernel has closed a definition. Failed attempts
   still have their candidate bytes and diagnostic recorded by refusal. */
void record_definition(const Definition *d)
{
    unsigned code = (unsigned)d->code;
    const Box *v = d->checked;
    if (!v || v->width < 1 || !v->p[0].type) unknown("missing checked type");
    event_text(EV_CHECKED, d->name->text);
    event_word(EV_SIGNATURE, (unsigned)d->type->form);
    event_word(EV_EXPRESSION, (unsigned)d->body->form);
    event_word(EV_BOUND, (unsigned)v->width);
    equation(&recording->gates, code, code, code);
    if (!code) {
        if (!d->signature || !d->signature->p[0].type) unknown("missing signature");
        require_number((unsigned)v->p[0].type->kind,
                       (unsigned)d->signature->p[0].type->kind);
    }
    ++recording->checks;
}

/* Match the second check of the canonical declarations to the source
   graph. Live callers must select the same binding even for equal keys.
   Pinned imports have only immutable content slots. */
void record_restored(const Index *index)
{
    unsigned i;
    int k;
    for (i = 0; i < index->count; ++i) {
        const Object *a = index->objects[i], *b = index->restored[i];
        int j;
        require_number(a->ordinal, b->ordinal);
        key_equations(a->key, b->key);
        require_number((unsigned)a->form.ntype, (unsigned)b->form.ntype);
        require_number((unsigned)a->form.nref, (unsigned)b->form.nref);
        require_number((unsigned)a->def.code, (unsigned)b->def.code);
        require_number((unsigned)a->def.checked->p[0].type->kind,
                       (unsigned)b->def.checked->p[0].type->kind);
        event_data(EV_INSTANCE, index->instances[i]);
        if (a->form.nref != b->form.nref) unknown("restored slot count");
        for (j = 0; j < a->form.nref; ++j) {
            require_number(a->children[j]->ordinal, b->children[j]->ordinal);
            key_equations(a->dep[j], b->dep[j]);
        }
    }
    for (k = 0; k < world.count; ++k) {
        const Symbol *s = &world.symbols[k];
        const FrozenBinding *b = &index->bindings[k];
        unsigned j, links = s->pinned ? 0 : (unsigned)s->value->form.nref;
        unsigned locations = s->pinned ? 0 : (unsigned)s->value->form.nloc;
        require_number(s->value->ordinal, b->value->ordinal);
        require_number((unsigned)s->pinned, b->pinned);
        require_number(index->units[k], b->unit);
        require_number(scope_limit(index, s), b->limit);
        require_number(b->positions.size, 8u * locations);
        require_number(b->links.size, 4u * links);
        if (b->links.size != 4u * links) unknown("restored link count");
        for (j = 0; j < links; ++j) {
            unsigned target = little32(b->links.data + 4*j);
            require_number((unsigned)s->link[j]->id, target);
            if (!target || target > b->limit) unknown("caller outside scope");
            key_equations(b->value->dep[j], index->bindings[target-1].value->key);
        }
        event_data(EV_LOCAL_USES, b->events);
    }
    ++recording->restored;
}

void record_memory(const Memory *m)
{
    unsigned i, j, slot = 0, row = 0;
    event_text(EV_MEMORY_ID, m->project);
    event_hash(EV_REVISION, m->revision);
    event_hash(EV_POLICY, m->space);
    event_data(EV_SITES, m->goal_bytes);
    event_data(EV_OCCURRENCES, m->row_bytes);
    event_data(EV_SCAN_TABLE, m->scan_bytes);
    event_data(EV_VECTOR_DATA, m->vectors);
    for (i = 0; i < m->goal_count; ++i) {
        const Goal *g = &m->goals[i];
        event_text(EV_PROMPT, g->header);
        require_number(g->first, row);
        require_number(g->count, strlen(g->body) + 1);
        for (j = 0; j < g->count; ++j) {
            const Occurrence *v;
            unsigned axis;
            if (row >= m->count) unknown("incomplete trace rows");
            v = &m->rows[row];
            require_number(v->goal->owner, g->owner);
            require_number(v->prefix, j);
            require_number(v->label.end, j + 1 == g->count);
            event_word(EV_LABEL, v->label.token);
            event_hash(EV_OBSERVATION, v->forecast);
            if (v->key.norm) {
                if (slot >= m->present || (size_t)(slot+1) * 4 * KEY_WIDTH > m->vectors.size)
                    unknown("missing trace key");
                require_number(m->scan[slot], row);
                for (axis = 0; axis < KEY_WIDTH; ++axis) {
                    size_t at = ((size_t)slot * KEY_WIDTH + axis) * 4;
                    require_number((uint32_t)v->key.part[axis], little32(m->vectors.data + at));
                }
                ++slot;
                require_number(v->slot, slot);
            } else require_number(v->slot, 0);
            ++row;
        }
    }
    require_number(m->count, row);
    require_number(m->present, slot);
    require_number(m->vectors.size, (size_t)slot * KEY_WIDTH * 4);
}
