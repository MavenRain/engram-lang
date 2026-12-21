# Checked definitions in SQLite

S11, 2026-12-21 UTC. [SPEC](../SPEC.md) sections 2 and 8 give the contract.
Use [the finite kernel](KERNEL.md) for every type and term below.
The kit has a separate driver. See [validation](VALIDATION.md) for
the measured outcomes.

[Execution proofs](PROOFS.md) bind the revision, pinned imports and
live links. Use `--db DB proof current` to recompile from this store.
A portable proof alone cannot establish that the store is unchanged.

## Commands

Run `make build` with the SQLite headers and C library available.
Use a regular file for DB. Only add and import can create it.

```
build/engram hash FILE
build/engram --db DB [--stats] add FILE
build/engram --db DB [--stats] rename OLD NEW
build/engram --db DB [--stats] import SOURCE HASH NAME [FILE]
build/engram --db DB check
build/engram --db DB eval NAME [ARGS...]
build/engram --db DB query FORM [ARG]
```

`hash` checks the whole ordered file first. It prints one `HASH NAME`
per definition in source order. The key is 128 lowercase hex digits.
`check` rechecks the live graph. `eval` does this before checking the
entry, arguments and result as in file mode. A successful update or
check prints `ok`. A query prints zero or more lines.

An update with `--stats` reports distinct objects checked on reopen
(`restored`) and in the source (`imported`). It counts body checks
during the edit (`checked`), reused signatures (`signature_reuse`),
whole bindings reused (`reused`) and checks due to changed dependencies
(`affected`). It counts new objects (`inserted`), history rows
(`events`) and total SQLite row changes (`writes`). A rename also
reports how many bindings it read for validation (`bindings`).

### Query forms

| Form and argument | Rows |
|---|---|
| `name NAME` | The current hash. |
| `hash HASH` | Lines starting with `hash`, `type` and `body`. Then slots and any current `name` lines. |
| `type TYPE` | `HASH NAME` for each current binding of this exact resolved signature. |
| `refs NAME` or `refs HASH` | `SLOT KIND HASH NAME` in occurrence order. KIND is `type` or `body`. |
| `callers NAME` | `HASH NAME` for each direct live user. |
| `dependents NAME` | The same rows for all transitive live users. |
| `callers HASH` or `dependents HASH` | One direct or transitive user hash per line. |
| `history [NAME]` or `history HASH` | `SEQ TX ACTION BEFORE AFTER OLD_HASH HASH` in sequence order. |

Use a single argument for the type. The checker resolves it in the
current world. It compares canonical syntax and type dependency keys.
Two types can compute to the same value and still differ here.
References have zero-based slots. A dash means no live name. Reverse
queries deduplicate users. Name results sort by name. Hash results
sort by hash and include past versions and hidden imported objects.

History without an argument returns all events. A current name selects
its binding across renames. A former name works if it identifies one
binding and has no current meaning. A hash selects either side of an
event. A dash means an absent old value. Actions are `add`, `edit`,
`propagate`, `relink`, `display`, `rename` and `import`. TX groups
the changes of one update. A missing key gives an error. A valid query
with no matches prints nothing.

## Definition identity, version 1

Resolve each occurrence of a free global to a checked definition.
Its key commits to the declared type, the body and the complete
ordered sequence of dependency keys. Equal checked syntax shares a
key even when reached through different bindings. Syntax matters.
For example, 2 and `natAdd 1 1` differ.

[Source formatting](TOOLS.md#canonical-source) shares the expression
grammar below. It keeps the original names. Only the identity
encoding uses binder levels and numbered slots. Recheck each
ordered link even when two global targets have equal content keys.
File revisions also depend on source bytes and locations.

A word is an unsigned 32-bit integer in big-endian order. A field
is a word giving its byte length, then that many bytes. Concatenate
the following bytes in order with no further separators or terminator.
Apply SHA3-512 once. Retain all 64 bytes.

```
field("engram.definition")
word(1)
field(canonical type)
field(canonical body)
word(number of type slots)
word(total number of slots)
64 raw bytes per slot, in order
```

[canon.c](../src/engram/canon.c) writes ASCII from the parsed tree.

- Print a natural as decimal with no leading zeros. Keep core names.
  Drop comments, source spacing and redundant parentheses.
- Visit type then body. Traverse each tree in source order. Give
  every global occurrence a fresh slot, including repetitions.
  Write `r0`, `r1` and so on. Do not restart after the type.
- Print a bound name as `v0`, `v1` and so on by lexical level.
  A binder enters scope after its annotation. Pop it on leaving
  the body. A nondependent arrow adds no name.
- Put one space between call operands. Parenthesize a non-atomic
  call head or operand. For the left of an unnamed arrow, a whole
  call needs no parentheses. Group a binder or arrow there.
- Use the spelling and spacing in `(v0 : A) -> B`, `A -> B`,
  `Sigma (v0 : A) B`, `fun (v0 : A) => t`, `line v0 => t`
  and `exec v0 v1 => t`. Keep the actual number of variables.
- Exclude the top-level name, file, spans, display data, history
  and binding IDs. Use no host pointers or machine word layouts.

The first vector below is `def rate : Nat := 2`. Its full preimage
in hex is

```
00000011656e6772616d2e646566696e6974696f6e00000001000000034e617400000001320000000000000000
```

The three results are for `Nat` with bodies `2`, `3` and
`natAdd r0 1`. The last has zero type slots and one body slot.
Append the raw bytes of the first result for that slot.

```
4dd172087035623d0f8c0b47b7cd28820bd3bd179cc7a9f01a4ab6a74475202dc0abf79238f130da6bf2ee7f449569f6353eec90319518306e450de0478af76e
2e607ddfcc3926e70e7d20b61a10a131b3e98e2313d8a4c5fb52fe53772925f48f9ced38336d1d5019a8482ff779404c66a7313ef49e8ebd659e23f8b4a8fc21
b187e2e8c86d99b94f4d5ab8c9c72371610a99bae0d11da3ec91614c3d701f71daa757e3d7cd9053278e3d051e269a6c0694215d93d80d102ffe98a50a2ed1b5
```

The hash code also checks the empty message and 200 bytes of 0xa3
against fixed vectors. The file format depends on the encoding
version. A change to these judgments needs a version decision.

### S5 snapshot

Use `build/engram --db DB gguf write BASE NEW` with a fresh name.
Use `build/engram --db DB gguf verify BASE NEW` to check it again.
The writer takes one read transaction. It restores the live closure
and checks every revision through the same traversal as the history
query. It freezes binding order, explicit links, pin status and
display positions. Logical file numbers preserve grouping without
exporting local paths. A later rename or relink can change the revision
while the ordered root keys stay fixed. The old output still describes
the old snapshot. See [index identity](GGUF.md#h-identity-and-layout).
The store schema and definition key format remain at version 1.

### S8 portable snapshots

Use `build/engram --db DB gguf native write BASE ID NEW NAME HISTORY B K N/D`.
Use `sidecar` for a separate model. The [target reader](TARGETS.md)
recovers the active graph from the checked canonical object and
binding tables. It preserves hidden pins, repeated keys, distinct
live links, coordinates, scope, obligations and the history digest.
It never opens a database. Trust the receipt from the authoring
check for the revision history. Verify against the current store
to catch a later edit, including a rename followed by its inverse.

### S7 body holes

Use `build/engram --db DB gguf decode accept BASE NAME HISTORY`.
The [decoder](DECODE.md) checks the current snapshot, then closes
the database. Only a live binding has a replaceable body. Follow
each caller's original slots by binding ID. Verify import closures by
key, including private dependencies. A new cycle or failed proof
refutes that filling. Each candidate uses a private graph.
No candidate changes a stored definition, a name or a revision.

The stored commands omit FILE. For example, use
`build/engram --db DB gguf decode write BASE PROJECT NEW NAME HISTORY B K N/D`.
Reopen with the same request and `step`. The history of store edits
is part of the revision. A successful relink can invalidate a package
even when both linked names have the same content key.

### S6 memory

Use `build/engram --db DB gguf memory write BASE PROJECT NEW`.
Verify with the same inputs and `verify` in place of `write`.
These commands read a checked snapshot. They do not update SQLite.
The revision includes history. Renaming a binding and changing its
name back still invalidates the previous package. Live bodies supply
occurrences in binding ID order. Imports remain checked even offline.
Pins supply scope and evidence without invented source positions.
A database containing only pins gives no rows. See [memory](MEMORY.md).

Key, Gram and Memory use the same definition encoding as S5.
`Key.round` and `Gram.direct` are reserved qualified heads.
Previously valid input keeps its existing encoding.

### S4 compatibility

Keep the schema and definition encoding at version 1. The new forms
use ordinary application, binding and existing type syntax. The bare
heads were reserved. Qualified names such as `W.obs` had no old parse.
The [cell guide](CELLS.md) lists the qualified names added in S4.
The count form of `fold` keeps its Nat argument, including nested
`either` expressions. A previously valid field has the same meaning.
An older checker refuses a new head it cannot check.

Encode every argument in order. This includes the unit, generator
function, multiplication, decision procedure, seed, family, section,
step and budget wherever they occur. Retain all proof dependencies.
Never serialize an enumeration, row number, derived table or cache.
Restore the terms and run the judgments in the checked snapshot.

For [cells.lang](../test/store/cells.lang), `mapped` has type field
`r0` and body field `map r1 r2`. Its slots point to `Bits`, `policy`
and `ballot`. The first slot is in the type. There are three in all.
Its key and the key of `selected`, in that order, are

```
44af1100020c95ea2274b9c9ef33727bd46cb36b285f460b3574de505454d760b152b29c3448fff336d1db1bdb02c1cfeabf249ce24f2407f0d731adab0a9752
ac4abb364b5290f9c5163863467a72417596d46c29611dbee35ff11de2ebd7269449d056d50283888e8e8322b3f446c1da7cd575f3fe0e5b0359c318f6d8783b
```

The renamed [cell-alpha.lang](../test/store/cell-alpha.lang) has the
same sequence of 21 keys. A changed policy can make the map invalid
even when the frame and all three slot hashes are correct. Recheck
descent before publishing an edit or an imported closure.

Use a fresh file for this example.

```
build/engram --db build/cells.db add test/store/cells.lang
build/engram --db build/cells.db query name selected
build/engram --db build/cells.db query type "State weighted"
build/engram --db build/cells.db add test/store/cell-map.lang
build/engram --db build/cells.db check
build/engram --db build/cells.db eval selected
```

The edit must give `REFUSE_DESCENT` on `mapped`. The earlier version
still checks. The result is `(true, (true, 1/3))`.

## What commits

[database.c](../src/engram/database.c) defines the exact STRICT schema.
The application ID is 0x454e4752 and the user version is 1.
`objects` stores immutable keys, canonical fields and slot counts.
`refs` stores the target key for each object slot. These two tables
suffice to import a closure. `bindings` maps a stable ID and a unique
name to a key. It holds the pin flag, display path and source spans.
`links` maps live slots to binding IDs. `history` records revisions.
There is no stored checker success flag.

1. Open a snapshot. Use `BEGIN IMMEDIATE` for a writer. Verify the
   schema, indexes, version and rollback journal mode. For each
   required object, parse both fields, check the canonical round trip
   and slot order, follow every dependency and recompute the key.
   Check the declared type and body. Reject cycles. Check live
   bindings against their last revision and each link against its slot.
2. `add` overlays all definitions in a file. A name already present
   is an edit. A name absent from the file keeps its binding. Resolve
   the file in order with earlier definitions and the unchanged world
   in scope. Refuse duplicates, recursion and forward references.
   A cycle through the old world also fails.
3. Visit proposed dependencies first. Recompute keys through the
   transitive users of an edit. Reuse a whole check only for unchanged
   content. A checked signature can be reused when its syntax and
   every type dependency key agree. Always check a different body.
   All reused evidence comes from this process and snapshot. If an
   alias changes the target binding while the target hash stays the
   same, record the new live link for future edits.
4. A test, contract or proof is a guest definition. Its type states
   the obligation. For instance, use `Path Bool valid true` to require
   truth and quantify a path over a finite domain for a contract.
   Check every affected obligation by the same rule. No name prefix
   has special force. An unused definition still has to check.
5. Save all changes in the same transaction. Bound the final live
   closure before commit. A failed check rolls back the objects,
   names, links and history together. Repeating the same edit at the
   same locations needs no writes. Old objects stay available by key.

A rename is narrower. Look up the binding by index and check its
outgoing closure. Update just its name and append one revision. A
self-rename is a no-op. No caller or reverse edge needs a visit.
The work depends on the forward closure and index lookups. The number
of caller visits stays zero as fan-out grows.

An import opens a second file in a read transaction. Use an independent
cache even for hashes already in the destination. Verify the selected
closure with the same schema, canonical, hash, type and safety checks.
Compare existing content before sharing. Copy missing objects and refs
in dependency order. Source names, history and live links stay behind.
Bind just the requested root under a local name. A new import pins
its dependencies by key. A name with another key is a conflict.
An existing binding with the same key keeps its links. An optional
input file can use the imported name in this transaction. It cannot
replace it. A later explicit edit can replace a pin.

## Limits and trust

The [kernel bounds](KERNEL.md#resource-checks-and-evaluation) still
apply. A world holds at most 1024 bindings and 1024 distinct live
objects, including hidden dependencies. Bound each restored closure
and the proposed live union. Charge the canonical fields plus 13 bytes
and four tokens per object for `def x : ... := ...` and a newline.
The total limits are 1 MiB and 65536 tokens. File hashing charges each
definition. History can outgrow the live set. A query can exhaust a
limit before it finishes. SQLite has a 4 MiB row limit, a 1500 ms busy
timeout and a work limit of 50000 callbacks per connection at roughly
1000 virtual machine steps each. Buffered query output must fit below
4 MiB. The guest arena and work budget cover the whole invocation.

Exit 0 needs the expected result and clean diagnostics. Exit 1 with
the expected guest diagnostic records a refusal. Exit 2 covers a bad
request, file error or invalid database. Exit 3 is inconclusive.
A process error, timeout or exhausted budget proves no guest judgment.
On an affected check failure, inspect the file, line, column,
obligation, slot names and dependency chain. Source spans are display
data. Imported objects can report canonical positions and hashes.

Use the default DELETE journal. SQLite may need a journal during a
write. First creation uses a private file and publishes by hard link
after commit. It needs a local directory that supports this operation.
Copy only a closed database. It needs no other file. A crash may leave
a temporary file or a hot journal. Let SQLite recover before copying.
If a process dies or output fails near commit, reopen and inspect
history before retrying. Loss of a reply cannot prove rollback.

Trust the checker, encoder, hash implementation, C tools, SQLite,
filesystem locking and durability. Assume collision resistance.
Schema and content checks give no authorship or history guarantee.
A live check need not visit an unrelated historical object. A hash
lookup checks the requested closure. A history query checks revision
order and transitions. No command proves the honesty of the writer.
There is no machine-checked soundness or cryptographic proof here.

## Replay

Use two fresh paths after `make build`. Run each line separately.

```
build/engram hash test/store/base.lang
build/engram --db build/a.db add test/store/base.lang
build/engram --db build/a.db check
build/engram --db build/a.db query name quote
build/engram --db build/a.db query type Nat
build/engram --db build/a.db query refs quote
build/engram --db build/a.db query callers rate
build/engram --db build/a.db query dependents rate
build/engram --db build/a.db eval quote
```

Expect 6. Only `amount` calls `rate` directly. The six dependents
exclude `untouched`, which uses `twin`. The next command must fail
with `PATH_END` and exit 1.

```
build/engram --db build/a.db add test/store/bad.lang
```

The chain is `testQuote -> valid -> quote -> amount -> rate`.
The value stays 6. There is no `stagedEarly` binding or new revision.
Use the full key returned by `query name quote`.

```
build/engram --db build/a.db eval quote
build/engram --db build/a.db query history
build/engram --db build/b.db import build/a.db c43793755e9be1119f7966bc8352b9c6ca61301bb1b31d918b522e0bb876234a15eda9387ef468b262d0e7b4a8e8822e254c32f05f7587843a5962bbf01a4d89 price test/store/import-use.lang
build/engram --db build/b.db query hash c43793755e9be1119f7966bc8352b9c6ca61301bb1b31d918b522e0bb876234a15eda9387ef468b262d0e7b4a8e8822e254c32f05f7587843a5962bbf01a4d89
build/engram --db build/b.db eval paid
```

Expect 7. The next edit in A rechecks seven bodies. The rename
updates one binding and appends one revision. It reads no caller.

```
build/engram --db build/a.db --stats add test/store/good.lang
build/engram --db build/a.db --stats rename rate cost
build/engram --db build/a.db query history cost
build/engram --db build/a.db eval quote
```

Expect 8. Move the closed A file out of the way. B keeps all the
content needed to return 7.

```
build/engram --db build/b.db check
build/engram --db build/b.db eval paid
```

## Directory snapshots

For [either directory target](BUNDLES.md), put `--db DB` before
`gguf` and omit FILE. Replay restores stored objects, bindings,
pinned imports, live links, evidence and caller scopes from the
frozen data. Verify against the current store to detect a stale
revision, including a rename followed by its inverse. Direct use
needs only the directory, receipt and trusted consumer. Publication
and verification do not edit the store.
