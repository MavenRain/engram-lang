# The finite kernel

S11, 2026-12-21 UTC. See [SPEC](../SPEC.md) sections 2-6 for the full
contract. This guide describes the rules in [src/engram](../src/engram).
The [guest cases](../test/engram) give complete input files.
See [cells and bounded series](CELLS.md) for the S4 judgments.
See [the memory guide](MEMORY.md#guest-laws-and-examples) for S6.
The [decoder](DECODE.md#guest-observations) uses the same E and Q,
finite function tables and bounded series. It checks normalized
forecasts and exact word sums. Only a positive total admits emission.

## Judgment and trust

`build/engram check FILE` accepts a closed sequence of definitions.
Each definition must have its declared type. Every permitted argument
must yield a total result. Both arms of a choice, proofs and unused
definitions have the same safety obligations as a selected term.

`build/engram eval FILE NAME [ARGS...]` first checks the same file.
It then checks the entry, arity and external values. The [store](STORE.md)
uses these checks for hashes, database edits and imports. It checks
stored content before evaluation.
The independent `build/langc` accepts kit input
and writes Wasm. Its [overflow case](../probe/CAPABILITY.md#4-nat-and-the-safety-counterexample)
shows why a kit check cannot establish this judgment.

| Exit | Observation |
|---|---|
| 0 | Exactly `ok` for check, or a rendered value for eval. |
| 1 | The source is refused. This includes unsupported rules or bounds. |
| 2 | Bad command, file, entry or external arguments, or I/O failure. |
| 3 | `INCONCLUSIVE`. The checker cannot finish the judgment. |

A text check refusal has empty stdout. The diagnostic on stderr gives
`engram: CODE: DEFINITION: FILE:LINE:COLUMN: reason`. A dash stands for
an unknown definition or file. A signal, a timeout, a missing result
or a printed trap cannot count as acceptance or as a checked refusal.

For [check --json](TOOLS.md#check-report), use the single report on
stdout and check the same exit. Typing finishes after body checking
and entry preparation. Record a path result at type formation. A
dependent function needs path results at every row, or a checked
symbolic path result. A path in the domain alone gives no credit.
Report a completed law only on return from checking its declaration.

The trusted base is the C implementation, the host compilers, the C
library and a host with adequate memory, stack and working I/O. The
argument below explains the checks. A mechanized soundness, termination
and resource proof remains open. See [validation](VALIDATION.md) for
what was tested.

## Definitions and observations

Write `def name : type := term` in dependency order. Names start with
an ASCII letter or underscore. Digits may follow. The name `_` marks
a hole and is refused. Use `--` for line comments and parentheses for
grouping. Application binds more tightly than the right-associative
arrow. A binder scopes over its body. Repeated names in one local
scope, duplicate definitions and reserved names are refused.
The reserved cell forms, `Gram.direct` and `Key.round` accept a dot.
Each qualified name is a single token.

`syntax.c` parses the whole file. `check.c` resolves only earlier
definitions and local variables. The rules exclude self references,
forward references, recursion, axioms, holes, guest data declarations,
imports, unchecked casts and host operations. Type aliases have the
form `def Name : Type 0 := ...`. This classifier does not classify
itself. A universe path between small sets is itself a small set of
bijections.

| Form | Kernel role |
|---|---|
| `Unit`, `Empty`, `Bool` | Singleton, impossible and two-way observations. Use `unit`, `false`, `true`. |
| `Nat`, `Fin n` | Bounded counters and indices. `index` forgets a checked bound. |
| `Q`, `E` | Exact nonnegative weights and D0 coefficients. |
| `Prod A B` | Joint observation. Use `pair`, `first`, `second`. |
| `Sum A B` | Tagged observation. Use `inl`, `inr`, `either left right input`. |
| `Sigma (x : A) B` | Dependent observation. Use `pack`, `witness`, `payload`. |
| `A -> B`, `(x : A) -> B` | Maps. Use `fun (x : A) => body` and application. |
| `Trunc A` | Local mere existence. Use `squash` and restricted `truncRec`. |
| `FreeMon G O`, `Bag G O`, `W p` | Checked [presentations and classes](CELLS.md). |
| `Series G B`, `State s`, `W s` | Bounded coefficients, right states and two-sided classes. |
| `Z`, `Key d`, `Gram` | Signed coordinates, nonzero bounded integer vectors and the joint D4 observation. |
| `Origin`, `Descriptor`, `Example d v`, `Memory d v`, `Counts v` | The finite D3 instance and its exact lookup result. |

These forms act on finite observations. There is no guest operation
on hidden representatives. Products compare both coordinates. Sums
compare a tag and its payload. Sigma compares the index and the
payload in its fiber. Function comparison checks every input, or
compares symbolic bodies at a shared fresh argument. An unsupported
equality cannot establish a path.

An `either` has a declared result and both maps. A `boolIf` has a
test and both arms. `absurd` gives the unique map out of a certified
empty domain. In particular `Fin 0` has no literal. A path in a set
can establish emptiness only with evidence that its transported ends
differ. Failure to normalize, an unknown cardinality and a checker
limit supply no such evidence.

The checker enumerates up to 64 observations per table. It uses
mixed radix for dependent functions and permutations for equivalences.
A table checks every row. For larger domains it can use a symbolic
Nat, index, Boolean, unit, rational, coefficient or product. It tracks
bounds through substitution. It can substitute in discrete path ends.
More general dependency needs a checked table. Unsupported domains
are refused, even if a stronger checker could prove them safe.

## Arithmetic and finite work

Nat ranges from 0 to 18446744073709551615. `Fin n` ranges from 0 up
to but excluding a closed Nat extent n. Numerals are decimal.
`natSub` floors at zero. `natEq` and `natLe` return Bool.

For `natAdd` the upper bounds X and Y must satisfy X <= MAX - Y.
For `natMul` require Y = 0 or X <= floor(MAX / Y). These tests run
before the operation. The bounds follow by monotonicity. Subtraction
uses the upper and lower ends in opposite order. A symbolic choice
encloses both arms. Every intermediate must fit. A later zero factor
cannot discharge a prior overflow.

```
def increment : (n : Fin 18446744073709551615) -> Nat :=
  fun (n : Fin 18446744073709551615) => natAdd (index n) 1
```

The last input, 18446744073709551614, gives the largest Nat. Passing
the largest Nat as the input gives `ARG_RANGE`. Replacing the domain
with Nat and the body with `natAdd n 1` gives `ARITH_ADD` during check.

`rat x y` requires a strictly positive lower bound for y. Both limbs
are Nat. Reduction uses the greatest common divisor. Open expressions
bound the unreduced limbs. Substitution reduces newly closed fractions.
Cross products and sums must fit even if cancellation could help.
There is no observation of the unreduced representation.

`gate b` has mass one if b holds, zero otherwise. Its legality is b.
`score q` is legal even at zero. `add` uses disjunction and mass sum.
`multiply` uses conjunction and mass product. These rules preserve
the invariant that positive mass implies legality. `ok` and `mass`
project the two observations. See [weights](../test/engram/weights.lang).

`fold f z n` iterates a checked endomap over a unary word of length n.
Even at zero the map must check. For `unfold f z w`, the coalgebra
has shape `X -> Prod E (V -> X)` and w has type `Fin n -> V` for a
fixed alphabet. Start at z. Follow each derivative in order. Return
the final coefficient. The empty word observes z immediately.
Both rules require n at most 4096 and consume one remaining cell per
iteration. [Observations](../test/engram/observations.lang) tests both.
For a class in place of n, `fold` must pass the descent check.
The two-argument `unfold` tabulates a bounded series. See the
[computation rules](CELLS.md#descent-and-computation).
No other guest recursion is available.

An open key carries d bounded symbolic coordinates. The domain
contains only checked nonzero vectors. The conversion proof can use
an identity valid even at zero. To instantiate under a second key
binder, freshen its coordinate vector first. Substitute on discrete
path endpoints. Keep the existing guard on varying class assumptions.
No exhaustive enumeration of Key, Gram or Memory is assumed.
See [the shared Gram path](MEMORY.md#g-one-gram-law).

## Dedekind paths

A path dimension is a variable, `i0`, `i1`, `meet r s` or `join r s`.
This is the free bounded distributive lattice on the active axes.
The checker uses one bit per vertex. Two dimension expressions agree
exactly when their monotone truth tables agree. Distribute meets over
joins and absorb redundant terms. The minimal true supports determine
the remaining join of meets, including the two constants. This
justifies the test without adding Boolean complement to the grammar.
See [Weaver and Licata on cube categories](https://dlicata.wescreates.wesleyan.edu/pubs/wl20bicubical/wl20bicubical.pdf#page=3).

The finite interpretation assigns a set X(v) to each vertex. It also
keeps a bijection t(v) from X(0) to X(v), with t(0) the identity.
This extra information matters even when the sets are identical.
Write f . g for f after g. Then

```
transport(v,w) = t(w) . inverse(t(v))
section x      requires x(v) = t(v)(x(0))
pullback(s,t)(v) = t(s(v)) . inverse(t(s(0)))
```

The middle maps cancel on composition. Pulling back twice therefore
agrees with one composite substitution. This covers constants, unused
axes, repeated coordinates and connections. `cube.c` checks both
the vertex types and the transport. `transport.c` acts on observations.
For a dependent pair, move the index and then its payload in that
fiber. For a function, pull back its argument and push forward the
result in the original argument's fiber.

`PathP (line i => F) x y` checks x in F at zero and y in F at one.
`Path A x y` uses a constant family. A proof `line i => u` checks
a section with those boundary restrictions at **every** outer vertex.
In a set the section is unique when transport sends x to y.
`refl` requires identity transport and agreeing endpoints.
`at p r` restricts the line along r. A universe line gives a type.
A line in a family gives an element of that fiber.
`coe (line i => F) r s x` applies transport from r to s.
`compose p q` checks the shared boundary and follows p then q.
`inv p` uses the inverse bijection.

D8 writes its laws in De Morgan notation. Its displayed applications,
dependent sections and function extensionality use endpoints and
substitution. For a pointwise path p the corresponding function line
is `line i => fun (x : A) => at (p x) i`. Applying that line at i
and x gives the required pointwise value. Congruence uses application
in a line. No equation here needs a dimension reversal. A reversal
of transport uses an inverse map. A guest dimension `neg i` is refused.

### Glue and the universe

Give `Glue B (face0 r) e (face1 s) f` a base family B and one or
more face and equivalence pairs. Each equivalence is a total family
into B, restricted to the named face. Face tests are predicates.
They cannot be used as dimensions or observed as Bool. Where two
faces meet, both source types and both maps must agree. Elsewhere
the comparison with B defaults to identity.

Let g(v) send the visible fiber to B(v). The glued transport from
zero is `inverse(g(v)) . t_B(v) . g(0)`. Thus `unglue T x` applies
g and `glue T b` applies its inverse. Their composites cancel and
commute with transport. This is the finite set case of the
[Glue construction](https://arxiv.org/pdf/1611.02108#page=13).

`equiv f g : Equiv A B` checks both round trips on every enumerated
input. A symbolic identity must also prove both directions.
`ua e` gives a path in `Type 0` with e on the zero face and identity
on the one face. Hence `transport (ua e) x` computes f(x).
`pathEquiv` reads the bijection back. In this universe the two
round trips preserve the map, including a nonidentity loop.

```
def flip : Bool -> Bool := fun (b : Bool) => boolIf b false true
def swap : Equiv Bool Bool := equiv flip flip
def turn : Path (Type 0) Bool Bool := ua swap
def moved : PathP (line i => at turn i) false true :=
  line i => coe (line j => at turn j) i0 i false
```

[Paths](../test/engram/paths.lang) compares this loop with an explicit
Glue line. [Connections](../test/engram/connections.lang) takes the
diagonal of a nonconstant square. [Families](../test/engram/families.lang)
changes the representation from Bool to Fin 2.
[Evidence](../test/engram/evidence.lang) carries both indexed evidence
and a measure. [Weight drift](../test/engram/reject/weight-drift.lang)
shows that matching evidence cannot justify a changed measure.

### Local truncation

`squash x` first checks x. All such witnesses agree at `Trunc A`.
`truncRec f t` requires an annotated proposition P and checks
`f : A -> P`. The result is independent of the chosen witness.
The checker recognizes set paths, truncations, unit, empty, maps into
propositions and types of certified size at most one. It refuses
recovery of a Bool or an arbitrary universe loop. This rule leaves
ordinary observations and distinct universe paths distinguishable.

## Directed executions

`Exec start end` is a separate top-level budget judgment. `close`
requires equal budgets. In `exec i j => body` each `branch` checks
both Nat arms. The checker visits the ordered vertices of a twisted
cube. Adding an axis reverses the old order in the zero face, then
takes the original order in the one face. See [Pinyo and Kraus,
Definition 17](https://arxiv.org/pdf/1902.10820#page=10).

```
def square : Exec 3 0 := exec i j => branch j (branch i 2 3) (branch i 1 0)
```

In (i,j) order the vertices are (1,0), (0,0), (0,1), (1,1).
Their budgets must be 3, 2, 1, 0. Every consecutive transition
consumes exactly one unit from a positive budget. The first and
last values must match the declaration. A directed coordinate
cannot enter a path. Execution has no inverse or equality eliminator.
This checks budget traces only. The separate [execution verifier](PROOFS.md)
checks the full finite decoder and its arithmetic argument.

## Resource checks and evaluation

| Bound | Limit |
|---|---|
| File, tokens, bytes per token | 1 MiB, 65536, 95 |
| Definitions, operands per application | 1024, 32 |
| Parser nesting, normalized tree depth, transport depth | 96 each |
| Active path axes, directed axes | 6 each |
| Enumerated rows per domain, fold steps or word length | 64, 4096 |
| Expanded nodes per observable result | 4095 |
| Checker arena, charged work | 128 MiB, 4000000 charges |

Cell ranges, alphabets and state tables use the same row limit.
A bounded series reserves one row for a longer word. Exact cardinality
is required for the generator and observation types. A large space of
presentations can have unknown cardinality. This gives no proof of
emptiness. The checks include all step inputs and proof arguments.

Every definition uses earlier checked values. Syntax descent, finite
enumeration and bounded iteration account for the guest work.
The checker uses a monotone arena and charges allocation and recursive
work. It checks sizes before allocating. Arena, work and normalization
exhaustion are inconclusive. Charges are internal units. There is no
wall-clock assumption in a negative judgment.

`output.c` checks every supported entry before acceptance. Inputs
are Nat or Fin decimals, `true` or `false`, or `unit`. Results can be
Nat, Fin, Bool, Unit, Q, E, or products and sums of observable types.
Types, proofs, functions as results and execution evidence stay in
the kernel. Presentations, classes, states and series also stay there.
Observe them in the guest first. A request to print one gives `ENTRY`.

The checker follows every input table row. It checks free variables,
bounds, denominator positivity and the expanded result size. It checks
residual scalar operations again from their operand intervals. This
includes both choices. The evaluator needs only the selected rows,
the supplied scalars and this checked tree. Each node contributes at
most 20 bytes. A fixed buffer holds 20 times 4095 bytes and a newline.
There is no allocation from the checker arena during result execution.

## Limits of the claim

This is a finite set interpretation with a universe of sets and
computing paths. It does not implement arbitrary higher types, a
general composition syntax for open boxes or arbitrary partial
Glue data. The kit's `Eq`, `Option`, `List`, filter and domain
families are unavailable. Unchecked `pure`, `map` and `bind` give
`REFUSE_DESCENT`. The [cell rules](CELLS.md) check admissible instances.
They require fixed coordinates for a presentation. To use a changing
representation, transport it or eliminate Glue first.
The finite examples do not prove D8 for a decoder. Each extension
must preserve the storage and import checks.
[GGUF replay](GGUF.md) repeats the guest judgment before publishing
an index. A path witness can erase only after that check. Execution
proofs and the forward pass still need their own checks.
