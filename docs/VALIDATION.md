# Validation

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
