# Exact reference decoder

S7, 2026-12-19. Every build of `build/engram` includes this oracle.
It gives a finite distribution when conditioning is possible. It
also distinguishes two reasons that no distribution exists. See
[SPEC](../SPEC.md) sections 6 and 7 for the equations and targets.

## The D9 oracle

Run `build/engram eval test/engram/d9.lang answer`.
Expect `((true, 2/5), (1/4, (3/4, 0/1)))`.

The [guest example](../test/engram/d9.lang) has five text tokens.
In order they are `f`, `g`, `log`, `(0)`, `("")`. Each argument list
is one token. The only integer and string arguments have distinct
singleton types. The call judgment checks argument and result.
Both Boolean values pass. A Unit result fails. The 31 words of
length at most two contain exactly two accepted calls.

Use the S6 [Gram rule and scan](MEMORY.md) at dimension and ring
size two. Query (1,0) with k = 2. The occurrences are independent.
Both tied rows have only one strictly better row. Each name gets
one unit of prior mass from alpha = 3 and base probability 1/3.

| Name | Key | Gram | Vote | Mixed | Child Z | Branch mass | Conditional |
|---|---|---|---|---|---|---|---|
| f | (1,0) | (1,1,1) | 1 | 4/10 | 1/4 | 1/10 | 1/4 |
| g | (1,1) | (1,1,2) | 1/2 | 3/10 | 1 | 3/10 | 3/4 |
| log | (1,-1) | (1,1,2) | 1/2 | 3/10 | 0 | 0 | 0 |

After f the two arguments have probabilities 1/4 and 3/4.
After g the string is certain. Neither argument makes log return
Bool. End after the argument has probability one. The accepted
words have weights 1/10 and 3/10. The path compares the full
series with an independent construction from those two words.
The [local mask](../test/engram/reject/local-mask.lang) predicts
4/7 and 3/7. It fails with PATH_END.

## Commands

The [fixture tokenizer](MEMORY.md) has 261 text IDs. Use the
[README example](../README.md#commands) to make a base and memory.
The following forms take a checked file. For a store put `--db DB`
before `gguf` and omit FILE.

```
build/engram gguf decode accept BASE FILE NAME HISTORY
build/engram gguf decode mix BASE FILE ID MEMORY NAME HISTORY K N/D [MORE...]
build/engram gguf decode oracle BASE FILE ID MEMORY NAME HISTORY B K N/D [MORE...]
build/engram gguf decode audit BASE FILE ID MEMORY NAME HISTORY B K N/D [MORE...]
build/engram gguf decode write BASE FILE ID NEW NAME HISTORY B K N/D [MORE...]
build/engram gguf decode verify BASE FILE ID PACK NAME HISTORY B K N/D [MORE...]
build/engram gguf decode step BASE FILE ID PACK NAME HISTORY B K N/D [MORE...]
```

- ID is the S6 project. NAME selects a live definition body. Use
  `txt:TEXT` for the canonical encoding or `ids:ID,ID,...` for actual
  text IDs 3 through 263. Both lists can be empty. End is separate.
- B is the total number of text actions allowed. K is a nonnegative
  Nat. N and D are positive decimal Nat limbs without leading zeros.
  Supply both. The writer reduces their ratio.
- MEMORY is an S6 package for this base, project and world. MORE
  defaults to this bag alone. Supply `none` to use zero evidence.
  Otherwise add up to three S6 groups of the form
  `file PROJECT SOURCE MEMORY` or `db PROJECT DATABASE MEMORY`.
  All inputs must verify, even duplicates. Keep extra files for replay.
- `accept` reports `accept` or `reject CODE` for this exact filling.
  Both are completed judgments. `mix` shows base, vote and mixed
  probability. Ranges are inclusive runs of identical observations.
  `oracle` uses causal prefix sharing. `audit` replays each prompt.
- NEW must be unused. `write` builds the primary memory from the
  checked input. PACK is an S7 package. `verify` recomputes the law.
  `step` does the same and prints it. The S7 readers `rows` and `list`
  use the arguments of `step`. For `facts` and `value` append
  `-- BINDING`. For `eval` append `-- BINDING [ARGS...]`.
  These readers observe the original checked program.

Try a lookup at the type alias `Impossible` in
[ineligible.lang](../test/gguf/ineligible.lang). The site is unknown.
The prefix `Boo` at B = 4 still has [one solution](../test/gguf/type.step).
In [hole.lang](../test/gguf/hole.lang), replacing `chosen` by `log`
fails. At B = 5 the prefix `log` extends to `login`.

```
build/engram gguf decode accept build/base.gguf test/gguf/hole.lang chosen txt:log
build/engram gguf decode accept build/base.gguf test/gguf/hole.lang chosen txt:login
build/engram gguf memory write build/base.gguf test/gguf/hole.lang aa build/hole.gguf
build/engram gguf decode oracle build/base.gguf test/gguf/hole.lang aa build/hole.gguf chosen txt:log 5 0 3/1 none
```

The [last result](../test/gguf/login.step) has 68383 nodes. The
suffix IDs 108 and 113 give bytes `696e` for `in`. The raw mass is
`(7333/4011065)^3`. The two further letters and end all contribute.

## Admissibility

A query starts from a checked [file](GGUF.md) or [store](STORE.md).
S6 assigns a goal to each live declaration. Its owner, unit, scope
limit, name, header and checked object identify a body within this
revision. Aliases and proofs can also have holes. Pins cannot.
A filling consists of the decoded bytes of the history and a suffix.
End adds no source byte. Reject NUL before entering the lexer.

[Plug](../src/engram/hole.c) has two representations.

- For a file, keep the byte span from the first through the last
  token of the body, including grouping parentheses. Replace that
  span. Parse the whole file. The new expression must stay in the
  replacement. Check every declaration's name and start offset,
  shifting the untouched suffix by exactly the size change. This
  catches token merges, injected definitions and comments which
  swallow a neighbor. Check the resulting definitions in order.
- For a store, parse one header and body. Keep the same signature
  and type dependency slots. Resolve the new body in the checked
  overlay. Replay each unchanged live caller with its actual binding
  slots, including repetitions. Rebuild all live objects and check
  each declaration after its dependencies. An active slot detects
  cycles. Replay a pin by immutable content key with its own closure.
  This allows an independent later binding in the overlay. The file
  rule requires a preceding binding. Discard the graph after the check.

In both cases check scopes, bound names, aliases, types,
terms, output contracts and proofs. A candidate has its own arena
mark. Restore the checked definitions and diagnostic state on either
decision. No candidate issues SQL or publishes a file.

The compiler upper bound U is constant true. Thus every legal
completion starts in U. For any text t the derivative of U is
again true, hence contained in the bound after t. Both D2
inclusions follow for every suffix. Explore every child through B.
Only check membership at end. A type hint, a vote, an unknown
site, a failed close and a zero incoming edge all leave the child
search intact.

## Forecasts

Use the [S6 prompt and observations](MEMORY.md). Start at BOS.
Follow with the canonical header through the space after `:=`
and the exact IDs already supplied. No right context is available.
Observe the last hidden vector after output normalization and all
committed logits and rounded masses. Use the optional rounded key.
End takes logit 2. The prediction never sees the candidate action.

Use the same eligibility judgment and signed Gram comparison.
Verify every bag. Deduplicate project origins at a single revision.
Select once over the union of eligible occurrences and keep boundary
ties. Distinct occurrences can contribute identical votes. Absence,
k = 0 or no eligible evidence gives the original model distribution.
For base b, votes v and positive alpha compute once over all actions

```
p(a) = (alpha * b(a) + v(a)) / (alpha + sum v).
```

The sum of the numerators is the denominator. At the budget
boundary only the end probability is needed. It still uses the
full base normalization and every vote. Never condition the prior
on a mask or add the votes a second time.

## The finite word sum

At a node h write C for existence of a legal suffix and Z for its
total weight. A coefficient in E records both observations.
`(false,0)` excludes a word. `(true,0)` includes it with zero mass.
The empty suffix contributes `gate(accept(h)) * score(p_h(end))`.
A text action t consumes one unit of budget. It scales the child's
mass by `p_h(t)` and preserves the child's legality.

[The fold](../src/engram/law.c) works from leaves to root. At a
leaf every text branch is excluded. Inductively every longer word
belongs to one child by its first token. The empty word is disjoint
from those children. Disjoin their legality bits and add their
masses. This partitions all words and counts no proof twice.

A second calculation starts at every possible end exactly once.
Walk back toward the root. Multiply the end coefficient by each
incoming text factor. Add each suffix product to its ancestor
and the corresponding first-action group. Use no child totals.
Require equality in E for every total and branch in the fold.

| C | Z | Result |
|---|---|---|
| false | 0 | `no legal completion` |
| true | 0 | `legal but unsupported` |
| true | positive | `certified` |

Positive mass at an illegal node is an internal failure. Live consists
of every legal branch, including those with zero mass. Only in the
last row divide each branch mass m by Z. Check every `Z*q = m`
and that the sum of q is one. Rejected branches have zero extension.
At a positive text branch the child has positive total. Its total
cancels between successive choices. A completed path therefore has
weight equal to its original product divided by the root Z.
A zero branch contributes zero. Multiply actual successive choices
including end and check this equation for every word. Also check
normalization. No randomness is needed for these observations.

Read a `live`, `word` or `text` line as raw weight followed, only
when certified, by conditional probability. Word labels are suffix
ID lists. Text labels are hex bytes followed by a count of histories.
A dash denotes the empty suffix. Sum each group only after prediction
and normalization. Recheck its mass equation and both grand totals.
For example, [these two aliases](../test/gguf/aliases.step) include
IDs 100 and 260. Both decode to byte 61 in hex. They contribute
different weights to that text.

## Residuals and sharing

Let rho(h) be the product of the text probabilities used to reach h.
It excludes end. Within budget the weighted derivative at h is
`rho(h) star R(h, B - len(h))`. This holds pointwise by splitting
the complete product at h. `step` shows rho, the derivative's total
mass and the fresh Z. A forced prefix uses the fresh law even at
rho = 0. Compare [unsupported](../test/gguf/unsupported.step) with
[forced](../test/gguf/forced.step). The forced completion has end
probability 1/262 before conditioning and 1 after conditioning.
A history longer than B has no admissible suffix.

[The walk](../src/engram/oracle.c) shares only the causal attention
rows on the current stack. A frame belongs to one checked world,
goal, base, tokenizer, memory selection, policy, budget and exact
ID prefix. BOS and the header precede those IDs. The forward pass
reads only rows at or before its current position. Keep the common
prefix, overwrite the next row for the new sibling and ignore all
deeper rows. By induction the visible rows match a fresh replay.
No table crosses a request. `audit` reconstructs BOS, the header
and the entire ID prefix at each observation. Compare both digests
as well as every reported branch, word and text.

## Guest observations

The closed guest operations in
[decoder_guest.c](../src/engram/decoder_guest.c) use existing
[finite types](KERNEL.md). Write G for a finite alphabet, X for
the finite state type, A for `A G` and P for `A -> Q`.

| Form | Judgment |
|---|---|
| `mix alpha b v` | Positive Q, normalized P and counts P give normalized P. |
| `words machine seed` | Check the seed in X. Check every machine row in `Prod Bool (Prod P (G -> X))`. Build the annotated `Series G B`. |
| `tot s` | Sum the bounded coefficients of s in E. |
| `step s` | Return `Prod (A -> E) (Sum Unit (Sum Unit P))`. The first projection is the full branch table. |
| `emit s` | Require positive Z. Return the same series type with normalized masses and unchanged legality. |

The machine's Bool decides a complete word. Its left-to-right product
includes end. This fuses the D5 generator with the gate. The finite
step report uses tags for the three checked outcomes in table order.
Only the third carries a function. Its domain extends Live by zero.
The guest [case laws](../test/engram/decode.lang) check impossibility,
legal zero and a positive certificate. The [transport laws](../test/engram/decode-paths.lang)
give a dependent path on Live with the scaling evidence. They also
check the observation square at every state. A state equivalence
preserves the predictor inputs. Transport of truncated evidence
preserves the measure of each solution, 1/6 or 1/12 in that example.
Changing the predictor can keep the support while breaking
[the series path](../test/engram/reject/predictor-drift.lang).

Keep the [S4 bounds](CELLS.md) of 63 words plus a dead row. Leave
one of the 64 action rows for end. Include the empty alphabet.
The guest alphabet and machine are independent of the GGUF profile.

## Wire format

Decode schema 1 follows the eleven [index](GGUF.md) and nineteen
[memory](MEMORY.md#wire-format) fields in little-endian GGUF v3.
The base metadata and model tensors keep their exact bytes. Keep
the primary S6 rows and optional I32 tensor even with `none`.
For extra bags bind their identities and use the external checked
S6 packages. No new tensor is needed.

The table gives the 28 fields in wire order. Prefix every name with
`engram.decode.`. Digest means an array of 64 U8 values containing
a SHA3-512 digest. Bytes means a GGUF array of U8. Within byte
records a word is U32. Text has a word length followed by that many
bytes. A key occupies 64 bytes.

| Field | Type | Value |
|---|---|---|
| `schema` | U32 | 1 |
| `law` | String | `exact-complete-words-v1` |
| `compiler` | String | `engram.finite.s7.definition.1.index.1.memory.1` |
| `base`, `tokenizer` | Digest each | S5 base and tokenizer identities |
| `program`, `revision` | Digest each | S5 checked program and world |
| `space` | Digest | S6 feature space |
| `bags` | Bytes | Selected bag records |
| `goal` | Bytes | One checked declaration body |
| `history` | Bytes | Count and exact text IDs as words |
| `budget` | U32 | Total B |
| `k` | U64 | Exact top-k parameter |
| `alpha.numerator`, `alpha.denominator` | U64 each | Reduced positive prior |
| `dimension`, `ring` | U32 each | 32 and 32 |
| `representation` | String | `Z[X]/(X^32+1),ascending,star=inverse,ct` |
| `kernel` | String | `max(0,dot)^2/(norm2.x*norm2.y)` |
| `ties` | String | `strictly-fewer-than-k-better` |
| `eligibility` | String | `known,same-root,locals,required-type` |
| `provenance` | String | `one-revision,distinct-origins,union-before-scan` |
| `prompt` | String | `memory.1,bos,header,history-ids,right=none,last.output_norm` |
| `admissibility` | String | `body-v1,universal,exact-whole-program-at-end` |
| `actions` | String | `text=3..263,end=tagged-logit-2,mix-once,score-end,fresh-residual` |
| `bounds` | String | `context=256,remaining=2,limb-bits=1024,check-work=64000000` |
| `observations` | Digest | Predictor and vote trace |
| `oracle` | Digest | Exact residual and answer trace |

The bags record starts with a word count. In order of first
occurrence, append each project text, revision key and four digests.
These cover the S6 goals, rows, scan and vector byte strings.
The goal record gives the owner, unit and scope limit as words.
Follow with the object key, name text and header text.

The [encoder](../src/engram/decode_file.c) rebuilds every field.
See [oracle.c](../src/engram/oracle.c) for the trace order. Encode
an unsigned integer by a word count and its little-endian base
2^32 digits. Zero has count zero. A rational encodes two such
integers in numerator then denominator order. A coefficient
encodes one legality word and a rational. All other trace counts,
flags, indices and IDs are words.

- For observations start with BOS, header length and header IDs.
  Visit proper prefixes of the forced history in order. Then visit
  the residual in preorder with increasing text IDs. An over-budget
  history has no residual observations. At each point append history
  length, IDs, the S6 forecast digest, site known flag, local count
  and fragment length. Append positive votes in action order as
  index and rational. End has index 0. Text ID t has index t - 2.
  The list stops at index 262.
- For the oracle append rho and the vertex count. In breadth order
  append close, total and complete-word coefficients, then emitted
  probability. For each non-root append incoming probability, branch
  coefficient and conditional choice. Append the end choice for
  every vertex. Use zero choice slots at unsupported nodes.
  Finally append each occupied byte group in breadth order as
  index, history count, coefficient and emitted probability.
  The byte root is 0. Appending byte b to i gives 256*i + 1 + b.

The reader takes the expected request from the caller. It checks
the base, world, dependencies, instances and every S6 observation.
It compares field names, types, lengths, order and bytes. It runs
the oracle again to verify the last two fields. The earlier readers
refuse this extension. The writer reopens a private file before
publishing a new hard link. Use a trusted directory and stable inputs.
The reader provides replay against those inputs. It gives no
authentication or remote attestation.

## Limits and failure

- Keep the S5 file limits and S6 memory limits. Require B in 0..255.
  Both the forced history and the budget must fit the 256 positions
  with BOS and the header. Permit at most two remaining actions.
  The node bound is 1 + 261 + 261^2 = 68383. The corresponding
  byte table has at most 65793 positions.
- Use the [kernel limits](KERNEL.md) per candidate. Across candidate
  checks allow 64000000 charges per oracle walk. Ordinary checking
  and decoding also have the guest work and arena limits.
- [Exact arithmetic](../src/engram/exact.c) reduces every fraction.
  Check Nat addition and multiplication before the fast path.
  The wider path uses 32 digits of 32 bits for each limb. A product
  of two digits plus one digit and a carry fits 64 bits. Check
  the minimum product length and any final carry before extending.
  Cancel cross factors before multiplication. Use the common
  denominator factor before adding. Check divisors, exact divisions
  and every intermediate. Even a small result can require an
  intermediate beyond the limit. Guest Q still requires Nat limbs.
- Exit 0 means a completed operation. Exit 1 is a guest refusal.
  Exit 2 covers invalid requests, stale inputs, package errors and
  failed publication. Exit 3 is INCONCLUSIVE. A decoder arithmetic
  refusal, cutoff, missing output, crash or timeout gives no D7 case.
  Never substitute a local mask.

An arithmetic or checker bound during a candidate check aborts the
whole walk with exit 3. For example, a 4097-step fold exceeds the
kernel limit. Counting it as an illegal branch could change Z.

The [native adapter and sidecar](TARGETS.md) retain this oracle.
They check the request digest even when changing k would select the
same rows. The sampler consumes exact binary choices. The
[proxy](BUNDLES.md) returns the entire report with the suffix.
The stock grammar reuses whole-program membership. It ignores mass,
including zero likelihood for the supplied history. The stock law
makes no assertion about the exact distribution. Keep the
[target contracts](../SPEC.md#7-targets-and-instance-encoding).
The stock loader probe refused an extra key tensor.
[Execution proofs](PROOFS.md) check the exact residual, complete
draws and C forward computation on the listed fixtures. Other
model statements depend on the committed observations.
