# Finite execution proofs

S10 checks a public computation. The verifier specializes the finite
language rules to the supplied instance. It also checks a transparent
zero-knowledge FRI STARK for the arithmetic constraints of that run.
Both checks are required. Verification repeats work. There is no
succinct verifier, secret-model service or trusted setup.

Read [the kernel](KERNEL.md), [stores](STORE.md), [the index](GGUF.md),
[memory](MEMORY.md), [D7](DECODE.md), [targets](TARGETS.md) and
[directories](BUNDLES.md) for the input judgments. The proof adds
no type former, axiom, oracle token or operation to the language.

## Commands

Use `build/engram`. The exact decoder and the C forward pass are
linked into both guest executables. No prover, network or model
service runs inside a guest program. A portable check needs only
the verifier, its host libraries and the public files and arguments.

```
proof claim ROLE RECEIPT INPUT [POSITION] REPORT
proof prove ROLE [BASE] MEMBER RECEIPT INPUT [POSITION] REPORT CLAIM NEW
proof verify ROLE [BASE] MEMBER RECEIPT INPUT [POSITION] REPORT CLAIM PROOF
proof current ROLE INPUT REPORT CLAIM PROOF [PROXY] BASE FILE ID MEMBER NAME HISTORY B [K N/D MORE...]
--db DB proof current ROLE INPUT REPORT CLAIM PROOF [PROXY] BASE ID MEMBER NAME HISTORY B [K N/D MORE...]
```

- `native` uses an augmented GGUF. `sidecar` takes the original BASE
  before the sidecar MEMBER in prove and verify. Use the independent
  S8 receipt. Both roles use the S8 ordered request.
- `ollama` takes the complete three-member S9 directory and its
  role-specific receipt. Current needs the supplied PROXY too.
  The statement concerns the exact sampler in the bundle. The HTTP
  framing, response and the installed proxy still need their S9
  checks. No daemon or transport behavior follows from a proof.
- For those three roles INPUT is up to 4096 binary digits or `-`
  for no bits. Keep every digit including any unused tail. Use the
  complete S8 replay stdout as REPORT, including the last newline.
  Give K, the prior N/D and the same ordered extra inputs as on write.
  The frozen request also permits the S8 empty-memory selection.
- The `given-native`, `given-sidecar` and `given-ollama` roles
  have the same argument order. They require a base outside the
  fixture list below. Their prediction inputs are conditional.
- `stock` takes the five-member directory and S9 stock receipt. INPUT
  is a proposed suffix, using `ids:` or `txt:`. REPORT is the exact
  stdout of stock accept, including a possible `reject CODE` line.
  Current ends at B. No D7 law, vote, random draw, forward proof or
  grammar-only acceptance follows.
- `forward` takes a fixture GGUF as MEMBER and its full SHA3-512 as
  RECEIPT. INPUT is the history. Only this role has POSITION. Use
  canonical decimal in the inclusive range from 0 (BOS) to the ID
  count. Supply the full `gguf forward MEMBER INPUT POSITION` stdout.
  There is no current form. Even a change after POSITION changes
  the public input.

Obtain the receipt and expected result independently of the proof.
For example, prepare an expected sample from the reference step and
a checked tape trace. The claim command needs neither MEMBER nor
PROOF. It encodes a statement. It grants no judgment. Check CLAIM
against a value fixed by the verifier. A receipt supplied by the
prover alone has no authority to select a program or a revision.

Current rebuilds the receipt from the given authoring arguments and
checks the same proof against it. It checks the actual member too.
Run current again after a change. Portable verification fixes an
earlier snapshot. It says nothing about a later store transaction.
A portable store carries a checked graph and a history commitment.
It does not carry the original SQL log. Checking that commitment
against the log requires the live store.

Success for prove, verify and current is status 0, exactly `ok` and
a newline on stdout, and empty stderr. Claim gives 128 lowercase hex
digits and a newline. Check the complete streams and the process
status. Status 1 is a guest refusal. Status 2 includes malformed,
unreadable and inconsistent public data or proofs. Status 3 is
inconclusive. No partial output, limit, timeout or signal is a
certificate. A valid proof of no completion, no support or a stock
rejection is a successful judgment with that public result.

### Small example

After `make build`, use fresh names. Generate the asymmetric base
with the checked fixture writer in [memory](MEMORY.md). Put it at
`build/asym.gguf`. Let BASE be the SHA3-512 hex of the entire file.
Use the first command to check the expected CLAIM. Compare BASE
with the asymmetric pin. The following three lines give the
forward CLAIM, the native PIN and the native CLAIM for the two
examples. The independent check used OpenSSL SHA3-512 on the
whole native member for PIN and the seven framed fields for each
CLAIM. Replace the names where they occur. Keep the expected
output separate.

```
009b25b011919a809e6d3a10829767cf8acaa1cd11cdfef1344f6d870fff5a60fd1ca950c097f04e6cae54288f15624869546254612fcfa29c6d051e5ce8ad88
1420a24e4dba75997fa0394b259a13d17e52e2463f57bce86291a80825799ce428d0fd558cf59dacfa6b0f9dbd8661fa98030a8b33738b92d09cb9511fa96fb5
77a8d2d05b6cf0d81e0b699dc8a0574aaf841cb66f181414cb6a17a7edc9bc0b11d0ae9129192036020fc00169c054c12aac874880948e81173ac3dde5eddd87
```

```
build/engram proof claim forward BASE ids:260 1 test/gguf/asym.forward
build/engram proof prove forward build/asym.gguf BASE ids:260 1 test/gguf/asym.forward CLAIM build/asym.proof
build/engram proof verify forward build/asym.gguf BASE ids:260 1 test/gguf/asym.forward CLAIM build/asym.proof
```

Here is an exact file request. Use the generated base variant and
a fresh `build/chosen.gguf`. Keep the receipt from write as PIN.
Prepare `build/expected` from the complete `test/gguf/chosen.step`
and the following lines, with LF after each line.

```
bits 1
take 260 4018398/4025731
take end 1/1
ids 260
body 61
emitted 4018398/4025731 rendered 1/1
```

```
build/engram gguf native write build/base.gguf test/gguf/hole.lang aa build/chosen.gguf chosen txt: 1 2 3/1
build/engram proof claim native PIN 1 build/expected
build/engram proof prove native build/chosen.gguf PIN 1 build/expected CLAIM build/chosen.proof
build/engram proof verify native build/chosen.gguf PIN 1 build/expected CLAIM build/chosen.proof
build/engram proof current native 1 build/expected CLAIM build/chosen.proof build/base.gguf test/gguf/hole.lang aa build/chosen.gguf chosen txt: 1 2 3/1
```

Check the second command against the native CLAIM. ID 100 can give
the same byte. Its probability contributes to rendered mass. It
cannot replace the actual emitted ID in this statement.

## Public execution relation

Fix the v1 verifier, the public profile, role, full input files,
receipt, input, optional position, complete result and claim. A
witness comprises the checked derivation, the equations for that
derivation, a cyclic accumulator, polynomial openings and blinders.
The verifier reconstructs the deterministic derivation and equation
operands from public data. Only the masked proof is sent. A successful
replay without this argument gives no S10 judgment.

### Compilation

1. Check the original GGUF descriptors, padding, tensor data and
   tokenizer. Recover the base view or require the exact separate
   base. Bind the whole base and tokenizer digests. Check the
   compiler identities and policy strings at every layer.
2. Check the exact embedded file or checked store snapshot. The
   program hash covers the ordered content keys. The revision also
   fixes the source or store history hash, bindings and scopes.
   Sequence matters. Visit the dependency closure in topological
   order. Check immutable imported content and every live link.
   A relink to an equal key still changes a binding. Retain instance
   bytes, type slots, body slots, checked paths, obligations and
   callers. Restore and recheck the primary declarations, local
   occurrences and positions. Rebuild each extra memory project.
3. Rebuild every goal, token label, prefix, forecast, origin, key,
   norm, row slot, tensor and exact scan index. Check the order,
   identities, eligible project union, deduplication and revisions.
   Compare the request and the complete canonical member, including
   the bytes of the frozen base wherever present. Use the full S9
   directory framing for Ollama and stock. The proxy bytes are bound
   by identity. The binary remains a trusted input.
4. The kernel and loader implement public checks. The algebraic part
   includes equalities on checked type tags, ordinals, ordered slot
   targets, binding IDs, hashes, tensor coordinates and byte spans.
   An integer equality compares low-to-high 24-bit limbs until
   both sides are exhausted. A byte equality includes the length and
   little-endian groups of at most three bytes. No U32 is treated
   as an injective single field element.

### Exact execution

Use the actual IDs. Fix the program, site, vocabulary, selected bag
order, empty flag, k, positive prior, forced history and total budget
from the checked request. Bind the exact text of the bit tape.
The two traces in [DECODE](DECODE.md) cover observations and laws.

- Reconstruct each eligible origin. Compare the production scan
  against direct integer Gram products and Euclidean ratio order.
  Check the signed order and stable ties. Include the whole cutoff
  tie. Sum each vote into the actual next ID or end. Include every
  vote and every frozen mass in the denominator, even at leaves.
- Multiply the probabilities of forced IDs to get rho. Keep a fresh
  residual after a zero factor. The ordinary derivative has the
  same legality and mass rho times the residual mass. Count forced
  predictions separately. Over budget there is no residual visit.
- At every residual history check the entire filled program, including
  later callers. Explore all text IDs through the budget. At end use
  the actual acceptance and end weight. A text branch inherits child
  legality and has its incoming weight times the child mass. Require
  that all branch masses sum to Z. The legal flag is their disjunction.
  Independently sum all complete words through each ancestor.
- D7 has three cases. If nothing is legal, report no completion.
  If something is legal and Z is zero, report unsupported. Neither
  case has a draw. For positive Z require a distribution with sum one
  and Z times q equal to m on each branch. Illegal branches cannot
  have positive mass. A legal zero stays legal. It has no interval of
  positive width.
- For a draw, walk the cumulative sums in end-first, increasing-ID
  order. Use long division of each boundary. Check the binary digit
  and twice the numerator equal to digit times denominator plus the
  bounded remainder. Compare prefixes at the same cursor within a
  decision. Advance by the maximum number read on that decision.
  Require explicit end, a final whole-program check and the exact
  printed consumed prefix. Short tapes can be inconclusive. The
  claim is deterministic for a fixed tape. No test proves the tape
  was sampled fairly.
- Recompute word probabilities as products from end back to the
  root and from the selected root-to-end path. Group by decoded
  suffix bytes only after conditioning. Check group counts, mass
  sums, emitted sums and every printed byte. The aliases contribute
  to rendered probability even when their IDs differ.

The reference uses exact reduced nonnegative fractions. Recheck
addition and multiplication by cross products on radix-4096 digits.
Check division by multiplying back. Zero and unit shortcuts use
direct equality. Bound each input limb count by 32 words of 32 bits.
At most 86 products enter a column. Including the carry,
`86 * 4095 * 4096 < p`. The 260-digit scratch bound covers three
factors and a carry. Range and canonical form are public checks.
The gates check the digit products, carries and equal final digits.
No field inverse stands for division by an arbitrary integer.

### Stock execution

Use only the stock compiler and `stock-upper-bound` law. Regenerate
the canonical grammar, template, prompt and base view. Bind the
supplied history and candidate IDs. Run the complete program check
on their decoded concatenation even for a matching grammar. The
stock result is that check. No claim concerns which suffix an
external sampler chose.

### Generated forward computation

The fixture allowlist in [proof_forward.c](../src/engram/proof_forward.c)
uses SHA3-512 over all file bytes. See [PIN](../PIN). It covers base,
asym, angled, zero, tilted and aligned. A model name is insufficient.
Use the generated F32 layout of [MEMORY](MEMORY.md) and its
binary64 order, libm, context, epsilon, RoPE lanes and scale.

Generate base, asym, angled and zero directly with
[fixture.c](../probe/fixture.c). For tilted, start with angled.
Write little-endian F32 values 0 and 16 at offsets 40672 and
74592. For aligned, start with base. Use bytes [0,6573), changing
the metadata count at 16 to U64 19. Append the GGUF key
`general.alignment` with type U32 and value 128. Append the base
slices [6573,7263) and [7264,116192). This moves the model data
to 7296 without changing any descriptor or tensor byte. Use
zero-based byte offsets and little-endian fields throughout.

The real C pass supplies all layer observations. Check the input
ID, position and every tensor element. Re-evaluate ordered dots,
RMS, Q/K/V, rotations, causal attention with its own K/V history,
residuals, the gated feed-forward block and final normalization.
Compare binary64 bits. Observe the 32 hidden components after final
RMS and its learned weight, before the output projection. Multiply
magnitudes by 256. Round halves away from zero and restore the sign.
Check the norm and absent-key case. Check all 264 logits, the
maximum for IDs 2 through 263, exponentials, rounding at scale 2^24,
the 262 masses and the total. Bind the S6 3432-byte observation
frame at each forecast. The report also checks the printed decimal
view. The frame binds more than that view.

Use field images of dyadics only as arithmetic checks. Keep the
binary comparisons. A product has its exact rounding residual from
`fma`. Check a quotient by the residual of multiplying back.
Addition uses the two-sum residual. The nonzero product inputs
must have magnitude in [2^-400,2^400]. Zero terms use direct checks.
Require the specified finite binary64 operations. Treat sqrt, exp,
sin, cos, floor, rounding mode and the host floating-point behavior
as public operations. This checks the finite C run. It gives no
real-number accuracy theorem about libm.

For a given role, commit the same forecast and prediction data with
the exact base hash in the checked artifact and public execution.
The verifier still runs the reference predictor. The argument for
these roles assumes those committed observations. It omits the
fixture layer relation and proves no forward computation for them.
Neither role permits silently switching to the other one.

## Encoding and construction

All sizes, coordinates, indices and field limbs below are unsigned
little-endian U32. Use a length in bytes followed by that many bytes
for a frame. H is SHA3-512 with raw 64-byte output. A statement
digest is H of seven frames in order.

1. ASCII `engram.execution.1`.
2. ASCII `sha3-512,2013265921,u^4=31,n=1024,lde=16384,fri=2,queries=512`.
3. The exact role spelling.
4. The raw receipt after decoding 128 lowercase hex digits.
5. The exact INPUT argument bytes.
6. POSITION in ASCII for forward. An empty frame otherwise.
7. All REPORT bytes.

Neither file names nor C string terminators enter those frames.
Use the full S8 or S9 receipt computation with the correct type and
order of all members. The input and output commitments thus fix
the entire finite instance up to hash binding. A raw proxy request
or GGUF manifest cannot stand in for a proof.

### Equations and field

An equation is a triple (a,b,c) requiring a*b=c. It has canonical
prime-field coordinates. Share exactly equal triples, in order of
first occurrence. In the execution hash start with the domain
`execution` below. Append the public events in evaluation order.
A nonzero tag in [RecordKind](../src/engram/evidence.h) precedes a
frame. Event integers use one word, hashes use 64 raw bytes and text
has no terminator. An equation use writes zero and its one-based
table index. Finish with 0xffffffff, the use count, the distinct
count and all triples. This includes repeated uses and their order.
The verifier builds this table itself. A prover cannot supply a
different table or skip an operation.

Set p = 2013265921 = 15 * 2^27 + 1. Repeated squaring gives
31^((p-1)/2) = -1 mod p. For each prime divisor of p the order of
31 therefore contains 2^27. Such a divisor exceeds sqrt(p), proving
primality. Each required power-of-two root is 31^((p-1)/size).
The extension K uses u^4 = 31. The base element 31 is a nonsquare.
In the quadratic extension the norm of a square root of 31 is -31,
also a nonsquare since -1 is a square. That square root cannot be
a square in the quadratic extension. Adjoining its square root
gives degree four. Encode coefficients low to high, 16 bytes total.
Reject unreduced words. A four-term convolution fits U64 before
reduction. K has p^4 elements.

### Transcript

The domain for a tag is the ASCII string `engram.fri.1`, one zero
byte and a frame of the ASCII tag. Start a transcript with step 0
and a 64-byte all-zero chain. For each message replace the chain
by H of domain, step, old chain and a frame of the payload. Advance
the step by one. Each field challenge uses an empty message with
its stated tag. Read the resulting chain as 16 successive words.
Keep words below 2p and reduce them modulo p. Take the first four
accepted words, discarding any unused suffix. Repeat the empty
message if necessary, at most 32 blocks total. Sample the prover's
independent field coins the same way from OS entropy, at most 128
attempts per limb. Refuse on exhaustion or a zero blind weight.

The proof starts with the eight bytes `EGRFRI10`. Append eight
words for version 1, p, 31, 1024, 16384, 512, distinct count and
use count. Send this 40-byte header as `profile`. Then send the
statement and execution hashes as `statement` and `execution`.
Every transmitted hash is raw. Check all three against the
independently derived values.

### Reduction

Pad with zero triples to 2^k rows, using the least k at least 10.
Interpolate A, B, C multilinearly on the Boolean cube. Draw k field
challenges tagged `point` in low-bit order. For point r use the
weight W whose value on Boolean row i is the product of r_j on set
bits and 1-r_j elsewhere. Start the claim at zero for the sum of
W(AB-C) over the cube.

While k exceeds 10, sum over all but the highest remaining bit
and send the four coefficients of the resulting cubic, low first.
Check that its evaluations at 0 and 1 sum to the claim. Absorb H
of the 64 coefficient bytes as `cubic`. Draw `restrict` and update
the claim by cubic evaluation. Restrict each of A,B,C,W by linear
interpolation in that bit. Drop the bit. The verifier performs
every restriction. No coefficients are sent for the last ten bits.

### Masked trace and composition

Let n = 1024. Use the remaining rows in increasing order on the
n roots of unity generated by g, starting at 1. Interpolate each
column to degree below n. Write Z = X^n - 1 and
G = W(AB-C) - claim/n. With a fresh uniform initial value,
accumulate G around the cycle. Require the accumulator to close.
Interpolate the state S0 to degree below n. Choose independent
uniform polynomials R of degree below n and T of degree below 2n.
Set S = S0 + ZR. The two committed columns are S and T.

Use N = 16384 points x_i = 31 * omega^i with omega the Nth root
above. The coset misses the trace roots. The shift by g advances
16 positions modulo N. Commit a complete binary Merkle tree on
32768 leaves. Its root is at heap index 1. Leaf j is at 32768+j.
Point i has S at j=2i and T at j=2i+1. Hash each leaf as the ASCII
label `engram.fri.1.leaf`, zero, j, 32 fresh random salt bytes and
its field value. Hash a parent as `engram.fri.1.node`, zero, heap
index, left digest and right digest. Send the root as `trace-root`.
Draw alpha tagged `trace-weight` and beta tagged `blind-weight`.

```
Q(X) = (S(gX) - S(X) - G(X)) / Z(X)
F(X) = Q(X) + alpha*S(X) + beta*T(X)
```

For an honest proof the numerator vanishes on the n trace roots.
Its degree is below 3n, so Q and F have degree below 2n. Send
all 16384 values of F in order. This trades bandwidth for a
complete low-degree check with a short direct argument.

### Exhaustive binary FRI

For each layer send H of the layer length followed inside the
hash by all its values. Absorb the digest as `fri-layer`. With more
than eight values draw t tagged `fri-fold`. Pair x and -x in the
first and second halves. At the squared point write

```
(F(x) + F(-x))/2 + t*(F(x) - F(-x))/(2*x).
```

Square the offset and root. Repeat in that order. The verifier
recomputes every fold. There are 11 folds and 12 layer hashes.
Require the last eight values to coincide.

Generate 512 queries with replacement. Each empty `queries`
message gives 32 successive little-endian U16 values. Take the
low 14 bits of each. For each queried i open S(i), S(i+16) modulo
N and T(i). Send distinct leaves in ascending j, salt then value.
Send missing siblings level by level from the bottom up. At each
level scan sibling pairs left to right. Supply a sibling hash only
when just one child is known. Rebuild the root. Absorb as `openings`
the hash of the concatenated opened leaf hashes then supplied
sibling hashes in that same order. Check the composition identity
at every probe.

Finish with the current chain as a 64-byte seal. The tag
`transcript` updates the chain only after comparing that seal.
No path flags, challenge values, indices or extra bytes follow.
Sizes and offsets derive from the public table and the transcript.

## Argument and limits

This is a classical argument for this particular public relation.
The prover and verifier share the trusted public specialization.
The proof checks the resulting constraints. It cannot certify a bug
in the specialization away. Trust the finite kernel, control flow,
hash and integer encodings, checked lookup tables, compiler build,
OS entropy and numerical environment. Require stable files and a
consistent store snapshot. Compare against an independently selected
statement. The argument neither attests to a machine nor dates a run.

### Completeness and soundness

A valid table has zero weighted residual, so the honest cubics have
the required endpoints. The accumulator closes. Divisibility makes
the composition a polynomial of degree below 2048. Each fold halves
the degree bound. Every opening authenticates. Resource or sampling
failure still gives no answer.

First consider independent public coins after binding each preceding
message. Let L = |K|. If any equation fails, the multilinear extension
of its residual table is a nonzero polynomial of total degree at most
k. The initial zero test can then be right by chance with probability
at most k/L. Given a false sum claim, a cubic satisfying the endpoints
must differ from the true cubic. A uniform restriction hides the
difference with probability at most 3/L per reduced bit. These are
the polynomial root bound and its multivariate form, obtained by
induction on the variables.

For a false remaining sum, fix arbitrary committed rows S and T
on the coset. They define Q pointwise before alpha and beta.
Call a pair exceptional if Q+alpha*S+beta*T is within a fraction
1/8 of an evaluation of degree below 2n. If there are more than
L such pairs, three are affinely independent. Invert the three
linear equations for those approximations. This gives polynomials
of degree below 2n for Q,S,T agreeing with all three tables
simultaneously on at least 5/8 of the domain. Intersect with the
one-step shift. There remain at least N/4 = 4096 positions. Thus

```
Z Q - S(gX) + S(X) + G
```

vanishes on more than 3n points and has degree below 3n. It is
identically zero. Summing over the trace roots telescopes S, forcing
the sum claim to be true. This contradiction bounds the exceptional
probability by 1/(L-1) for independent alpha and nonzero beta.

Every full initial FRI word interpolates to a unique polynomial of
degree below N. For coefficient index 2048*j+i, 0 <= i < 2048,
the 11 folds send its contribution to index j times the square-free
monomial in challenges selected by the bits of i. A coefficient
at index at least 2048 therefore gives a nonzero polynomial in the
challenges at some j > 0. The distinct monomials do not cancel
identically. Its total degree is at most 11. The final constancy
test misses this with probability at most 11/L. No conjecture about
the proximity of partially opened FRI layers is used.

Outside these events an accepted low-degree word differs from
the committed composition on more than one eighth of the domain.
All 512 probes miss with probability at most (7/8)^512. With
binding commitments the resulting single public-coin bound is

```
(k + 3*(k-10) + 11)/L + 1/(L-1) + (7/8)^512,  10 <= k <= 20.
```

This motivates the extension, expansion and query count. The probe
term is below 2^-98. This is a per-attempt error in the stated
model. The implementation replaces coins by a framed hash chain.
Assume SHA3-512 binding and a classical random oracle for the
transcript and Merkle commitments. For a fixed prior transcript
the fresh challenge blocks are independent until a repeated input,
collision or correctly guessed unseen link. Reuse of an identical
prefix reuses the same coins. Charge a new attempt for each new
prefix at a challenge block. In particular, a prover can try many
roots or layer words. Union bound the bad events over the attempted
prefixes, including verification. Charge hash collisions, opening
forgeries and guesses separately. The displayed error alone is
not a security level for arbitrary grinding. No lattice assumption
or trusted setup is used. There is no quantum soundness claim.

### Zero knowledge and leakage

The public instance includes the entire artifact and expected
answer. All semantic trace rows, including the complete program,
model, ID spelling, forced prefixes, memory choices, budget, tape,
consumption, diagnostics on a rejected stock candidate and timings
of public preprocessing can be computed from these inputs. File
names, process logs, resource use and failure timing can reveal
more outside the proof. The protocol makes no promise to hide them.

For this relation there is a direct simulator. Given a true public
instance, run the public specialization, form its deterministic
table and cubics, sample the independent offset, R, T and salts,
and execute the published prover against the same oracle. There
is no request for hidden source files, a secret execution log,
private randomness used by the sampler or a setup trapdoor. For
current, rebuild the public instance first. At every step this
algorithm samples exactly the real conditional distribution,
including the same abort rule. Thus the proof reveals no additional
witness information for this public language. This simulation
can cost as much as proving.

The masks serve different purposes. On the coset Z is nonzero.
At any fixed set of at most 1024 distinct state openings, evaluation
of R is surjective by interpolation. Each query reveals at most
two state values. At fixed nonzero beta the independent T masks
the full low-degree composition. Only the blind at the queried
point is opened. It is determined there by the word, both state
values and public data. Independent leaf salts prevent raw hashes
from serving as public encodings of small field inputs. These
observations do not extend the simulation to a different private
statement. In particular a bare digest of a secret model or tape
does not give such a protocol.

### Bounds and file handling

Inherit the S2 through S9 limits. In particular the checker arena
is 128 MiB, context 256, residual depth at most two and tape length
at most 4096. Limit a report to 1 MiB, a proof to 2 MiB, distinct
equations to 2^20 and uses to 2^28. Allow at most 4096 nonmatching
slots in one equation lookup. Proof workspace also uses bounded
heap arrays. The largest sumcheck table has 2^20 rows of 64 bytes.
No proof-supplied count sizes an allocation. A limit may exclude
a computation accepted by an earlier slice.

Read bounded regular files and exact directory members. Check the
full result in a private stream. Construct a proof in a private
sibling, sync it, reopen it, compare the bytes and verify it. Publish
with an exclusive hard link. An existing path must survive. Do not
accept a temporary file or a proof on the strength of its name.
An uncatchable signal can leave a private sibling. Require a
separate successful verification before consumption.

### Background

The binary fold follows Ben-Sasson, Bentov, Horesh and Riabzev,
[Fast Reed-Solomon Interactive Oracle Proofs of Proximity](https://doi.org/10.4230/LIPIcs.ICALP.2018.14).
See their [STARK paper](https://eprint.iacr.org/2018/046) for
background on transparent hash-based arguments. Neither reference
is invoked as a security theorem for this profile.
