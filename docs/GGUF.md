# GGUF and the semantic index

S5, 2026-12-18. This is the index stage of [SPEC](../SPEC.md)
sections 7 and 8. Its input is a base and one frozen program.
For the optional S6 fields and the frozen C pass, see [memory](MEMORY.md).
For the S7 request and replay commitments, see [decoding](DECODE.md).
The index-only commands here keep their S5 layouts.
[Execution proofs](PROOFS.md) check the tables and emitted members.
Keep the proof in a separate file. No GGUF field changes.

## Commands

```
build/engram gguf check BASE
build/engram gguf write BASE FILE NEW
build/engram gguf verify BASE FILE PACK
build/engram gguf list BASE FILE PACK
build/engram gguf facts BASE FILE PACK NAME
build/engram gguf value BASE FILE PACK NAME
build/engram gguf eval BASE FILE PACK NAME [ARGS...]
```

For commands that take FILE, put `--db DB` before `gguf` and omit
FILE to use a stored world.
Use a fresh path for NEW. Check, write and verify print `ok`.
List shows bindings in predictor order. Value prints the instance
field as lowercase hex. An absent instance gives `NO_INSTANCE`.
Eval runs the [guest evaluator](KERNEL.md) on restored declarations.
Every consumer requires both the expected base and the checked world.

List has eight tab-separated fields. They give binding ID, name,
object ID, full key in hex, kind, canonical signature, type slot
count and live binding IDs in slot order. The last field is empty
for a live binding with no uses. A pin gives `*`. Only the type slots
appear in the signature. Body slots follow.

Facts gives these tab-separated rows for one restored binding.
See [an example](../test/gguf/evidence.facts).

| Row | Remaining fields |
|---|---|
| binding | ID, name, object ID, live or pin, file, line, column, scope limit |
| checked | Kernel kind and 128 hex digits of the definition key |
| type | Canonical signature |
| body | Canonical evidence or computation |
| slot | Number, type or body, dependency object ID, target binding ID or zero for a pin, full key |
| local | Event tag, location ID, parent or resolved binder ID, line, column, name or `-` on a use |

Give all slots before local events. Positions in a live source start
at one. Local events of a pin have zero line and column. The same
content can have different display names, positions and live links.
A slot names an object even when there is no live binding for it.

A guest refusal gives exit 1. A bad request, invalid file, mismatch
or I/O failure gives exit 2. An exhausted check gives exit 3 and
`INCONCLUSIVE`. Require the expected output and empty stderr for
success. A cutoff, signal or timeout gives no judgment.

## F. File and model

Use the [GGUF header at the probe revision](https://github.com/ggml-org/llama.cpp/blob/171527522/ggml/include/gguf.h)
and the [generated fixture](../probe/fixture.c). S5 accepts a subset.
Use little endian. U8, U32 and U64 occupy 1, 4 and 8 bytes. A string
is a U64 byte count and that many UTF-8 bytes. Reject embedded NUL,
surrogates, overlong forms, incomplete sequences and non-scalars.

1. Require ASCII GGUF, U32 version 3, U64 tensor count and U64
   metadata count. Counts are nonnegative in the signed reader too.
2. Each entry gives a unique string key, U32 tag and payload.
   Tags 0 through 8 are U8, I8, U16, I16, U32, I32, F32, Bool
   and string. Bool is one byte 0 or 1. Tag 9 has a scalar U32 tag,
   U64 element count and packed elements. Tags 10 to 12 are U64,
   I64 and F64. No nested arrays. Require finite floats.
3. Each tensor gives a unique string name, U32 rank, one U64 extent
   per axis, U32 type and U64 offset from the start of tensor data.
   Rank is 1 through 4. Dimensions are positive. Only ggml F32 (0)
   is supported. A block has one element and four bytes. Reject
   compressed types before computing a stride.
4. Align the directory end and each tensor end up to A. Require
   zero padding. A is 32 unless `general.alignment` is present.
   Accept U32 powers of two from 8 through 128. Require packed
   offsets in directory order, complete data and exact EOF.
   Reject overlap, gaps and nonfinite weights.

Require these 18 keys. Join the prefix to each suffix with a dot.

| Prefix | Suffix | Type and value in order |
|---|---|---|
| general | architecture, name | string `llama`, nonempty string |
| general | file_type | U32 0 |
| llama | context_length, embedding_length, block_count, feed_forward_length | U32 256, 32, 1, 64 |
| llama.attention | head_count, head_count_kv | U32 4, 4 |
| llama.rope | dimension_count | U32 8 |
| llama.attention | layer_norm_rms_epsilon | F32 bits 0x3727c5ac |
| tokenizer.ggml | model | string `llama` |
| tokenizer.ggml | tokens, scores, token_type | arrays of string, F32, I32 |
| tokenizer.ggml | unknown_token_id, bos_token_id, eos_token_id | U32 0, 1, 2 |

Allow optional alignment, string `general.description` and inert
`user.*` metadata. Reserve `engram` and every `engram.*` key and
tensor name. Reject other extensions to this model.

Require 264 tokens, scores and kinds. Unknown, BOS and EOS are
0, 1, 2 with strings `<unk>`, `<s>`, `</s>` and I32 kinds 2, 3, 3.
Then come 256 uppercase hex byte names from `<0x00>` to `<0xFF>`
of kind 6. The last five have kind 1. They are U+2581 and four
distinct single lowercase ASCII letters. Scores are finite F32.
Order matters. S5 binds this tokenizer. It does not run it.

| Required tensor | Axis sizes in file order |
|---|---|
| token_embd.weight, output.weight | 32, 264 |
| output_norm.weight, blk.0.attn_norm.weight, blk.0.ffn_norm.weight | 32 |
| blk.0.attn_{q,k,v,output}.weight | 32, 32 |
| blk.0.ffn_{gate,up}.weight | 32, 64 |
| blk.0.ffn_down.weight | 64, 32 |

A file is a regular file of at most 16 MiB. At most 128 base
metadata entries and 64 descriptors may enter the parser. Only the
12 model tensors pass. Use ASCII letters, digits, underscore, dot
and hyphen for names. Require nonempty components. Keys have at
most 127 bytes and tensor names 63. Strings have at most 65536
bytes. Byte arrays have at most 8 MiB each. Other arrays have at
most 65536 elements each and 131072 in total. Enforce file and
work bounds before traversal. Check remaining bytes, products,
sums and padding before use. No file field controls recursion.

The base reader reads a base above 16 MiB through a view. The view
holds the header and the directory. The view has a 64 MiB cap and
code `GGUF_VIEW`. The reader then walks the tensor data in 1 MiB
chunks with the same checks. The view path walks the data before it
checks the profile. The base digest is SHA3-512 over all file bytes.
Every other kind keeps the 16 MiB limit and `GGUF_SIZE`. Profile F
keeps the 16 MiB limit. A base above 16 MiB that passes profile F
still gives `GGUF_SIZE`.

## I. Frozen declarations

Check a complete [file](KERNEL.md) or a read transaction on the
[store](STORE.md). Recheck even hidden imported dependencies,
unused definitions, branches, descent and erased witnesses.
A file orders bindings by source. A database orders them by stable
binding ID. A rename keeps this ID. Traverse the roots in this
order and visit slots in order, dependencies first. Share identical
content only. Keep every binding and every reference occurrence.

The two scope rules differ. File declaration i can refer to earlier
globals. A store has an overlay with explicit live links. A pinned
import uses only the checked content keys for its free references.
Local binders enter after their annotation. They shadow globals.
A local identity pairs the binding ID with the binder's position
in the syntax. Sibling binders at the same lexical level differ.
Keep the canonical scheme and full obligation for every declaration.
Each checked body discharges that scheme. Its key identifies its
evidence, including functions returning paths and type paths.
The type and body slots give ordered uses and their reverse relations.
Keep [presentations, series and states](CELLS.md) as checked syntax.
Rebuild their operations, laws and derived observations on replay.

D1 asks for agreement of all answers seen by a predictor. S5 checks
the closed declaration, scope and evaluation part of that law.
Canonical order, type, uses and outstanding assumptions matter.
These facts alone do not decide whether a filling checks.
A future open site needs its contexts, constraints, rendering and
lexical fragment. Unknown gives no pruning permission. The final
whole-program check still decides membership. D8 also requires
agreement of weights. No decoder equivalence is claimed here.

## V. Instance bytes

Only a closed first-order observation can have bytes. Inspect the
checked type and normal value. The following tags are one byte.

| Tag | Observation | Payload |
|---|---|---|
| 1 | Unit | empty |
| 2 | Bool | U8 0 or 1 |
| 3 | Nat | U64 |
| 4 | Fin | U64 bound and U64 index below it |
| 5 | Q | reduced U64 numerator and positive U64 denominator |
| 6 | E | U8 legality and the two Q limbs |
| 7 | Prod | first then second |
| 8, 9 | Sum | left or right payload respectively |
| 10 | Sigma | index then payload in the checked fiber |

Recurse with tags. Erase set path and local truncation witnesses
inside data. Their contribution is empty. A bare proof or a product
of proofs has no instance. A sum retains its tag even if the payload
erases. Empty can occur as an unused alternative. Require both
alternatives and all fibers to be in the fragment. Reject instance
status for maps, codes, equivalences, universe paths, directed
evidence, presentations, classes, series, states, Key, Gram and
Memory. There is no
pointer, private rank, raw table or chosen representative. Expose
such data by checked guest observations. In particular a legal zero
and an illegal zero differ. Positive mass requires legality.

## H. Identity and layout

Append these keys in order after the unmodified base metadata.
Use prefix `engram.index.`. A digest is a 64-byte U8 array holding
all of SHA3-512. A table is a U8 array. The three tables together
have at most 8 MiB. The guest work and arena limits still apply.

| Suffix | Type | Meaning |
|---|---|---|
| schema | U32 | 1 |
| profile | string | `llama-f32-32x1-v1` |
| base | digest | every byte of the original file |
| tokenizer | digest | tokenizer entries in file order |
| compiler | string | `engram.finite.s4.definition.1.index.1` |
| settings | string | `kind=index,rows=64,steps=4096,work=4000000,arena=134217728` |
| program | digest | ordered root keys |
| revision | digest | source or store revision and binding metadata |
| objects | table | unique checked declarations in dependency order |
| symbols | table | bindings, display and live edges |
| scopes | table | local declarations and uses by binding |

Inside tables, a word is U32. A field is a word length then that many
bytes. A key is 64 raw bytes. A table starts with a word giving the
number of records.
Each record is a field. IDs start at one. Zero means absent. There is
no padding or terminator. The nested definition hash still uses the
unchanged big-endian [version 1 frame](STORE.md#definition-identity-version-1).

- Object record: key, field for the kernel kind name (`Type 0` for
  a code), canonical signature field, canonical body field, words
  for type slot count and total slot count. Each slot gives the word
  ID of an earlier object and its key. Finish with the instance
  field, empty when absent. The slot number is its zero-based position.
- Symbol record: word ID, word object ID, key, word pin flag, ASCII
  name field, then words for logical file, line, column, scope limit
  and live link count. Give a word binding ID for each live link,
  then a word location count and pairs of line and column words.
  A pin has no live links or locations. The scope limit is the last
  visible global ID, zero for a pin. Logical files are numbered by
  first use, zero for pins. Do not embed local paths.
- Scope record: binding ID, event count, then events in traversal
  order. Each event has three words and a name field. The words
  are tag, location ID and enclosing binder ID for a declaration
  or resolved binder ID for a use. Tags 1 to 5 denote lambda,
  arrow, Sigma, line and execution binders. Tag 6 denotes a use
  and has an empty name. Use the canonical printer's location order.
  Count every expression before its parts. Count an explicit binder
  before its annotation. Visit a call head before its operands.
  Visit the signature before the body. Name local binders as
  written in a file and by stored lexical level in a database.
  Pinned syntax uses the same numbering without display positions.

For tokenizer identity hash the exact concatenation of the seven
`tokenizer.*` metadata entries, including their keys, types and counts.
For program identity hash a word giving the number of bindings and
one key per binding.
Names and positions never enter a definition key or this content
digest. For the revision hash one byte (0 file, 1 store), the
64-byte source digest, then the symbols and scopes tables in order.
A file source digest covers the raw source. For a store hash the
validated history in sequence order. Each row contributes U64
sequence, U64 transaction, word binding ID, action field, new name
field and new key. Validate the previous name and key on each change.
Changes of display, live links or history can invalidate an index
without changing its content keys. These hashes do not identify an
author or prove the honesty of a database writer.

## A. Acceptance and publication

Require F on the base and the candidate, with precisely the listed
extensions on the latter. Recompute H and I from the expected world.
Require exact equality of the metadata, descriptor bytes and tensor
data. Recompute both aligned data starts. Relative offsets stay fixed.
Decode all tables against the checked world. Check every count,
record, slot, name, scope, type, value and byte boundary. Reparse
each restored signature and body. Check canonical syntax, hashes,
dependencies and the guest judgment again. Compare observations to
the originals. A valid package from a different world can fail here.

Compute the exact size with the same layout used for writing.
Reject excess bytes before allocation. Use a private file in the
destination directory. Finish and
close the file. Reopen and apply A before publishing by hard link.
Never replace an existing name. Require a trusted local directory,
stable inputs and working filesystem operations. A crash can leave
a temporary file. A lost reply after publication requires inspection.
The host C code, tools, SQLite and filesystem are trusted. These
tests give no machine-checked soundness or durability theorem.

[Memory schema 1](MEMORY.md#wire-format) follows the S5 fields only
for explicit memory, decoder and portable packages. A positive key
count in the S6 file adds one I32 tensor after the entire base tensor
area. The ordinary S5 command refuses this extension.
[Decode schema 1](DECODE.md#wire-format) adds 28 fields after memory
and no further tensors. The [S8 formats](TARGETS.md#wire-format)
add nine fields and carry the additional key tables. Native restores
the exact base bytes. The sidecar contains no base model tensors.
Keep the four [target contracts](../SPEC.md#7-targets-and-instance-encoding).
The measured stock loader refuses the extra tensor. Keep a checked
base view for that consumer. The [exact bundle](BUNDLES.md) keeps
the entire native member. The stock export retains this index and
the original model tensors. It adds ten fields, including
`engram.decode.law` set to `stock-upper-bound`. Its README warns
that the law differs and that checking the completed word is still
required. The sidecar leaves the base byte-identical. No implicit
fallback to a stock package is allowed.
