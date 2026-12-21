# Frozen prediction and typed memory

S6, 2026-12-19. See [SPEC](../SPEC.md) sections 5 through 8.
These are finite judgments for D1 through D5. The
[base profile and semantic index](GGUF.md) stay at version 1.
The guest uses its own C code for every model evaluation.

## Try it

Use TinyCC, SQLite and the system math library. Pick unused paths.

```
make build
tcc -std=c99 -Wall -Werror -o build/fixture probe/fixture.c
build/fixture angled build/a.gguf
build/engram gguf tokens build/a.gguf "abc x!"
build/engram gguf forward build/a.gguf txt:t
build/engram gguf memory write build/a.gguf test/gguf/pick.lang aa build/p.gguf
build/engram gguf memory verify build/a.gguf test/gguf/pick.lang aa build/p.gguf
build/engram gguf memory rows build/a.gguf test/gguf/pick.lang aa build/p.gguf
build/engram gguf memory site build/a.gguf test/gguf/pick.lang aa build/p.gguf pick txt:
build/engram gguf memory lookup build/a.gguf test/gguf/pick.lang aa build/p.gguf pick txt: 2
```

The [source](../test/gguf/pick.lang) declares `pick : Bool`.
At empty history the query key has one nonzero entry, 1448 at index 0.
The five positions in `true` give the following observations.
Only the first two coordinates can be nonzero here.

| Prefix | Key | Next action | Cosine |
|---|---|---|---|
| empty | (1448,0) | 119 | 1 |
| t | (-1024,1024) | 117 | -1/sqrt(2) |
| tr | (-1448,0) | 120 | -1 |
| tru | (0,1448) | 104 | 0 |
| true | (1024,1024) | end | 1/sqrt(2) |

At k = 2 the votes are 1 for 119 and 1/2 for end. The empty
body still fails the program check. At k = 4 the scan also selects
`tru` and `t`. Neither adds mass.

## Commands

```
build/engram gguf tokens BASE TEXT
build/engram gguf forward BASE HISTORY [POSITION]
build/engram gguf memory write BASE FILE PROJECT NEW
build/engram gguf memory verify BASE FILE PROJECT PACK
build/engram gguf memory rows BASE FILE PROJECT PACK
build/engram gguf memory site BASE FILE PROJECT PACK NAME HISTORY
build/engram gguf memory lookup BASE FILE PROJECT PACK NAME HISTORY K [MORE...]
build/engram gguf memory list BASE FILE PROJECT PACK
build/engram gguf memory facts BASE FILE PROJECT PACK NAME
build/engram gguf memory value BASE FILE PROJECT PACK NAME
build/engram gguf memory eval BASE FILE PROJECT PACK NAME [ARGS...]
```

For a store, put `--db DB` before `gguf memory` and omit FILE.
Use a stable PROJECT of 1 to 63 ASCII letters, digits, underscores
or hyphens. It names the origin namespace. The caller supplies this
identity. The file cannot authenticate a project owner.
NEW must be unused. Each reader requires the expected base, world
and project. The last four commands give the same observations as
their S5 counterparts. The index-only commands keep their own format.

MORE is a sequence of up to three groups. Each is
`file PROJECT SOURCE PACK` or `db PROJECT DATABASE PACK`.
The first world supplies the query. All share BASE. For example,
add a second checked project with the opposite definition.

```
build/engram gguf memory write build/a.gguf test/gguf/changed.lang bb build/q.gguf
build/engram gguf memory lookup build/a.gguf test/gguf/pick.lang aa build/p.gguf pick txt: 2 file bb test/gguf/changed.lang build/q.gguf
```

Now both first positions score 1. Tokens 105 and 119 get one vote
each. The second place in the first bag no longer contributes.
A separate top-k in each bag would change the answer.

## T. Tokens and inputs

Require the checked `llama-f32-32x1-v1` profile. Use the exact
[tokenizer table](GGUF.md#f-file-and-model). These rules specify
the guest tokenizer for this profile.

- Text IDs are 3 through 263. ID 3 + u decodes to byte u for every
  u from 0 through 255. ID 259 decodes to one ASCII space.
  IDs 260 through 263 decode to the four distinct lowercase letters
  in table order. The fixture letters are a, b, c and x.
- To encode, prefer 259 and the four letter IDs. Use 3 + u for the
  other bytes. There is no extra space, merge or Unicode conversion.
  Scores are part of tokenizer identity. This rule uses no sampling.
- Unknown 0, BOS 1 and EOS 2 cannot occur in text. End is an action
  with its own tag. Use logit 2 for its score. Never append its ID
  or bytes to history.
- HISTORY is `txt:TEXT` or `ids:ID,ID,...`. Either list can be empty.
  Use positive decimal IDs with no leading zeros. An explicit ID
  can represent a zero byte. Retain the IDs even when two histories
  decode to the same bytes. On this fixture `txt:a` gives 260,
  while `ids:100` also decodes to a. Their embeddings can differ.

Start each prompt with BOS at position 0. Use at most 255 further
positions. Do not shift a window or silently truncate. `tokens` omits
BOS. `forward` adds BOS to HISTORY. Validate the input and evaluate
through POSITION, which defaults to the last token or BOS.
The trace prints nonzero vector entries by zero-based index to eight
decimal places. A bare vector name denotes all zeros. Key, total,
end mass and text mass ranges are integers. The displayed floats
do not define identity.

## S. A checked site

Start with the whole checked file or frozen store. A goal is the
body of one live binding. Keep its declared type and the obligation
to check the entire resulting program. Type definitions have goal
`Type 0`. A pin gives a checked declaration but no editable body.
Use file order or increasing binding ID. Skip pins as goals.
Reuse the S5 unit numbers and [scope records](GGUF.md).
For a file, expose only earlier bindings. For a store, take the
current bindings except the owner. Keep live reference slots even
when their targets have equal content keys. A pinned reference
inside a closure uses its content key.

Render the exact header `def NAME : SIGNATURE := ` with one trailing
space. Use the canonical syntax printer for both fields. Restore
the current name at every reference slot. Keep file binder names.
For stored terms spell a local at level i as `vi` with i in decimal.
If that name is taken, append an underscore and the first positive
decimal that makes it fresh. Normalize spacing, numerals and
parentheses. Ignore comments and original formatting. Include no
newline, previous declaration text or right context in the prompt.

The predictor reads BOS, the header IDs, then the actual history IDs.
The checker also retains the owner, unit, scope, history bytes, type
and constraints. These fields are available through `site`. Keep the
trailing ASCII letter, digit or underscore run as an unfinished
fragment. The report prints it and the decoded history in hex.
The next observation is at position `header length + history length`.
The remaining text budget is 255 minus that position.

A known alternative starts with a simple resolved type. The atoms
are Nat, Fin, Bool, Unit, Empty, Q, E, Key and Gram. Fixed products,
sums and arrows of simple types qualify. Read at most 16 completed
leading `fun (x : T) => ` binders in canonical spacing. Check the
domain against its resolved simple spelling or a visible type alias.
Respect shadowing. Require distinct legal local names. The local
telescope determines which names hide globals. Consume one arrow
per binder. The rest must be exactly the fragment. A partial
annotation, a zero byte, an unsupported type or a more complex prefix
can give unknown. A displayed type may then describe the last known
constraint. The full type and dependencies remain in the index.

Both known and unknown have the universal upper bound on possible
suffixes. A vote or an apparent name match cannot discharge a
constraint. Failure to close a prefix cannot eliminate its extensions.
Only the whole-program check establishes membership. See the
[filling judgment](DECODE.md#admissibility) and complete-word decoder.

## P. Frozen predictor

Resolve each of the twelve checked tensor names. Read finite F32
values exactly into binary64. Axis 0 is the input coordinate. A
matrix of GGUF shape (c,r) is r successive rows of c values.
Embeddings are 264 rows of width 32. Use row id for a token.
Output has 264 separate rows. Use four query and four key/value
heads of width eight, one block and 64 feed-forward channels.

Use round to nearest and the host math library. Do not enable fast
math. Sum in increasing index order from zero. Round a product before
adding it. Keep these operations separate even in a rotary pair.
All dots, weighted sums and residuals must stay finite. Reject
nonfinite input, an invalid denominator or an out-of-range result.
An exponential of a nonpositive value may underflow to zero.

For each position p, let x be its embedding. Use
`R(x,w)[i] = (x[i] / sqrt(dot(x,x)/32 + eps)) * w[i]`.
Use the exact F32 epsilon with bits 0x3727c5ac.

1. Apply R with `blk.0.attn_norm.weight`. Multiply that result
   separately by the Q, K and V matrices of block 0.
2. For each head rotate adjacent Q and K pairs j = 0,1,2,3
   by p divided by 1, 10, 100 and 1000 respectively, in radians.
   Send (a,b) to (a cos - b sin, a sin + b cos). Store rotated K
   and unrotated V. Start a fresh prefix for every prompt.
3. For positions i from 0 through p use
   `dot(Q[p],K[i]) / sqrt(8)` in that head. Subtract the maximum,
   exponentiate and sum. Divide each exponential by that sum.
   Sum these probabilities times V by increasing i. No later token
   contributes. Concatenate heads in order.
4. Multiply by `blk.0.attn_output.weight` and add x. Call this y.
   Apply R with `blk.0.ffn_norm.weight`. Project the result through
   the gate and up matrices. For a gate g use z = exp(-abs(g)).
   SiLU is g/(1+z) when g >= 0 and (g*z)/(1+z) otherwise.
   Multiply SiLU by up coordinatewise. Apply the down matrix and
   add y. Call the result r.
5. At the observation point take `h = R(r,output_norm.weight)`.
   This is the key input. Compute all logits as `output.weight * h`.
   Ignore logits 0 and 1 when normalizing the actions.

For logits 2 through 263 subtract their maximum. Multiply each
exponential by 16777216. Round to nearest integer with halves up.
Store a total in U64. A maximum contributes 16777216. All 262
actions together contribute at most 4395630592. Divide each mass
by this positive sum exactly. The mass fractions define the forecast.
No prior, interpolation or sampling is applied here.

## K. Integer keys

Use dimension 32, scale 256 and ties away from zero. Take the sign
of h[i]. Multiply its magnitude by 256, split into whole and fractional
parts, and increase the whole part at a fraction of at least 1/2.
Restore the sign. Refuse magnitudes above 8191. Check the range
before integer conversion. Never clip. An all-zero result is absent.
All exact laws and votes refer to these rounded vectors.

The feature identity binds the base, tokenizer, prompt, forward rule,
observation point, dimension, scale, rounding and range. Reproduce
the same numeric environment for exact replay. Different math libraries
can disagree in the last bit. Replay checks the binary values on
every recorded prefix and refuses any change to the commitments.

## M. Checked occurrences

Require a checked world. Each live body of L encoded bytes contributes
L + 1 ordered rows. Row i for that owner sees the header and the first
i body IDs. Observe before consuming the label. At i < L the label
is the next token. At i = L it is end. An origin is the project,
S5 revision, binding ID and prefix length. Count the origin once.
Two equal keys, equal definitions or equal labels can have different
origins. All those occurrences count. Keep absent keys in the
provenance table. Omit them from the vector tensor and the scan.

For each goal require `1 + header length + L <= 256`. Sum those
position counts over the goals. Use at most 8192 positions and
4096 occurrence rows, including absent rows. Both bounds are
inclusive. The S5 file, checker, arena and work bounds also apply.
The predictor uses one causal cache per prompt. It does not rerun
the whole prefix for each row.

## G. One Gram law

Let d be the dimension. Use a power of two n >= d. The model uses
n = 32. In Z[X]/(X^n + 1), put coordinate i at degree i and pad
with zeros. Star substitutes the inverse of X. It fixes 1 and sends
positive degree j to minus X^(n-j). A product degree at least n
wraps once and changes sign. Thus the constant term of X^i times
star(X^j) is 1 if i = j and zero otherwise. This also covers n = 1.

[gram.lang](../test/engram/gram.lang) checks the following law.

```
def gramPath : (x : Key 32) -> (y : Key 32) ->
  Path Gram (gram 32 x y) (Gram.direct x y) :=
  fun (x : Key 32) => fun (y : Key 32) => refl
```

For open keys the checker evaluates the constant-term rule on all
basis pairs. The direct endpoint uses equality of indices instead.
For an unsigned coordinate u = x + 8191 and v = y + 8191, sum
uv + 8191^2 on the positive side and 8191(u+v) on the negative
side. Use a bias of 2146959392 on the signed dot. The sum of each
square is nonnegative without bias. Subtraction on these totals is
exact. Freshen the inner key binder before substituting the outer key.
This rule does not allow varying class assumptions.

For concrete keys compute all coefficients of the three products.
Compare their constant terms with three direct sums. The result is
the signed dot m and the two positive squared norms a and b. Every
coefficient has at most d terms. Each magnitude is at most
32 * 8191^2 = 2146959392, below 2^31. Products of two such numbers
fit 62 bits. There is no modular route. Any such route would first
have to prove exact signed reconstruction.

## L. Exact lookup

Verify all packages first. Require identical feature identities.
Use one revision per project. Ignore a duplicate, fully verified
snapshot of that project. Reject a conflicting revision. Check the
combined size before filtering. Allow at most 4096 distinct present
origins. A row is eligible when both alternatives are known and the
resolved root types, local counts and residual required types agree.
For these fixed arrows the root and count determine the telescope.
Binder spellings and fragment lengths need not match. This policy
only affects votes.

Scan the combined eligible bag. Rank positives ahead of zero and
zero ahead of negatives. Compare positive pairs by the integers

```
m1^2 * a2 * b2    and    m2^2 * a1 * b1
```

Reverse the comparison for negatives. All zeros tie. Four U32 limbs
suffice for products of at most 124 bits. Each multiply with carry
stays below 2^63. Sort stably.
Input order breaks display ties only. Select every row with strictly
fewer than k better rows. A large k selects all. At k = 0, without
a query key or with no eligible rows, return zero counts.

Each selected row contributes `max(0,m)^2 / (a*b)` to its action.
The scan uses no real square root. Keep the common query norm a
outside each sum of m^2/b. Split off the whole part of each positive
term. Reduce its remainder by the GCD. For reduced N/D and r/b set
g = gcd(D,b). Form N(b/g) + r(D/g) over (D/g)b. Only a factor of g
can cancel. Finally cancel against a before multiplying the remaining
denominator by a. All operations use nonnegative integers. In radix
10^9, two limbs per selected row for this action plus five suffice.
Each denominator factor needs at most two limbs. The unreduced sum
is bounded by the product of these factors times 4096 times a.
Check exact divisions, storage and guest narrowing. Print only
nonzero counts. Report all selected rows, even those with zero vote.

`lookup` reports the present, eligible and selected counts.
A selected line gives project, owner, name, prefix length, m, a, b
and the reduced weight. Votes use ascending text IDs then end.
Each K is a nonnegative decimal Nat. A resource cutoff supplies
no counts and no evidence of absence.

## Guest laws and examples

Use `build/engram check FILE` for the complete laws. Small examples
use a finite vocabulary with room for end in the 64-row table.
The dimensions and extents below must be closed.

| Form | Judgment |
|---|---|
| `Z` | Sum of Fin 2146959393 and Fin 2146959392. The left payload is nonnegative. The right payload j denotes -(j+1). |
| `Key d` | d from 1 through 32. Pack a closed function from Fin d to Z. Check range and positive norm. |
| `Key.round d s f` | f maps Fin d to Sum Q Q. Left and right give the two signs. Reduced limbs are at most 2^32. Denominators are powers of two. Use scale s from 1 through 65536. Return Sum Unit (Key d), with left for absence. |
| `Gram` | Pack a Z and two positive Nats at most 2146959392. The type is the product in D4. Key products establish the cosine bound. |
| `gram n x y`, `Gram.direct x y` | Same Key d inputs. The first checks a power of two n from d through 64. The second observes the direct D4 endpoint. |
| `kernel g` | Exact reduced Q for a closed Gram triple. |
| `Origin` | Project, revision and occurrence, each a Fin 65536, paired to the right. |
| `Descriptor` | A pair of Fin 64 and Bool. The first names a shared interface. The second says it is known. Only known equal descriptors match. |
| `Example d v` | Origin, Descriptor, Key d and A (Fin v), paired to the right. Use 1 through 63 text IDs in the toy vocabulary. End has its own tag. |
| `Memory d v` | Pack zero through 32 closed examples. Sort by origin. Reject two revisions of one project or conflicting facts for one origin. |
| `lookup k bag site key` | Closed inputs, optional key as Sum Unit (Key d). Use the smallest power of two at least d. The result `Counts v` maps A (Fin v) to Q. Refuse a reduced limb beyond Nat. |

The dyadic rounding products are exact in binary64. Their numerator
has at most 49 bits. These forms observe the D3 and D4 objects.
They add no general foreign or unchecked operation. See
[rounding](../test/engram/rounding.lang), [votes](../test/engram/votes.lang)
and [memory](../test/engram/memory.lang). At k = 2 the D9 example
has one exact neighbor and two tied neighbors. Its path over
`Counts 3` gives f, g and log votes 1, 1/2 and 1/2, and zero for end.
The [full example](DECODE.md#the-d9-oracle) adds both argument
tokens, checks the mixture and scores complete calls.

## Wire format

Keep all base metadata in order. Next come the eleven S5 index fields
and exactly the nineteen fields below, in this order. Prefix each
suffix with `engram.memory.`. Use GGUF v3 little endian. Bytes means
a GGUF array of U8. Strings in this table are GGUF strings.

| Suffix | Kind | Value |
|---|---|---|
| schema | U32 | 1 |
| project | String | Expected project ID |
| revision | Bytes | 64-byte S5 revision |
| space | Bytes | 64-byte feature digest |
| render | String | `rhs-v1,live-slots,bos=1,byte+3,prefer-tail,right=none,context=256` |
| forward | String | `llama-f32-32x1-v1,f64-rn-separate-v1,rope=10000,mass=16777216,eos=2` |
| layer | String | `last.output_norm` |
| dimension | U32 | 32 |
| scale | U32 | 256 |
| round | String | `nearest-half-away` |
| limit | U32 | 8191 |
| ring | U32 | 32 |
| policy | String | `live-v1,typed-prefix,one-revision,exact-scan,all-boundary-ties` |
| count | U32 | All rows, including absent keys |
| present | U32 | Number of positive norms |
| tensor | String | `engram.memory.keys` when present is positive, otherwise `none` |
| goals | Bytes | Ordered live goals |
| rows | Bytes | All occurrences in owner and prefix order |
| scan | Bytes | Row IDs in key slot order |

Inside the arrays use little-endian U32 unless specified. Text and
variable records each start with their byte length, excluding that
length word. Digests are raw SHA3-512 bytes. Each table starts with
its item count.

- Each goal is a variable record. Write the binding ID, unit number,
  scope limit, one-based first row, number of rows and header text.
  Join the binding to the S5 tables for its signature, obligations,
  references and scope. The preceding labels of that goal recover the
  history. A label cannot influence its own forecast.
- Each row has 100 bytes. Write the binding ID, zero-based prefix
  length, known bit, completed local count, fragment byte count,
  action tag, token ID, key slot and squared norm. Follow these nine
  words with the forecast digest. Tag 0 requires a text ID. Tag 1
  requires zero payload and marks end. An absent key has slot and
  norm zero. Otherwise slots run from 1 through present.
- The scan contains one one-based row number per slot. It skips
  absent keys. No duplicates, permutations or gaps in slots are valid.

The space digest covers the following concatenation. Use length-framed
text, raw digests and U32 numbers in this order.

```
"engram.feature", 1, base digest, tokenizer digest,
render, forward, layer, dimension, scale, round, limit
```

The forecast digest covers the position and input ID, followed by
32 hidden entries and all 264 logits in index order. Use the exact
binary64 bits in little-endian U64. Then write 262 U32 masses in order
from logit 2 through 263, followed by the U64 total. The frame is
3432 bytes. This binds the observed output. The [execution proof](PROOFS.md)
checks the actual C computation on the listed generated fixtures.
Other model statements depend on the committed predictor outputs.

Keep the 12 original descriptors. For a positive present count append
one descriptor named `engram.memory.keys`, rank 2, axes (32,present),
type I32 (26). Its relative offset is the entire padded base data size.
Align the new data start as in the base. Copy all original tensor bytes
including padding. Write 32 little-endian two's complement I32 values
per slot, coordinate 0 first. A slot takes 128 bytes. When present is
zero append neither descriptor nor data.

## Acceptance and publication

Apply the [S5 checks](GGUF.md#a-acceptance-and-publication) and the
16 MiB file limit. Allow only the declared additions. Recompute all
identities, goals, actions, observations and vectors from the expected
inputs. Decode the rows, scan and signed coordinates. Check slot order,
range, positive norms, absent markers and every byte. No unverified
table enters lookup. Finish and close a private file. Reopen it and
repeat verification before publishing by hard link under a new name.
Use a trusted local directory and stable inputs.

A stale revision, malformed file or nonfinite number is an input error.
A false guest law is a guest refusal. A resource cutoff is inconclusive.
See [validation](VALIDATION.md). The [S7 decoder](DECODE.md) verifies
this schema before using a bag. Its own package has a further 28 fields.
[Native and sidecar](TARGETS.md) append nine fields to that layout.
They also carry each additional project's nonempty key tensor.
The consumer reconstructs every world and reads the exact coordinates
before selecting over the union. Keep all selected ties even when the
same label occurs several times. The sidecar binds the full base.
The stock loader rejected extra tensors. Keep the four
[target contracts](../SPEC.md#7-targets-and-instance-encoding), the
mandatory stock warning and law marker, and a byte-identical sidecar
base. Never silently downgrade an exact request.

The [Ollama bundle](BUNDLES.md) preserves the native tensor bytes
and the observation commitments for every input. HTTP transport
does not change the forecast. The stock compiler
renders headers and visible kinds from the index alone. It never
constructs rows or consults key tensors.
