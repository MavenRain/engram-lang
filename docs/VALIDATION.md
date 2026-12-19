# Validation

## S7, 2026-12-19

Use [PIN](../PIN), the [decoder guide](DECODE.md) and fresh paths.
The guest and the kit have separate judgments. Every guest build
includes the finite oracle. No model server is involved.

### Before and after

On the landed S6 build the first 21 guest outcomes failed. D9 reached
the reserved head `mix`. The other positive files reached `words`.
The first four decoder command cases returned USAGE. Later checks
exposed a demand to enumerate a function space. Observe the exact
branch table and the conditional series instead. Keep the full path
on every action and both complete series.

The first package replay rejected `engram.decode.schema` as an
unexpected memory field. Give S7 its own explicit layout. Six closed
reads initially gave USAGE. Compare them now with the corresponding
S6 observations. Strict diagnostics also caught a prior initializer
and a token layout change. Keep source offsets outside the token.

A candidate `rat 1 0` first gave an ordinary refusal. Conditioning
then reported no legal completion and publication succeeded.
The corrected admission, oracle and writer all exit 3 with empty
stdout. Reopening the earlier package is inconclusive too. The
neighbor `rat 1 3` passes. Arithmetic exhaustion never justifies
an exact negative result.

### Reproduce the judgments

- Run [s7.txt](../test/engram/s7.txt) in order. Each file must give
  its listed check result. On refusal also try `eval FILE sentinel`.
  Require empty stdout, the same code and the right status. Check
  D9 in the file, S5 index and SQLite store. The result must be
  `((true, 2/5), (1/4, (3/4, 0/1)))`.
- In [bodies.txt](../test/gguf/bodies.txt) the four columns are
  binding, history, file result and store result. Use
  [hole.lang](../test/gguf/hole.lang) and the base fixture. Compare
  each whole result. Require an unchanged database. With
  [adjacent.lang](../test/gguf/adjacent.lang) keep the parentheses.
  Merging tokens or swallowing the next declaration must fail.
- [oracle.txt](../test/gguf/oracle.txt) gives fixture, source stem,
  project, memory stem, binding, history, B, k, alpha and expected
  report. Use the S6 fixture writer in [probe](../probe/fixture.c).
  For each distinct memory stem first write and verify an S6 package.
  Compare `oracle` and `audit` with every byte of the listed report.
  Write a fresh S7 package. Reopen with `verify` and `step`. Require
  the same report. Check status and both streams at each step.
- For the tilted case start with the angled fixture. Set the F32
  coordinate at byte 40672 to 0 and that at 74592 to 16. Use
  little-endian bytes 00000000 and 00008041 in hex. Only ID 261 has
  positive root mass. [Live](../test/gguf/live-zero.step) still has
  all four legal actions. With [two names](../test/gguf/two-names.lang)
  only the two IDs for a are legal. Neither has root mass.
  Forcing a gives a fresh end factor of 1/262.
- With zero keys and [digits](../test/gguf/digits.lang), exactly
  five words pass. Each weighs 1/68644. Check Z = 5/68644 and
  every q = 1/5. For [a legal prefix](../test/gguf/prefix.step),
  stopping now and five whitespace continuations pass. The two
  space IDs give one rendered extension.
- At [k = 2](../test/gguf/tied.mix) check the mixed end probability
  `(3 * 7333/4011065 + 1/2)/(3 + 3/2) = 4055063/36099585`.
  Compare S6 lookups with the mix reports. Include duplicate inputs,
  an absent key, an unknown descriptor and an empty selection.
  For [three projects](../test/gguf/joint.mix) all three equal top
  scores survive. Check the [wide vote](../test/gguf/wide.mix) and
  [large prior](../test/gguf/large.step) by integer cross products.

### Bytes and state

Use the base fixture, hole.lang, project aa, binding chosen, empty
history, B = 1, k = 2 and alpha = 3/1. Compare all 6549 base metadata
bytes from offset 24, 4322 index bytes from 6573 and 10374 memory
bytes from 10895. The 28 fields occupy [21269,23828). Compare the
689 model descriptor bytes and the 58 key descriptor bytes. The
108928 model bytes start at 24576. All 10624 key bytes follow.

Apply each line of [decode.txt](../test/gguf/decode.txt) to a fresh
copy. Use the tag, decimal offset, hex replacement or `cut`, and
expected diagnostic. Require exit 2 and empty stdout. This covers
every field, the inherited scan, model and keys, truncation, extra
bytes and padding. Reopen older packages with their own readers.
Reject mismatches between readers and formats.

Check imports with the private source database offline. Preserve
the alias and caller obligations after relinking two equal keys.
Check rollback after a failing proof. Change a name and restore it.
The old revision must still fail. Corrupt a disposable link.
Require rejection on read, write and plug. Compare digests around
failed writes and verify the previous result again.

Use the directory-only mode `llama-gguf FILE r n` from the probe.
It accepts the valid directory and a copy with a changed decode
law. Only the Engram reader checks that law. The sample data mode
expects its own first tensor value of 100. This fixture starts at 1.

### Regression gates

Run `make build check-engram check`. Require 36 guest checks,
ten hash commands and strict C diagnostics. Keep the host regressions
and their 813 differential cases. Repeat the seven kit overflow and
safe-value observations separately.

Run S2 through S6 below. The five groups have 284, 677, 441, 804
and 723 checks. The S7 groups use the following counts.

| S7 group | Checks |
|---|---:|
| Guest paths and refusal controls | 26 |
| D9 proofs and stored answers | 16 |
| Plugging in files and stores | 67 |
| Forecasts and eligible bags | 51 |
| Direct and unshared sums | 66 |
| Closed observations | 15 |
| Format damage | 51 |
| Bytes, versions and publication | 47 |
| Limits and arithmetic | 37 |
| Stale inputs and parameters | 37 |
| Relinking, imports and aliases | 40 |
| Write, reopen and compare | 118 |
| Extension of log to login | 4 |
| Total | 575 |

Repeat the 3504 checks in a fresh index export. Also use a separate
guest with the sanitizers in [PIN](../PIN). Use fresh paths and
compare status, both streams, bytes and database contents. The S3
bulk and fan databases store the source path. Compare all tables
in both directions after substituting just the run prefix in that
column. Check each raw digest against its own database first.

Separately run the full unshared `audit` for `chosen txt:log 5 0
3/1 none` on the base fixture. It reconstructs 68383 prompts.
Require [login.step](../test/gguf/login.step) exactly. A timeout
is a failed test.

## S6, 2026-12-19

Use [PIN](../PIN) and [the memory guide](MEMORY.md). Build the
fixture with TinyCC. Use a fresh directory for each run. The guest
uses its own forward pass even for generated bases.

### Before and after

The [guest suite](../test/engram/s6.txt) missed 57 of 58 outcomes
on S5. Only the file of ordinary typed sites already passed. The
first eight command checks returned `USAGE`. Later checks exposed
a finite table demand during key substitution and incomplete type
rendering. Fresh binders and resolved types fixed these cases. The open Gram path still
quantifies over both full keys.

### Frozen arithmetic

For [the asymmetric trace](../test/gguf/asym.forward), use BOS and
token 260 at positions 0 and 1. Let e be 10995116/2^40. Put
u = 1/sqrt(1/32 + e) and v = 2/sqrt(4/32 + e). The two nonzero
query pairs are v/4 at angle 1 and v/2 at angle 1/1000. Relative
to self, the BOS scores on heads 0 and 3 are
u v cos(1)/(16 sqrt(8)) and -u v cos(1/1000)/(8 sqrt(8)).
The two BOS weights are 0.59434937 and 0.19561492.

The attention residual adds 0.55357564 and -0.56876339 at 3 and 6.
The down projection adds -0.75392662 and 0.41166975 at 4 and 7.
The five final coordinates at 1, 3, 4, 6, 7 round to
(1250,346,-942,-355,257). Their squared norm is 2761654. The end
mass is 2518002. IDs 260, 261 and 263 get 13522571, 124652 and
16777216. Adding 258 copies of 4949336 gives 1309871129 in total.
Compare every line of the trace, including intermediate observations.

Transposing the query weights gives a zero query and norm 2484157.
Moving the observation one position gives 2333046. A later token
that would overflow leaves the earlier trace unchanged. The
[original base](../test/gguf/base.forward) gives 1448 at 0, squared
norm 2096704 and mass sum 32088520. The [zero case](../test/gguf/zero.forward)
has no key and total mass 4395630592.

### Laws, bytes and state

Use [gram.lang](../test/engram/gram.lang) for one `Path Gram` over
both keys. The padded example gives (-7,14,21). The extreme opposite
keys give (-2146959392,2146959392,2146959392).
The [D9 example](../test/engram/memory.lang) gives (1,1/2,1/2)
at k = 2. The [wide sum](../test/gguf/wide.votes) for
263 agrees by cross multiplication with six terms from the rounded
rows. Both reduced limbs have 36 decimal digits. At k = 1 all 4096
equal maxima survive. The selected origins and counts include 205
end actions.

For `angled`, [pick](../test/gguf/pick.lang) and project `aa`, compare
689 descriptor bytes at 6573 and 9364 and 108928 model bytes at
7264 and 10112. The extra tensor occupies [119040,119680).
Changing a label leaves the prior forecast and 128 key bytes equal.
Changing an unseen suffix leaves all five vectors equal.
The separate GGUF directory reader reports 48 fields and 13 tensors,
including a 32 by 5 I32 tensor at relative offset 108928. It also
opens a file with a flipped sign. Engram rejects it with `MEMORY_KEY`.
This reader tests layout only.

### Gates

`make build check-engram check` passed 32 positive guest files,
ten hash checks, strict C diagnostics, the host regressions and
813 differential cases with zero mismatches. Keep the S4 kit probe
separate. The bad evaluation and Wasm call still print `trap` with
exit zero. The safe neighbor gives 18446744073709551615.

TinyCC and Clang with address and undefined behavior sanitizers each
passed 284 S2, 677 S3, 441 S4, 804 S5 and 723 S6 checks. There was no
sanitizer diagnostic. S3 counts the reopen and retry as evidence after
a deliberate interruption. Never accept a crash, timeout, cutoff or
an incomplete run as a judgment.

| S6 group | Checks | Evidence |
|---|---:|---|
| Guest | 61 | Five positive files and 28 refusals under both check and eval. |
| Forward | 36 | Tokens, traces, rotations, orientation and range errors. |
| First package and bags | 77 | File queries, ties, origins, zero, absence and multi-project votes. |
| Wire | 163 | 71 [mutations](../test/gguf/memory.txt), setup and independent slice comparisons. |
| Store and replay | 286 | Links, shadows, pins, stale worlds, offline data, rollback and S5 results. |
| Limits and sums | 54 | Context, rows, total positions, wide counts and the 16 MiB boundary. |
| Sites and identity | 46 | Resolved types, unknown facts, causality and four independent digests. |

Compare statuses and both streams with run paths accounted for.
Of 585 generated files per run, 582 matched byte for byte, including
all 463 GGUF files. Three S3 databases record the run prefix in
`bindings.file`. After replacing just that prefix, the schema and all
five tables matched in both directions. The 31 S6 preservation checks
include old outputs and inputs across failed writes.

## S5, 2026-12-18

Use [PIN](../PIN) and the [file and index judgments](GGUF.md).
Use new paths for tests. Keep generated bases, packages and databases
outside the source tree or in an ignored build directory. The kit
and the guest have separate entry points.

### Before and after

The first run on the S4 baseline generated the base but missed all
17 requested guest outcomes with `USAGE`. After the first round trip,
rechecking the largest history table exceeded the work limit. Reusing
the state-independent products and the first action kept every triple
check. Both passes now fit. The existing cutoff still gives no evidence.
A full-size base exposed an unclear output error. The writer now
measures the exact layout first and reports `GGUF_SIZE` at the output.

### Gates

`make build check-engram check` checked 27 positive files, ten hash
files and strict C diagnostics. The kit passed 813 differential cases
with zero mismatches, the review regressions and domain tests.
The separate overflow probe still prints `trap` with exit zero on
the bad call. The safe neighbor gives 18446744073709551615. This
test demonstrates the kit limit. It confers no guest judgment.

TinyCC and a separate Clang build with the S2 sanitizers each passed
284 S2, 677 S3, 441 S4 and 804 S5 checks. No sanitizer diagnostic
appeared. S3 includes the deliberate interruption. Only the subsequent
reopen and retry check guest state. Compare exit status, stdout and
stderr. A crash, timeout or exhausted check certifies nothing.

| S5 group | Checks | Required evidence |
|---|---:|---|
| Emission and mutations | 145 | Fixture, [guest manifest](../test/engram/s5.txt), 126 byte rows, a short header declaring 64 tensors and direct package queries. |
| Checked worlds | 359 | All 27 positives as files and stores. Compare 49 observations in four ways. |
| Store changes | 121 | Rename, edits, relinks, old data, rollback, offline import, stale proof and history. |
| Independent bytes | 65 | Directory, weights, digests, root order, repeatability, failure paths and 43 instance results. |
| Metadata | 58 | All scalar tags, array tags and alignment. Reopen each accepted variant. |
| Counts and work | 18 | Exact and excess key, text, entry and array limits. |
| File and table sizes | 17 | Maximum base, maximum package and excess bytes. |
| Restored facts | 21 | Exact closed scope and slot answers. Compare program and revision. Confirm no file after cutoff. |

The S5 runs include 66 unchanged-file checks each. Their 267 GGUF
files and 33 closed databases per build matched byte for byte. This
includes deliberately invalid inputs. Three S3 databases record
different generated source names. Both directions of a row comparison
on all five tables agreed after substituting the run prefix in the
file column. The two renamed 512-caller stores produced identical
packages. Cross-reading one gave 515 for `caller512`.

### Build and reopen

Follow the [README example](../README.md#commands) with the base mode
of [fixture.c](../probe/fixture.c). The first file below is the base.
The second uses the exact [index source](../test/engram/index.lang).
The third uses a new store after adding that same source once.

| Input | SHA-256 of complete file |
|---|---|
| Base | `bcd0585f93cd9e34e33f0a1256d99566aa7e4de923a32612d15d919a80ce3f5d` |
| File package | `b458f394b140f2d8b9660e41de72f0a261f5994d5c8f48140d21a69d53bb649f` |
| Store package | `7e0e9fe18ca1aa5b3dbed029c18638388bb439571c3394751ef53d8b079eef2b` |

```
build/engram --db build/fresh.db add test/engram/index.lang
build/engram --db build/fresh.db gguf write build/base.gguf build/store.gguf
build/engram --db build/fresh.db gguf verify build/base.gguf build/store.gguf
build/engram --db build/fresh.db gguf facts build/base.gguf build/store.gguf shadow
build/engram --db build/fresh.db gguf eval build/base.gguf build/store.gguf observed
```

The store exposes 31 globals at this binding. File binding 4 sees
only the first three. The binder named `choice` becomes `v0` on store
replay. Its use still refers to location 5 in binding 4. Expect
`((false, true), (true, false))` from both packages. Compare files
and stores directly and after `gguf eval`. Include `full-table.lang`
on `visit 61`. All four answers must give `(true, 61/64)`.

Run `gguf write` on every row of [s5.txt](../test/engram/s5.txt).
Use `test/engram/` as the prefix. Require exit 0 and `ok` only on
the first row. The nine guest errors require exit 1 and their code.
The cutoff requires exit 3 and `INCONCLUSIVE`. Require empty stdout
on each refusal. Retest the cutoff with an absent output. It must
stay absent. Never publish on an unused, hidden or proof failure.

### Check the wire without the writer

Use zero-based byte offsets with an exclusive end. The generated base
is 116192 bytes. The file package is 130688 bytes. The generic reader
reports GGUF v3, alignment 32, 29 keys and 12 tensors in the package.

```
llama-gguf build/example.gguf r n
cmp build/base.gguf build/example.gguf 7264 21760
```

Compare the first 16 bytes, the new count 29 at 16, all 6549 bytes of
base metadata at 24 and the 689 descriptor bytes moved from 6573 to
21045. The last command checks all 108928 bytes after the two data
starts. Re-emit to a new path and compare the entire files.

Compute each SHA3-512 independently, for example with OpenSSL. Read
64 bytes at the package offset in the left column.

| Offset | Input to the hash |
|---:|---|
| 6706 | Every byte of the base |
| 6816 | Base bytes from 477 to 6573 |
| 7101 | Little-endian U32 31 and the 31 raw keys from `hash` in order |
| 7210 | One zero byte, the raw source digest, then package bytes 13882 to 20401 and 20444 to 21045 |

Compare every name and key in `gguf list` to `hash`. File and store
have identical program bytes and different revisions.
Compare `gguf facts` to the five `.facts` files in [test/gguf](../test/gguf).
For [values.txt](../test/gguf/values.txt) the first field selects the
index source or [store cells](../test/store/cells.lang) as a source
file. The second names the binding. Require the last field as exact
hex or the exit 2 diagnostic `NO_INSTANCE`. In particular the two
proofs inside `evidence` and `duplicate` give the same instance. Their
declaration keys differ. The left and right proof alternatives keep
tags 08 and 09. A legal zero retains a one bit.

### Refusals and boundaries

Use a fresh copy for every row. [base.txt](../test/gguf/base.txt)
and [tensors.txt](../test/gguf/tensors.txt) apply to the base.
[pack.txt](../test/gguf/pack.txt) applies to the file package.
Each row gives a label, decimal offset, hex bytes or `cut`, and
expected result. Overwrite at that offset, append at EOF or keep
only the bytes before a cut. Run `gguf check` on bases. Run
`gguf verify` against the unchanged base and source on packages.
Expect exit 2 with the stated code and empty stdout, or exit 0 with
`ok` and empty stderr for `OK`. A 24-byte header claiming 64 tensors
gives `GGUF_TRUNCATED` without following a tensor offset.

The `pkg-twin-link` row assigns slot 0 of `use` to the other binding
with the same key. The generic reader accepted the directory and
read all tensors. Verification gave `INDEX_SLOT`. The same structural
test alone cannot check a legal zero, a local use or a proof key.
Verification against a different valid world also fails.

For [extra.txt](../test/gguf/extra.txt), set the metadata count to
19. Insert the third field as raw hex at 6573. Follow it with the
689 descriptor bytes and the number of zero bytes in the second
field. Append the unmodified tensor area. Require the fourth field
as above. Write and verify the accepted bases.

- Try 110 more U32 keys named `user.aa` through `user.jk` with first
  letter a through j and second a through k. Accept 128 total keys.
  Refuse 129. Try key sizes 127 and 128 and string sizes 65536 and 65537.
- Add two Bool arrays with 65536 and 64744 elements. With the three
  token arrays this fills the 131072 element budget. One more element
  gives `GGUF_WORK`. An oversized byte array gives `GGUF_COUNT`.
- Insert two byte arrays named `user.a` and `user.b`. Use 8388608
  U8 zeros then 8257860 I8 zeros. The new package fills 16 MiB.
  With 8272356 I8 zeros the base fills 16 MiB. Writing its index
  gives `GGUF_SIZE`. Reject a file one byte over. In the file package
  expand the object array to 8 MiB and realign. The other tables
  then exceed the total limit. Require `INDEX_SIZE`.
- Try a previous output, the base itself and a child of a regular
  file as destinations. Require `GGUF_EXISTS` or `GGUF_IO` as
  appropriate. Check the hashes of the input and previous output.
  Inspect the directory after failure for leftover private links.

### Store replay

Add [base.lang](../test/store/base.lang), freeze and observe 6 for
`quote`. A rejected edit keeps that result and package valid.
[good.lang](../test/store/good.lang) changes the answer to 8.
Renaming `rate` to `cost` keeps 8 and changes the revision.
Use [index-relink.lang](../test/store/index-relink.lang) on the index
store. The links of `use` change from 1,2 to 2,2. Refuse the old
package. [index-edit.lang](../test/store/index-edit.lang) must
fail at `localLaw` and preserve the new state.

Import `selected` from the cell store as `transferred` with
[cell-import.lang](../test/store/cell-import.lang). Move the
closed donor offline. Verify and re-emit. Require identical package
bytes and `(true, (true, 1/3))`. On separate disposable databases
change the initial transaction number, delete a live link, remove a
hidden reference and drop a proof dependency. Expect `DB_HISTORY`,
`DB_LINK`, `DB_REFS` and `DB_REFS` respectively. Check rollback,
integrity and foreign keys before deliberate damage. Reopen unmodified
S3 and S4 data too. The checked results for `paid` and the scale
example remain 7 and `((true, 1/8), ((true, 0/1), (false, 0/1)))`.

These checks cover closed declarations, their relations and selected
observations. They do not establish the open-site law, model behavior,
Gram law, exact decoder or target compatibility.

## S4, 2026-12-18

Use [PIN](../PIN), [the cell guide](CELLS.md) and the
[store replay](STORE.md#s4-compatibility). Use a new database for each
positive file. Never reuse an earlier run's edit or import target.

### Before and after

The landed S3 checker missed all 75 outcomes in the first cell run.
A lexical error or an unknown form cannot establish descent. Subsequent
tests exposed a lost Nat annotation under `fold` and repeated work on
the 64-class fixture. The count test still accepts the old nested
`either`. The full table now fits the unchanged budget. Reuse requires
the same checked series value in the same type and arena.

The first indexed rule accepted two wrong steps. One changed its
result type away from the proposed section. The other had no letter
at which to observe a wrong arrow. Both now give `TYPE_MISMATCH`.
The positive fold under transport still checks. The direct function
space for the four-state action has 256 elements. Its use as a table
domain gives `BOUND_DOMAIN`. Keeping three images and fixing the sink
lets the guest prove equality of the full action on every input.

### Gates

`make build check-engram` checked 26 positive files, ten hash files
and strict C diagnostics. Run both manifests separately. Each build
passed the 284 S2 and 677 S3 checks described below. This includes
the original 42 unchanged-state checks. The deliberate interruption
gave no guest result. Reopen and retry supplied the state checks.

TinyCC and Clang with address and undefined behavior sanitizers each
passed the following 441 S4 checks. No sanitizer diagnostic appeared.
The count includes setup, storage and explicit request errors.

| Group | Checks | Required result |
|---|---:|---|
| [Manifest](../test/engram/s4.txt) | 128 | Check 12 positive files and 58 controls. Try eval of the early sentinel on every control. |
| File observations | 15 | Exact results with empty stderr. |
| Store | 140 | Add and reopen the 12 positive files. Try hash and add on every control. |
| Stored observations | 15 | Replay the same values after reopen. |
| Edits | 45 | Check lookups, evidence, propagation, rollback and rename. |
| Imports | 47 | Verify closure checks, damaged inputs, failed updates and removal of the source path. |
| Independent checks | 51 | Reopen S3 data. Test alpha conversion, range errors, complete key bytes, integrity and foreign keys. |

For each of check, eval, hash and add, require exit 1 and the stated
code on 57 controls. Require exit 3 and `INCONCLUSIVE` on
`cell-cutoff.lang`. All have empty stdout. The cutoff says nothing
about the false path later in that file. Compare both streams and
status. A missing result or a signal cannot pass.

### Observations to replay

```
build/engram eval test/engram/cells.lang substitution
build/engram eval test/engram/bags.lang visible
build/engram eval test/engram/reindex.lang result
build/engram eval test/engram/contexts.lang contrast
build/engram eval test/engram/two-contexts.lang two
build/engram eval test/engram/scale.lang result
build/engram eval test/engram/full-table.lang visit 61
```

Expect these lines, in order.

```
(2, 1)
((2, 1), (2, 0))
true
((true, 1/3), (false, 0/1))
((true, 1/1), (false, 0/1))
((true, 1/8), ((true, 0/1), (false, 0/1)))
(true, 61/64)
```

Input 62 must give `ARG_RANGE` and exit 2. A bare class, series or
state gives `ENTRY`. The S4 builds agreed on every observation.
Their 16 closed S4 databases matched byte for byte. The files cover
12 positive cases, the renamed fixture, the edited database and
both sides of the transfer. Thirteen unchanged-state checks include
the old S3 replay file. It still returns 7 for `paid`.

### Evidence and identity

Start with [cells.lang](../test/store/cells.lang). Try each of the
following files as its own edit. Check the dependency chain and
require the previous bytes after each refusal.

| File in test/store | Code | Chain |
|---|---|---|
| cell-map.lang | REFUSE_DESCENT | mapped, policy |
| cell-decision.lang | CELL_DECISION | parity, sameBit |
| cell-proof.lang | PATH_END | validVote, mapped, Bits, parity, tag |
| cell-budget.lang | PATH_END | law, selected, arrived, weighted, budget |
| cell-resource.lang | BOUND_SERIES | weighted, budget |

The valid edit in `cell-valid.lang` checked 14 definitions and reused
seven. Twelve were affected. The store grew from 18 to 32 objects.
Renaming `parity` to `seenParity` retained the new key of `selected`.
The history has 36 rows after the rename.

Rebuild the [version 1 frames](STORE.md) in SQLite from canonical
fields and all ordered slots. Check the entire 64-byte key per object.
Six separate OpenSSL checks agree on the four S3 vectors and two map
frames. One map frame uses the wrong generator policy. Its digest
matches but its descent fails. Lookup and import must refuse it.
Also change a body, add noncanonical spacing, remove a proof reference
or replace a slot without updating the key. Each import must fail
without changing the destination. A valid import still gives
`(true, (true, 1/3))` and `copiedMass` still gives `1/3` after the
source path disappears.

### Host checks

`make check` passed the host gate, 813 differential cases with zero
mismatches, review regressions and domain regressions. The separate
kit arithmetic probe still gives `trap` with exit 0 in both modes.
Only the evaluator reports `EVAL_OVERFLOW` on stderr. Each safe
neighbor gives 18446744073709551615. No live model was used.

## S3, 2026-12-18

Use [PIN](../PIN) and the [store replay](STORE.md#replay). The
[guest files](../test/store) contain the terms and obligations. Run
each update as a fresh process. Check status, both streams and the
committed state. A byte comparison uses the closed SQLite file.
A file digest used for this comparison has no role in guest identity.

### Guest and store

Before storage, the S2 driver returned usage errors for the new
commands. The positive base file already checked. The hidden false
path and overflowing body already failed file checking. A usage error
did not discharge either control.

`make build check-engram` passed 14 positive checks, eight whole-file
hash runs and the strict C syntax check. The target runs no negative
cases. The full S2 run below passed all 284 checks on TinyCC and on
Clang with address and undefined behavior sanitizers. Their byte
streams agreed. No sanitizer diagnostic appeared.

Each build also passed 677 store checks. The count includes state
comparisons, setup checks and explicit error outcomes.

| Group | Checks | Evidence |
|---|---:|---|
| S2 manifest | 254 | Add and reopen 14 good files. Try hash and add on 112 refusals and one inconclusive file. |
| Database evaluation | 39 | Match 27 exact values and 12 invalid requests. |
| Transactions | 98 | Check query rows, reuse, relinking, invalidation and rollback. |
| Identity and cubical evidence | 39 | Check alpha conversion, capture, repeated slots, type changes and import of a path. |
| Fan-out and indexing | 53 | Check rename, type assumptions, old names and dependent bounds. |
| Imports | 88 | Verify sharing, missing or corrupt objects, cycles, conflicts, failed updates and source removal. |
| Stale data | 27 | Refuse inconsistent content, binding history and live links. |
| Aggregate limit | 11 | Each 176-definition file fits. Combining them exceeds the token budget. |
| Interrupted import | 18 | Check prior bytes, reopened state and successful retry. |
| Store replay | 36 | Check hashes, query rows, revisions and observations from the guide. |
| Changed operands | 10 | Point to the failing second input and preserve both original values. |
| Twin bindings | 4 | Edit one of two names that share a stored object. The other name keeps its value. |

A deliberate timeout interrupted an import on a blocking input.
The timeout itself gives no judgment. The prior state survived.
The suite made 42 unchanged-state comparisons per build. The final
edit, import and two replay databases matched byte for byte across
builds. Integrity and foreign key checks passed on the valid files.

### Controls to replay

Use [the version 1 vectors](STORE.md#definition-identity-version-1).
OpenSSL independently matched all three and a fourth preimage for
type `Nat` with body `false`. The fourth key was correct. Import
refused the body with `TYPE_MISMATCH`. Other controls changed the
schema, removed a transitive object, changed a slot or key, added
a cycle or supplied a noncanonical numeral. Check the original
destination after each failure. Compare objects, refs, bindings,
links and history. A copy already in the destination must never
excuse a bad source.

Start each row with a fresh database. Add the named files in order
from `test/store/`. Append `.lang` to each name.

| Accepted prefix | Next file | Required result |
|---|---|---|
| `base` | `unsafe` | `ARITH_ADD`. No early binding. |
| `base` | `broken-body` | `TYPE_MISMATCH` with the same declared type. |
| `base` | `wrong` | `TYPE_MISMATCH` at `amount`. |
| `base` | `bad` | `PATH_END` at `testQuote`, line 8, column 41. |
| `base`, `tight-contract` | `lower` | `PATH_END` at `boundedQuote`. |
| `base`, `tight-proof` | `good` | `PATH_END` at `checkedPair`. |
| `base`, `relink` | `good` | `quote` stays 6. Its dependency now follows `twin`. |
| `indexed` | `shrink` | `INDEX_RANGE` through `last -> Slot -> size`. |
| `indexed` | `same-index` | Same value, new key. Recheck five bodies. |
| `operands` | `wrong-right` | `TYPE_MISMATCH`, line 3, column 31. Follow `due -> fee`. |

In the fan-out check, bind `fan` to 3. Give each caller a distinct
`natAdd fan N` body. With one caller and with 512 callers,
`--stats rename fan basePrice` reported one restored object, one
binding, one event and two row writes. Ordered digests of the caller
bindings, objects, refs and links stayed fixed. The last caller
returned 4 and 515 respectively. Its slot named `basePrice`.

### Separate kit

`make check` passed 10 examples, nine parse refusals, 19 checker
refusals, 32 evaluations, 10 lowerings, 13 Wasm validations and
813 differential cases with no mismatch. Review and domain
regressions passed. The separate kit overflow probe still printed
`trap` with status 0 in both engines. Only its evaluator also
reported `EVAL_OVERFLOW`. The safe neighbor returned the largest
Nat in both. No model was run for S3.

## S2, 2026-12-18

[PIN](../PIN) gives the host tools. [KERNEL](KERNEL.md) states the
judgment and the finite bounds. The S1 results below are historical.

### Guest kernel

`make build check-engram` built the kernel with TinyCC, checked the
14 positive guest files and passed the strict C syntax check. The
full run also used [the manifest](../test/engram/expect.txt) and
compared actual observations. The make target alone runs no refusals.

Before implementation there was no Engram target. The first seven
positive files and 73 controls all missed the required result on
the kit. The kit accepted the unrestricted increment, intermediate
overflow and overflowing product. A kit parse error on a path did
not count as a refusal by the guest.

Further cases first exposed missing finite map enumeration, an
unchecked result size, incorrect reduction after substitution and
incomplete name checks. In particular, treating 2/2 and 1/1 as
different after applying a map had allowed a false empty domain.
The checker now reduces closed fractions again and requires evidence
of separation before eliminating an empty path domain. Duplicate
binders also fail in constant families and universe lines.

| Final run | Count | Required observation |
|---|---:|---|
| Positive check | 14 | Exit 0, exactly `ok` and a newline, empty stderr |
| Refusal by check | 112 | Exit 1 and the manifest code |
| Refusal by eval of sentinel | 112 | Same source refusal before evaluation |
| Work limit by check and eval | 2 | Exit 3 and `INCONCLUSIVE` |
| Values | 27 | Exit 0, exact value and newline, empty stderr |
| Invalid requests or inputs | 17 | Exit 2 and the expected diagnostic |

All 284 checks passed on TinyCC. A separate Clang build with address
and undefined behavior sanitizers passed the same checks. The full
observations matched byte for byte. No sanitizer diagnostic appeared.

To replay a manifest row, prefix its file with `test/engram/`. Run
`build/engram check FILE`. For each row other than `OK`, also run
`build/engram eval FILE sentinel`. Each such file includes a valid
definition of sentinel. Require empty stdout and the prefix
`engram: CODE:` on stderr for each expected diagnostic. Require the
status in the table. Treat a signal, a timeout or a cap as a test
failure. A trap with exit 0 also fails.

Examples of checked observations follow. Use
`build/engram eval test/engram/FILE NAME [ARGS...]`.

| File | Name and arguments | Expected result |
|---|---|---|
| weights.lang | `projected` | `(true, 1/2)` |
| weights.lang | `legalZero` | `(true, 0/1)` |
| weights.lang | `excluded` | `(false, 0/1)` |
| paths.lang | `switched` | `true` |
| families.lang | `after 1` | `3/4` |
| bounds.lang | `increment 18446744073709551614` | `18446744073709551615` |
| bounds.lang | `increment 18446744073709551615` | `ARG_RANGE`, exit 2 |

The suite also compares the complete 4095-node result, refuses the
next doubled tree and checks that proof bodies cannot hide traps.
It exercises reindexing, wrong endpoints, incompatible faces,
noninvertible maps, truncated evidence and directed order.
No test here proves the whole language sound.

### Independent kit arithmetic probe

The [S1 input](../probe/host.lang) is unchanged. Repeating
[the probe](../probe/CAPABILITY.md#4-nat-and-the-safety-counterexample)
gave `ok` at check. The Wasm build and validation succeeded. For
`increment 18446744073709551615` both the evaluator and the Wasm
harness printed `trap` and exited 0. Only the evaluator reported
`EVAL_OVERFLOW` on stderr. For 18446744073709551614 both printed
18446744073709551615 and exited 0 with empty stderr.

### Separate host gate

`make check` passed with the same counts as S1, including 813
differential cases with zero mismatches. Review and domain
regressions passed. This target runs the original kit checks.
No model server, loader or decoder test ran for S2.

## S1, 2026-12-18

[PIN](../PIN) identifies the tools and seed. The host sources, domain
and kit tests are unchanged. Two different checks matter here.

### Kit gate

`make check` passed with exit 0. It checks C syntax with Clang and
runs the TinyCC-built kit through `test/gate.sh`, `test/review.sh`
and `build/fronttool`.

| Check | Result |
|---|---|
| Examples | 10 checked, 0 failed |
| Refusals | 9 parse and 19 check |
| Evaluations | 32 checked |
| IR and Wasm | 10 lowered, 13 modules valid |
| Differential cases | 813, 0 mismatches |
| Gate failures | 0 |
| Review and domain regressions | Both passed |

This is the kit result. It does not establish safety of the guest
language or test the future decoder.

### Independent probes

[Reproduction steps and observations](../probe/CAPABILITY.md) cover
each of the following. They are separate from `make check`.

- The new guest inputs checked. The evaluator and Wasm agreed on
  scalar observations. Both printed `trap` for the increment at the
  largest Nat and exited 0. This is evidence of a gap for S2.
- The host checked and built generated programs with 100 and 1000
  definitions. Their last entries on 7 returned 107 and 1007.
- TinyCC built the standalone GGUF fixture writer. Clang checked it
  with C99, `-Wall`, `-Wextra` and `-Werror`. The seven variants
  matched all 108928 base tensor bytes.
- The stock GGUF reader listed all eight files. Five model loads
  produced the expected greedy token `b`. Each of the other three
  exited 1 with the specific 13 versus 12 tensor mismatch. This is
  a compatibility failure. A generic error would not count as that
  observation.
- The largest U8 array tested was 64 MiB. No maximum was determined.
  Ollama, the planned sampler and the policy for a stock export
  remain unverified.

The D9 oracle value in [SPEC](../SPEC.md) section 6.3 is a future
test. The one-token loader fixture does not exercise D9.

### Scope and hygiene

The design stays byte-identical to the seed. Its 27564 bytes have
SHA-256 `8b61ef2c93d64c8f85c96dd34c015d2372c1661721bb091f5265715c0c7b4991`.
The digest here is a file integrity check. Definition identity uses
the separate design choice in [PLAN](PLAN.md) section 1.
Check the staged diff with `git diff --cached --check` and inspect
the changed files for non-ASCII text and local paths.
`.gitattributes` turns the whitespace check off for the design file,
which is kept byte for byte. Keep generated models, binaries and
private run logs out of the repository.

## S0, 2026-12-18

The seed gate passed with the same counts. The design consists of
the 421-byte kit header, one newline and 27142 bytes of design text.
The seed contained no Engram compiler tests.
