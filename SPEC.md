# engram-lang specification

S12, 2026-12-21 UTC. This is the language contract. The [kernel](docs/KERNEL.md)
and [cell rules](docs/CELLS.md) implement a finite fragment of sections
2-6. The [store](docs/STORE.md) implements section 8. The guest can
package the [index](docs/GGUF.md) and [typed memory](docs/MEMORY.md).
Every guest build includes the [exact reference decoder](docs/DECODE.md).
The [native and sidecar targets](docs/TARGETS.md) and the
[local proxy](docs/BUNDLES.md) use the same checked law.
The stock export has a separate law. Keep the kit sample separate.
The [proof verifier](docs/PROOFS.md) checks finite executions.

## 1. Purpose

A program describes checked definitions in an immutable workspace. Given
a frozen GGUF and the program, the compiler packages a semantic index,
typed examples and a decoding specification. These support completion
of a typed hole in engram-lang itself. The compiler host is TinyCC.
The base weights never change.

[The design](design/DESIGN.md) is the sole source of core types and
operations. Below, D0 means its opening equations. D1 through D10 mean
its numbered sections. These are mathematical requirements. They have
not been machine checked. [The plan](docs/PLAN.md) section 1 records
the user choices. Names in equations below denote mathematical objects.
The equations do not prescribe new surface forms.

## 2. Programs and safety

Text is input. A program consists of ordered definitions.

```
def NAME : TYPE := TERM
```

Before the first definition, resolve the base, tokenizer, frozen world
and imported hashes. Fix the feature space, positive scale, retrieval
policy, prior, token budget and resource bounds for the instance that
uses them. Take the token type from the model. There is no user-written
model header or mandatory first definition. A completion request fixes a
project and a goal in this world. The target is a compiler option.

Apply R1 to R5 of [the kit](formers/FORMERS.md) section 2 and the
[TinyCC realization](formers/tcc-wasm.md).

- R1. Refuse a guest `family` declaration. A user cannot add data types
  or constructors. The compiler validates quotient values.
- R2. Refuse `axiom`, proof holes in a finished program and unproved
  obligations. A completion site is a request to fill a gap.
- R3. Refuse `def rec`, self references, forward references and cycles.
  Recursion uses the bounded rules in section 4.
- R4. Refuse duplicate, core, domain, prelude and reserved names.
- R5. There are no other guest host forms in this kit. Refuse foreign
  code, target fragments, raw file writes and unchecked casts. Only the
  compiler writes a target.

Acceptance requires total evaluation for **every** permitted input.
Check indices, coverage, strict decreases, quotient invariance and each
operation's domain before lowering. Require positive denominators and
valid dimensions. Account for intermediate results as well as outputs.
Use exact arithmetic or prove the representation fits. Refuse when
safety cannot be established. A missing key and a failed search have
explicit outcomes. Every case analysis must cover its alternatives.

Validate the base, tensor extents, offsets, lengths, allocation sizes,
token IDs, bounds and external observations before using them. A bad
input, unsupported architecture or exhausted checker yields a diagnostic
and no partial artifact. Never turn a timeout into a negative judgment.
Check evidence before erasure. Erasure cannot hide a computation that
can trap. The guarantee concerns accepted guest programs. The host,
sampler and proxy need independent tests for each release.

`build/engram check` validates a closed file. It checks all
definitions, branches, bounds and proofs before success. `eval` repeats
that judgment and checks the external arguments before evaluation.
Success is exit 0 with a result. Exit 1 refuses the source. Exit 2
reports an invalid request or I/O failure. Exit 3 leaves the judgment
open. A checker limit gives no evidence that a type is empty.

## 3. Type formers

[FORMERS.md](formers/FORMERS.md) gives the kit laws.
[tcc-wasm.md](formers/tcc-wasm.md) gives their host status.
[PLAN section 4](docs/PLAN.md#4-type-formers) controls the guest.

The only guest data formers are first-class finite observational
quotients of cell monads and their duals. A kernel judgment, record
notation or derived map in this table adds no independent data former.
Kept means retained in the indicated role only. Removed means that the
kit rule is unavailable. The kit status describes the seed.

| ID | Kit status | Decision | Role or replacement |
|---|---|---|---|
| F1 Product | DONE | Kept | Pair observations of finite quotients. Equality tests both coordinates. |
| F2 Coproduct | DONE | Kept | Tagged alternatives of a finite observation, including actions and steps. |
| F3 Option | DONE | Removed | Derive absence from the tagged unit alternative, as for a missing key. |
| F4 List | DONE | Removed | The word cell monad accounts for order. The bag quotient accounts for multiplicity. |
| F5 Monad | DONE for Option, Sum and List | Kept | Use cell substitution only when it descends to the quotient. |
| F6 Algebra fold | DONE with runtime tree limit | Kept | Structural elimination into a compatible algebra. Bound the work (O2). |
| F7 Algebra unfold | DONE for bounded List | Kept | Finite observation of the dual coalgebra, with a decreasing budget. |
| F8 Filter | DONE for Option and List | Removed | Derive eligible subbags by an invariant fold. |
| F9 Non-dependent Pi | DONE with runtime closure limit | Kept | Kernel maps between presentations. Require descent. No serialized closure (O2). |
| F10 Dependent Pi | DONE over types and Nat | Kept | Kernel families of maps, replies and laws over typed indices. |
| F11 Sigma | DONE | Kept | Kernel dependent observations with evidence, such as a key and its norm proof. |
| F12 Eq | DONE | Removed | Use computational `Path` and `PathP`. Kit `Eq` is insufficient (O1). |
| F13 Eq transport and congruence | DONE | Kept | Derive these operations from cubical paths (O1). |
| F14 Universes | DONE for two levels | Kept | Kernel classification only. Universe codes never become tensor data. |
| F15 Indexed family | PARTIAL, domain only | Removed | Index checked presentations by the world, goal or feature space (O1). |

The kernel is univalent and cubical. Retain Glue, computational paths
and local propositional truncation. Use Dedekind dimensions for `Path`
and `PathP`. Use twisted directed dimensions for executions. D8 writes
the path equations in De Morgan notation. Check their endpoints and
transport in the chosen kernel. Do not identify a directed execution
with a reversible equality proof.

S2 interprets small sets by finite observations. Universe paths carry
bijections. A dependent path is a section along the line of sets.
The [rules](docs/KERNEL.md) give the substitution, Glue and transport
equations. Directed execution checks budget transitions separately.
The interpretation allows paths between sets with distinct codes.
It makes no claim about a universe of arbitrary higher types.

## 4. Structures and finite observations

A cell presentation gives generators and equations. Words use the free
monoid. Bags also impose commutation. A first-class presentation carries
its observation, finite range, decision procedure for equality and
evidence that the equations hold. Identify two representatives exactly
when their observations agree. A map on representatives must carry
equivalent inputs to equivalent outputs. For an indexed result this
includes transport of the evidence. Refuse an unproved descent.

- Monad. `pure` inserts a generator. `map` relabels generators.
  `bind` substitutes and flattens. Require the unit, associativity
  and map laws on the admitted instances. A particular quotient may
  fail to support a substitution. Never assume it for every quotient.
- Algebra. Fold words in order. A bag fold must be invariant under
  permutation. Eligibility selects a subbag with multiplicity intact.
  Descend only folds constant on observation classes.
- Dual. Observe the empty word and one derivative per token. Unfold
  only to the remaining depth. A text step consumes one unit. Closing
  does not emit text. No unbounded stream is an instance.

D10 fixes all inputs, including the budget B. For a history h let
`D_h(u) = S(hu)`. The set quotient by `Path Series D_h D_k` admits
append and observation at the empty word. Test every suffix of length
at most B. Longer suffixes have coefficient zero. There are at most
`1 + sum(i=0..B, size(V)^i)` states, including the dead state.

For bidirectional observation the right action alone does not justify
prepending. One finite presentation compares `S(l h r)` for all left
and right contexts with combined length at most B. Longer contexts
agree at zero. This equivalence respects concatenation on both sides.
On that finite monoid a twisted pair acts by `x -> l x r`. The outer
pair (l,r) after (a,b) gives (la,br). The second factor multiplies in
reverse order. Forgetting the left context recovers the right
observation. S4 realizes this case of PLAN section 4. No extra core
operation follows from it.

The mathematical carriers W, Q and Series need not be finite. A finite
budget proves the state bound above. It does not bound arbitrary
arithmetic or make an arbitrary function table finite. Each executable
instance needs its own checked observation and resource bounds.

### 4.1. Checked instances

The [cell guide](docs/CELLS.md) gives the executable rules and bounds.
The following forms use kernel notation for the observations above.

- `FreeMon G O` and `Bag G O` classify presentations. Check the unit,
  generator images, product and equality procedure in `pack z gen mul dec`.
  Enumerate G and O. Require all of O to be generated. Check the
  equations on every input. The product must commute for a bag.
- `W p` contains the classes of a checked presentation. Only checked
  operations produce classes. `W.obs` gives the observation. `W.eq`
  decides equality. The unit and multiplication are `W.empty` and
  `W.mul`. A class index or a chosen representative is never available.
- Check a fold by solving its unit and prefix equations on all classes.
  Check every edge, including all returns to a known class. An indexed
  fold also supplies a section. Check the full step type, initial
  value, transported evidence and computation in every target fiber.
  Use the same descent test for `map`, `bind` and `Bag.eligible`.
- `Series G B` observes all words through B and vanishes beyond B.
  `out` gives the empty coefficient and derivatives. `in` checks the
  inverse boundary. `Series.at` observes one checked word. `A G` and
  `end` denote the action sum and its closing injection.
- For closed s, `State s` is the right quotient. `W s` is the two-sided
  quotient. `State.start`, `out`, `State.right` and `State.act` expose
  the empty history, observation, projection and right action. A right
  state alone gives no operation of prepending.

The kernel checks complete finite tables or uses conservative symbolic
rules. The S2 entry and work limits still apply. A limit cannot prove
an equation, a difference or emptiness.

## 5. Core types

Read `*` as a product of observations, `+` as a tagged choice and
`Sigma` as a dependent pair. `T(b)` means `Path Bool b true`.
`Dec(P)` is a witness of P or a refutation. `Trunc` is local
propositional truncation. These are host descriptions of the design,
not additions to the kit prelude.

| Carrier | Checked representation and meaning | Design |
|---|---|---|
| V, W, A | Finite text tokens of one tokenizer, words `FreeMon V` with unit eps, and actions `V + Unit`. The extra action is end. | D0 |
| Q | Exact nonnegative rational with positive denominator. Use canonical reduced pairs. | D0 |
| E | `Sigma b:Bool. Sigma z:Q. (z > 0 -> T(b))`. Positive mass requires legality. | D0 |
| Series | `W -> E`. A bounded series vanishes outside its budget. | D0, D8 |
| World w | Fixed revisions, overlay, dependencies, build configuration and compiler semantics. | D1 |
| Goal(w) | `Sigma G:Ctx(w). Sigma t:Ty(w,G). Hole(w,G,t)`. A hole has left and right context and a rendering convention. | D1 |
| Good(g,u) | `Trunc (Sigma e:Term(w,G,t). Elaborates(w,plug(g,u),g,e))`, including whole-file checks. | D1 |
| Solution(g,B) | `Sigma u:W. (len(u) <= B) * Good(g,u)`. Two derivations count once. Distinct token words stay distinct. | D1 |
| Question(g), Reply(g), Knowledge(g) | `check u` asks for `Dec(Good(g,u))`. `site h` asks for `Site(w,g,h)`. Knowledge is the dependent function from questions to replies. | D1 |
| Site, Descriptor | Finite open alternatives or unknown. Keep local context, lexical fragment, required type, scope and constraints. Descriptors retain typed retrieval facts in a shared vocabulary. | D1-D3 |
| Decl, Uses, Candidates | Pair a scoped symbol with its scheme. Uses pairs an instantiation with a successful check. Candidates pair declarations with truncated Uses. | D2 |
| Key(D) | `Sigma x:(Fin d -> Z). dot(x,x) > 0`. Space D fixes model, tokenizer, layer, input convention, rounding and positive dimension d. | D3 |
| Example(D), Memory(D) | `Origin * Descriptor * Key(D) * A` and the bag of such occurrences. Origin identifies the source revision and site. | D3 |
| Counts, Dist(X) | `A -> Q` and `Sigma p:(X -> Q). Path Q (sum p) 1` for finite X. | D3 |
| Gram | A signed integer and two strictly positive integers. They record an inner product and two squared norms. | D4 |
| Forecast | At each history h the frozen interface maps `Site(w,g,h)` to `Dist(A) * (Unit + Key(D))`. The mixed forecast is a `Dist(A)`. | D5 |
| Live(h,r) | `Sigma a:A. T(ok(J(h,r,a)))`. A live action carries viability evidence. | D7 |
| Step(h,r) | A refutation of legality, a proof of legality with zero mass, or a certified distribution on Live. See section 6. | D7-D8 |
| State(g,B) | The finite set quotient of histories by equal D_h, with the other parameters fixed. | D10 |

A layout may represent these carriers differently if it supplies the
preservation laws in section 6. No probe changes a mathematical carrier.

## 6. Core operations and laws

### 6.1. Compiler judgment and coefficients

| Operation | Type | Rule | Design |
|---|---|---|---|
| gate, score | `Bool -> E`, `Q -> E` | `gate(b)=(b,[b])` with indicator [b]. `score(x)=(true,x)`. | D0 |
| add, multiply | `E * E -> E` | Use disjunction and addition, or conjunction and multiplication. Units are (false,0) and (true,1). | D0 |
| ok, mass | `E -> Bool`, `E -> Q` | Project legality and weight. `score(0)` differs from zero. | D0, D7 |
| plug(g) | `W -> source in w` | Render tokens, insert the bytes and elaborate in the full context, including lexical boundaries. | D1 |
| accept(K,g), fits(B) | `W -> Bool` | Read the decision for `check u`. The separate length test is `len(u) <= B`. | D0-D1 |
| ask(I) | `Knowledge(g)` | Require one `Path (Knowledge g) (ask I) reference` for the built index. Preserve observable ordering. | D1 |
| feed | `X * V -> X` | Advance the compiler's upper bound on suffixes. | D2 |

Only the final check decides membership. For `H_h(u)=accept(K,g,hu)`
and upper bound `U_x : W -> Bool`, require both inclusions below.
Inclusion means pointwise implication.

```
H_eps                      <= U_start
(u -> U_x(tu))              <= U_feed(x,t)
```

Prune a token only with proof that the child bound is empty within the
remaining budget. Unknown may use the universal bound. Failure to
close the current prefix does not justify pruning it. For example,
`log` can still grow into `login`. At end recheck the entire filling.

S7 uses one live definition body. In a file, replace exactly its
expression span. Reparse the complete file. Check the declaration
boundaries, order and names. Keep the signature and all surrounding
bytes. In a store, render the header with its actual binding names.
Replace its body in a private graph. Keep the type slots, all other
binding slots and import closures. Check all live definitions, including
callers, tests and proofs. No store operation commits a candidate.
Both bounds above hold for the constant universal language.

### 6.2. Retrieval and prediction

In D3, `lookup : Memory(D) * Site(w,g,h) * (Unit + Key(D)) -> Counts`
has a fixed policy and k. Keep eligible revisions and count each
origin once. Distinct occurrences retain multiplicity. Combine bags
across projects before selection. Require the same feature space and
compatible descriptors. Keys see only the preceding context and any
right context available at prediction time. The next action is the
label. It cannot enter the features.

Scan all eligible occurrences. Include each row with strictly fewer
than k rows of greater cosine. Include every tie at the boundary.
A missing key or k equal to zero gives zero counts. Eligibility affects
votes only. Each selected row adds its kernel weight to its next action.
Any replacement index must preserve that multiset or the counts.

D4 uses a power of two n at least d and the ring `Z[X]/(X^n + 1)`.
Encode x as the polynomial with coefficients x in ascending degree.
Star substitutes the inverse of X. Take the constant term after
reduction. For x and y in Key(D) require one law.

```
gramPath(x,y) : Path Gram
  (ct(Px * star(Py)), ct(Px * star(Px)), ct(Py * star(Py)))
  (dot(x,y), dot(x,x), dot(y,y))
```

For `gram : Key(D) * Key(D) -> Gram` with result (m,a,b),
`kernel : Gram -> Q` gives `max(0,m)^2 / (a*b)`. Rank by signed
cosine. Compare signs first. For two positives compare
`m1^2*a2*b2` and `m2^2*a1*b1`. Reverse the order for two negatives.
Zeros tie. Prove exact signed reconstruction before using modular
arithmetic. Cosine itself need not be rational.

For a fixed goal and h, D5 calls the project's frozen C predictor with
the canonical prompt and site. Interpret the normalized finite masses
as rationals. Round features at the declared positive scale. The rounded
values define the exact keys. Treat an all-zero vector as absent.
Fix the tie rule and numeric range in the file. Reject a value outside
the chosen representation. Never silently clamp it.

S6 checks the [finite retrieval judgments](docs/MEMORY.md) for the
S5 profile. Use one body hole per live binding. Prompt with BOS, the
canonical declaration through `:= ` and the observed history. No
right context is available. Use text IDs 3 through 263. End has a
separate tag and takes logit 2. Require at most 256 input positions
including BOS. Only the whole program check decides membership.
The prefix analysis returns the universal upper bound.

Observe the last hidden vector after output normalization. Use a
fixed binary64 evaluation order. Round max-shifted exponential
scores times 2^24 with halves up. Divide by their positive integer
sum. At scale 256 round the hidden coordinates to nearest with halves
away from zero. Require magnitudes at most 8191. Use d = n = 32.
The [guest law](test/engram/gram.lang) compares the three observations
under the same two key binders. Use signed integer products for
ranking and reduced rational votes. The D9 retrieval law checks all
actions at once in [memory.lang](test/engram/memory.lang).

S7 uses this same forecast and scan in the D5 word law.
Given positive rational alpha, mix `Dist(A) * Counts -> Dist(A)` once
per history. With base b and votes v, put

```
p_h(a) = (alpha * b_h(a) + v_h(a)) / (alpha + sum_a v_h(a)).
```

The denominator is positive. With no votes the base is unchanged.

### 6.3. Residuals and decoding

For a forecast family `p : W -> Dist(A)` the complete-word law is
`words(p) : W -> W -> Q`. D5 fixes the fresh residual
`R : W * Nat -> Series` and the root S.

```
G_h(eps) = p_h(end)
G_h(tu)  = p_h(t) * G_ht(u)
R_h,r(u) = gate(fits(r,u) and accept(K,g,hu)) * score(G_h(u))
S        = R_eps,B
```

Products of series are pointwise. Use `x star L` for multiplying each
coefficient of L by `score(x)`. Even zero scaling preserves legality.
At zero budget still score end with its actual probability.

D6 defines `out : Series -> E * (V -> Series)`. It returns the empty
coefficient and `t -> (u -> L(tu))`. Its inverse `in` takes the first
component at eps and the indicated child at tu. Let
`e_h = gate(accept(K,g,h)) * score(p_h(end))`. Then

```
out(R_h,0)   = (e_h, t -> zeroSeries)
out(R_h,r+1) = (e_h, t -> p_h(t) star R_ht,r)
```

Let `tot : Series(<=B) -> E` sum the coefficients.
`J(h,r) : A -> E` groups them by first action. D6-D7 require

```
J(h,r,end) = e_h
J(h,0,t)   = zeroE
J(h,r+1,t) = score(p_h(t)) * tot(R_ht,r)
(C,Z)      = tot(R_h,r) = sum_a J(h,r,a)
m(j)       = mass(J(h,r,action(j)))   for j in Live(h,r)
```

The three alternatives of `step : (L : Series(<=B)) -> Step(L)` are
exhaustive. For the current residual they carry the following evidence.

1. No legal completion carries `T(C) -> Empty`.
2. Legal but unsupported carries `T(C) * Path Q Z 0`.
3. A certified distribution carries a proof of `Z > 0`, a value
   `q : Dist(Live(h,r))` and `Path (Live(h,r) -> Q) (j -> Z*q(j)) m`.

Divide only in the third case. D7 gives positive branches a smaller
budget on each text step. End closes without entering the source.
For positive Z require
`Path (W -> Q) emit (u -> mass(R_h,r(u))/Z)`.
Rejected and over-budget words get zero. A distribution on rendered
text sums over all token words with the same bytes.

D9 is the first exact oracle case. For k=2 the second rank ties. Keep
all three votes (1,1/2,1/2). The mixed forecast is (4/10,3/10,3/10).
Child masses (1/4,1,0) give branch masses (1/10,3/10,0) and Z=2/5.
The result on (f,g,log), extended by zero, must be (1/4,3/4,0).
A local mask gives (4/7,3/7,0) and fails this test.

The [finite implementation](docs/DECODE.md) observes the complete
action function with zero extension. It exposes J, the case and, only
for positive Z, q. Check every equation before returning. The guest
operations `mix`, `words`, `tot`, `step` and `emit` use S4 tables.
Test D9 on its own five tokens. The fixture uses 261 text IDs and
a separate end. Count forced history against B. Permit at most two
remaining text tokens, or 68383 nodes including the root. An overlong
forced history has no legal tail. Enumerate even zero-weight edges.
Check direct products and all grouped sums against the fold.

### 6.4. Preservation

For concrete machine X with observation o and meaning mu, D8 requires

```
Path Series (mu start) S
Path (E * (V -> Series)) (out (mu x))
     (first (o x), t -> mu (second (o x) t))
```

A path ell of bounded series induces
`PathP (i -> Step(ell i)) (step L0) (step L1)`. It transports the
distribution together with its evidence. When compiler evidence
changes, use univalence on the per-word equivalences of Good.
For the resulting solution family T, require
`PathP (i -> T(i) -> Q) measure0 measure1`. Membership alone does
not establish agreement of weights. Preserve the predictor's inputs too.

D10 distinguishes `D_h` from the fresh residual. Let rho be the product
of the prefix probabilities excluding end. For h within budget,
`D_h = rho(h) star R_h,B-len(h)`. Retain rho in derivatives. When
a user forces a zero-probability prefix, restart from the fresh
residual. Equal expected types alone never justify cache reuse.
Invalidate on a change of world, goal, model, memory, policy or budget.
A finite search cutoff is inconclusive. Report it outside the three
exact alternatives. Never report exact sampling after changing the law.

## 7. Targets and instance encoding

A closed build option selects one or more of the four targets. The
exact rational decoder for small generated models is always built.
Use it as the oracle. Only a closed, first-order data definition has
instance bytes. Retain signatures, scopes, dependencies, declarations,
obligations, relations and proof identities in the index. Erase checked
proof witnesses from values. Retain all observable tags and weights.
Functions and universe codes have no instance bytes.

S5 implements the [file, index, value, identity and validation
judgments](docs/GGUF.md). The input is a checked source sequence or a
frozen store snapshot. The output is a combined file for the generated
F32 model. Require the base and the expected world for each use.
No open site or prediction is certified by this step.

Keep binding IDs and live links distinct from content keys. Use source
order in a file and binding ID order in a store. Visit dependencies
before their users. Compare every occurrence in type and body order.
Resolve a local by its enclosing binders and its location in that
declaration. Record its display name separately from the canonical term.
A pin supplies checked content without a live binding for each child.
A path's signature states its obligation. The full declaration key
identifies the evidence. Reconstruct the caller relation from the slots.
Check presentations, descent, series and their laws on replay.

Only data in the [value fragment](docs/GGUF.md#v-instance-bytes)
has bytes. Check all alternatives and fibers. Preserve finite bounds,
sum tags, legality and exact reduced weights. A bare proof, class,
series, state, pointer or private rank has no instance representation.
Erasure cannot exempt a witness from checking.

S6 preserves those closed observations. Key, Gram and Memory have no
S5 value tags. A closed result in the S5 data fragment still has
instance bytes. The memory tensor is a separate table of observations.
The following contract covers S5 through S9. All memory-bearing
targets store vector components in extra tensors. All other additions
use versioned GGUF metadata. Base tensor names, types, shapes and bytes
are invariant. Their offsets may move in a combined file.

| Part | Encoding obligation |
|---|---|
| Identity | Bind the schema, base file digest, tokenizer, compiler semantics, program, revisions and build settings. Reject conflicting reserved keys. |
| `engram.index.*` | Canonical tables of scoped symbols, types, hashes, dependency edges, obligations and relations. Preserve the order seen by the predictor. |
| `engram.memory.*` metadata | Bind the feature space, row count, key tensor names, scale, rounding, site descriptors, next actions, provenance and scan index. Use an explicit end tag. |
| `engram.memory.keys` tensor | Store d signed I32 components per present key in slot order. Check dimension, count, range and positive norm. Omit the tensor if no key is present. |
| `engram.decode.*` | Record the ring and dimension, kernel, prior, k, ties, eligibility, admissibility, budget and law. Use exact rational parameters. |
| Sidecar | Bind to the digest of every byte of the base file. Refuse an absent or mismatched base. |

Index schema 1 uses little-endian GGUF v3. Require fixed-width fields
and length-delimited records in U8 arrays. Keep the inner definition
frame at version 1. For memory keys use signed I32 only when all
components fit. Reject unsupported widths. [Memory schema 1](docs/MEMORY.md)
adds 19 ordered fields after the index. [Decode schema 1](docs/DECODE.md#wire-format)
adds 28 ordered fields after memory. Use `exact-complete-words-v1`.
Keep S5 instance bytes and S6 model and key tensors. Check the supplied
request against the pinned fields. Recompute observations, legality,
weights, outcomes, emission and rendered text before use.

| Target | Package and contract |
|---|---|
| llama.cpp native | One augmented GGUF and a C sampler built against `llama.h`. Read the keys separately. Give a stock loader a checked view of the base tensors only. Require the D7 law. |
| Ollama bundle | The same augmented GGUF, a generated Modelfile and a local proxy for the Ollama API. Use the project's C forward pass and exact decoder. Verify integration and the D7 law. |
| Stock runtime | Export only base tensors, compiler facts in a prompt template and a GBNF upper bound. Set `engram.decode.law` to `stock-upper-bound`. Require the README warning below. |
| Sidecar GGUF | Leave the base bit-identical. Put all three additions, including key tensors, in a second GGUF. Load it with the sampler or proxy. Require the D7 law. |

**Stock runtime warning.** This target skips memory and has a different
probability law. Its grammar can admit ill-typed words. Only an exact
final check certifies a completion. Never label a raw stock sample as
certified.

**Probe-forced.** The tested llama.cpp build refuses the extra tensor.
Keep that tensor in memory-bearing packages. Do not send their entire
tensor directory to this stock model loader. A base view or extraction
must preserve the original weights and keep key access in the adapter.
A failed exact target build must not silently produce a stock target.

S8 implements [native and sidecar schema 1](docs/TARGETS.md).
For these two roles append nine ordered target
fields to the 58 index, memory and decode fields. Include replayable
inputs for the primary and up to three further bags. Bind the exact
decoder field bytes even if two settings give the same law. Use
one I32 tensor per nonempty key table. Require an independent
SHA3-512 receipt for direct use. It pins the entire selected member.
It does not establish authorship or current store state. Recompute
the member with the expected authoring inputs to check freshness.

For native, reconstruct the original counts, metadata, descriptors,
alignment, padding and full tensor area. Check the base digest and
compare every byte to the supplied base at publication and verification.
For sidecar require the base itself. In either case check a private
stream before loading the model and vocabulary through llama.h.
The sampler uses our C forecast and the exact word law.

For positive Z put end first, then text IDs in increasing order.
Retain legal zero-mass actions. A half-open interval has width q.
Compare exact binary fractions to its rational endpoints. Continue
on the unused bits after each decision. Check each conditional,
the end, the whole word and its text group. Independent fair bits
give the ideal law. Runtime tapes have at most 4096 bits. An
undecided comparison gives no answer. A filtered finite draw has
no asserted exact distribution.

S9 implements [two directory contracts](docs/BUNDLES.md). Require
one complete role-specific receipt over ordered names, lengths and
data. Rebuild the underlying snapshot and all derived members before
use. Check the current authoring inputs before claiming freshness.
Direct replay requires a trusted receipt and executable.

For Ollama, keep the identical native GGUF, canonical Modelfile and
local proxy. Bind one nonstreaming generate request to the whole
receipt, goal and actual history IDs. The proxy uses the same exact
decoder, forward pass and bit consumption as native. Require the
complete framed response and trace. Only positive support followed
by explicit end and the final whole-program check gives a certified
completion. The unshared replay also checks negative outcomes.
A malformed frame, interrupted computation or resource cutoff gives
no D7 answer. A successful Modelfile import proves no sampling law.

For stock, keep the index, compiler facts and original model tensors.
Omit memory and its key tensors. Bind the stock label, settings,
history, prompt and grammar. Require a suffix language containing
every legal bounded ID word after the actual history, including
zero-mass words, rendered aliases and legal immediate end. The
fixture profile admits printable ASCII, HT, LF and CR. Refuse an
export that would omit even one legal word. The empty-language
approximation admits the empty suffix. Compare every mask and EOS
against independent complete-program checks. Certify a proposed
suffix only after checking the full replacement. The check makes
no D7 probability claim.

## 8. Host, storage and output checks

[PIN](PIN) identifies the host and the tested loader.
[CAPABILITY.md](probe/CAPABILITY.md) sections 1-10 describe the kit.
Sections 11-13 give the GGUF results. The kit writes Wasm. The guest
writer emits GGUF. Before release, reopen each package, check
its schema, offsets, alignment, counts, identity and base bytes, then
compare its observations with the reference on fixtures. Verify the
stock warning and grammar bound separately. Publish only a complete,
validated output.

**Probe-forced.** The kit accepts a function that traps on a valid
input. Its process exits zero. The guest checker must discharge an
arithmetic bound, select a total representation or refuse. Require
successful results from evaluation and emission, including proof
computations. A process exit code alone cannot certify safety.

The guest evaluator uses a checked finite result and a bounded
arithmetic plan. The kit evaluator and Wasm writer take only kit input.

For S5 validate metadata, descriptors, alignment, finite values and
bounds before using a base. Reject unsupported models. Reserve
`engram.*`. Require exactly the index entries of schema 1 in the
result. Check both data starts and every tensor byte. Recompute each
identity. Validate against the checked world. Reparse the restored
terms and rerun the rules in dependency order. Compare signatures,
scopes, links, keys, instances and observations. A file that is valid
GGUF alone may still fail. Finish and reopen a private output before
publishing a new name. Never overwrite an input or a previous result.

For S6 require the expected project, base and checked world for every
bag. Keep up to 4096 occurrences and 8192 prompt positions per file.
Store each next action, even at absent keys. Rebuild the ordered
goals, histories, sites, forecasts, keys and scan. Refuse any difference.
Validate each project before merging. Allow up to four inputs and
4096 distinct present origins. Deduplicate identical origins and
refuse a second revision of the same project. Apply the exact scan
to the compatible rows of the union. A row supplies no typing evidence.

For S7, bind the checked goal, forced IDs, total budget, selected bags,
k and positive N/D. The input limbs and k fit Nat. Reduce the prior.
Check products and sums with up to 1024 bits per rational limb.
Recheck up to 64000000 kernel charges across the candidate programs.
The existing kernel limits also apply to each check. A resource or
decoder arithmetic cutoff reports INCONCLUSIVE. No partial sum can
justify a decoder answer. Reject implicit schema changes.

Keep typed, resolved, checked definitions in one portable SQLite file.
Use all 64 bytes of SHA3-512 over a domain tag, schema version and
canonical, unambiguously framed content. Include type, term and resolved
dependency hashes. Exclude names and locations. A rename changes a
binding without visiting callers. Validate imports by hash and copy
the checked dependency closure into the transaction. Recompute identity
and reject missing, inconsistent or cyclic references.

An update commits once. Reuse unchanged type evidence under the same
checked assumptions. Check changed bodies even when the signature is
unchanged. Run every affected test, contract and proof. Roll back on
any failure. Report the failing span, obligation and dependency chain.
Support queries by name, hash, type, references, callers, dependents and
history.

[STORE](docs/STORE.md) specifies version 1 of the encoding and schema.
It defines the query results and limits. Hashes identify resolved
syntax. Definition names and live edit links are separate. A live
edit follows binding references. An import pins a content hash.
Both obey the same finite judgments as file input. A test, contract
or proof states its claim as a type with checked evidence. An arbitrary
Boolean result makes no assertion. A check that exhausts a bound gives
no judgment. Stored bytes alone give no typing evidence.

### 8.1. Execution judgments

[PROOFS](docs/PROOFS.md) specifies execution version 1. Its public
inputs are the role, exact member and base when separate, trusted
receipt, input, forward position when present, full report and
independent statement digest. Fix the compiler, file or store
revision, program, imports, obligations, callers, index, tokenizer,
memory, keys, policy and emitted bytes. A current judgment also
recompiles from the designated authoring inputs.

For native, sidecar and the exact Ollama sampler, check compilation
and a whole D7 execution. Bind the actual IDs, prior, goal, budget,
eligible and selected memories, all ties, observations and tape.
Check every legal zero, normalization and Z*q=m. Include forced
zero histories. Distinguish no completion, unsupported and certified.
For a draw require explicit end, whole-program membership, exact
output bytes and all rendered alias sums. Stock checks its own
compilation and the complete proposed filling. It has no D7 claim.

Include the actual C forward computation, rounding and forecast
for the pinned generated fixtures. Standalone forward statements
bind a position and the full input. Other model statements assume
committed predictor observations bound to the complete base hash.
Their forward computation is unproved.

Use the transparent, masked SHA3-512 FRI STARK in PROOFS. Require
both checked public specialization and a complete arithmetic proof.
The zero-knowledge simulation concerns only witness data beyond
the public instance. Program, model, randomness and result are
public. Verification repeats work. No lattice assumption or quantum
soundness claim is made. A cutoff, timeout, signal or incomplete
argument gives no execution judgment.

### 8.2. Source commands

The guest names are `build/engram` and `build/guest/langc`.
Keep the separate kit command at `build/langc`. The [tool
contract](docs/TOOLS.md) fixes command arguments, streams and errors.

Check a complete file before `fmt`. Emit its ordered syntax with
one spelling per operation. Keep the exact names, scope, calls,
proof terms and every dependency slot. Rechecking must yield the
same bindings and keys. Reprinting must yield the same bytes.
Canonical source omits comments. A file revision still binds its
original bytes. Check a revision separately from content identity.

With `check --json` emit one engram-check-v1 record. A failed
operation contributes no completion. Count parses after full lexing,
typed declarations after the final check and discharged paths only
at a completed signature and body. Include path families under
function binders. A product of observations under one path gives
one law. Do not count an input proof, a type alias or a product of
proofs as a discharged law. Report the first diagnostic with a
location and a repair hint. No partial result implies acceptance.

Run `mcp` locally over stdio. The inline check and fmt tools use
the same source rules and resource limits. Start each call in a
fresh world. Do not execute an incomplete frame. No tool opens a
client path, changes a database or starts a network service.

The [local HTTP fixture](docs/DISCOVERY.md) accepts one complete
inline source frame. Validate the frame and JSON before quoting.
Only a host process option enables a simulated check. Use the same
fresh world and progress rules as for the inline MCP check.
An acceptance or refusal is one completed check. A cutoff gives
no judgment. The example price is one synthetic USD cent per
completion. An event count never establishes payment.

## 9. Decisions and open items

RULED 2026-12-18 (USER). [PLAN section 1](docs/PLAN.md#1-requirements-and-fixed-choices)
records all thirteen choices. The user delegated the hash choice under
a non-lattice post-quantum requirement. S1 selects SHA3-512.
RULED 2026-12-21 (USER). [PLAN section 9](docs/PLAN.md#9-agent-adoption-discovery-and-funding)
limits S12 to local implementation, staged files and synthetic USD 0.01
checks with no public or financial action approved. These details remain
open.

| Item | Required evidence |
|---|---|
| O1 | S2 and S4 check finite cubical paths, directed budgets and indexed descent for the stated presentations. General higher quotients, arbitrary varying presentations and a mechanized soundness proof remain open. |
| O2 | S2 checks termination, coverage and bounds in its fragment. Recheck those obligations for each extension and before any lowering. The kit has runtime tree and closure limits. |
| O3 | S5 fixes one base and index profile. S6 fixes its forecast, memory and exact lookup. S7 pins and rechecks the finite decoder fields, admissibility and probability laws. General proofs remain open. A 64 MiB probe gives no general file limit. |
| O4 | All four targets have bounded fixture checks. Recheck proxy transport, loader behavior, tokenizer and grammar coverage for other consumers. The measured stock loaders refuse extra tensors. |
| O5 | S10 gives a bounded public relation, parameters, leakage and classical argument. Quantum soundness, secret programs and general forward proofs remain open. |
| O6 | S12 covers only the local discovery files, HTTP fixture and synthetic event counter. Public registry listing, deployment, funding changes, a real paid endpoint and measurement of real traffic or payments remain open and require separate approval. |

## 10. Milestones

| Slice | Deliverable |
|---|---|
| S0 | Host kit, design and plan. |
| S1 | User decisions, specification, host and loader probes. |
| S2 | Cubical kernel and refusal of unsafe programs. |
| S3 | Hashed definitions, transactions, queries and imports. |
| S4 | [Checked finite observational quotients and their duals](docs/CELLS.md). |
| S5 | [GGUF input and output, validation and semantic index](docs/GGUF.md). |
| S6 | [Typed memory, frozen C forward evaluation, keys and Gram law](docs/MEMORY.md). |
| S7 | [Exact decoder, admissibility and D9 oracle](docs/DECODE.md). |
| S8 | Native sampler and sidecar. See [TARGETS](docs/TARGETS.md). |
| S9 | [Ollama bundle and labeled stock export](docs/BUNDLES.md). |
| S10 | [Execution proofs](docs/PROOFS.md). |
| S11 | [Source tools](docs/TOOLS.md) and [matched token counts](bench/tokens/README.md). |
| S12 | [Local discovery and synthetic price checks](docs/DISCOVERY.md). |

2026-12-21 UTC. S1 specifies the work. S2 checks the finite fragment.
S3 stores and updates its definitions. S4 checks finite cells. S5
replays them from an index. S6 builds memory and checks its votes.
S7 checks exact completion laws. S8 adds native and sidecar targets.
S9 adds Ollama and stock bundles. S10 adds execution proofs. S11 adds
source tools and token counts. S12 adds a local HTTP check fixture
and counts synthetic outcomes. See [STATUS](docs/STATUS.md) and
[VALIDATION](docs/VALIDATION.md) for the boundary of the measurements.
