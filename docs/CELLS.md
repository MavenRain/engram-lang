# Cells and bounded series

S4, 2026-12-18. See [SPEC section 4](../SPEC.md#4-structures-and-finite-observations)
and the [finite kernel](KERNEL.md). All examples use `build/engram`.
The kit driver has a different language.
The [execution argument](PROOFS.md) checks arithmetic on the public
finite trace. It adds no former, truncation or equality rule.
The [exact decoder](DECODE.md#guest-observations) uses this series
representation for the guest. The separate model search uses the same
coefficient rules with a larger bounded table.

## Observe a quotient

```
build/engram eval test/engram/cells.lang ordered
build/engram eval test/engram/bags.lang visible
build/engram check test/engram/reject/cell-erase.lang
```

The first answer is `(1, 2)`. The word observation remembers the
first letter. Thus ab and ba differ. The second is
`((2, 1), (2, 0))`. The bag counts zero, one or at least two of
each letter. Eligibility keeps both copies of the first letter.
The last command gives `REFUSE_DESCENT`. Here a and ab agree.
Deleting a would send them to the empty word and b, which differ.

## Formation, introduction and equality

The two types of presentations are `FreeMon G O` and `Bag G O`.
Both G and O need complete finite enumerations. G can be empty.
O has at least one point. Use a fixed presentation of their types.
A term at either type has the following introduction rule.

```
z   : O
gen : G -> O
mul : O -> O -> O
dec : O -> O -> Bool
--------------------------------------------
pack z gen mul dec : FreeMon G O   (or Bag G O)
```

[The checker](../src/engram/cells.c) requires both unit equations,
associativity on all triples and, for bags, commutation on all pairs.
At every pair the result of dec must agree in both directions with
point equality in O. The checker enumerates O. It verifies generator
images, products and the exact range. Start at z and repeatedly
prefix a generator. Every point of O must occur.

These tests give a finite presentation by transition equations.
Write J for the observation of a mathematical word.

```
J(eps) = z
J(g w) = mul (gen g) (J w)
J(u v) = mul (J u) (J v)
```

The last law follows by induction on u, using the unit and
associativity checks. Commutation makes adjacent swaps invisible
in a bag. Any proposed further equation must hold as a checked path.
Equal observations are a congruence on both sides. The size of O
bounds the number of classes. It places no length bound on words.

Presentations are values. For example, a dependent pair can contain
p and a class of `W p`. Presentations of the same type compare by
unit, generator images and products. The decision table is forced.
Class types compare the entire typed presentation. Two algebras of
the same size can have different equations.

| Term | Required input or result | Computation |
|---|---|---|
| `W.empty` | Expected `W p` | Unit class |
| `pure g` | Expected `W p`, g in G | Class of gen g |
| `W.mul x y` | Same monoid | Product class |
| `W.obs x` | Class of the displayed presentation | Its observation in O |
| `W.eq x y` | Same class type | Bool deciding equality |

For example, the following is the complete parity presentation.

```
def differentBit : Bool -> Bool := fun (x : Bool) => boolIf x false true
def xor : Bool -> Bool -> Bool :=
  fun (x : Bool) => fun (y : Bool) => boolIf x (differentBit y) y
def sameBit : Bool -> Bool -> Bool :=
  fun (x : Bool) => fun (y : Bool) => differentBit (xor x y)
def tag : Bool -> Bool := fun (x : Bool) => x
def parity : Bag Bool Bool := pack false tag xor sameBit
def Bits : Type 0 := W parity
def eps : Bits := W.empty
def one : Bits := pure true
```

An arbitrary O cannot be cast to a class. No guest operation returns
a raw word from a class. The private ranks used for tables depend on
the checked enumeration. They never serve as guest natural numbers.

## Descent and computation

Write q(g) for `pure g`. Write xy for `W.mul x y`. For a fixed result
type C, check `step : G -> C -> C` and `z : C`. To check
`fold step z x`, construct a table F on the classes. Require

```
F(W.empty) = z
F(q(g) x) = step g (F x)
```

[The descent check](../src/engram/descent.c) starts at the unit.
Install a value on the first visit and check every subsequent value
against it. Inspect every letter at every class. Return F x only
when the table is complete. This tests collisions and cycles even
when the requested x is the unit. Induction on the representative
word gives F at its class. Generation gives uniqueness. This also
proves permutation invariance for an admitted bag fold.

For `bind f x` let T be the target monoid fixed by the required
result type. Use the unit of T and the step `f(g) y` with product in T.
For `map f x` use `pure (f g)` in T. For `Bag.eligible f x`, map a
selected generator to itself and the others to the unit of the same
bag. Selection acts on every occurrence. A given observation can
identify counts. The check refuses any selection that could expose
a difference between equal classes.

Here is why the admitted instances have the required laws.

1. The unit and one prefix equation give F(q(g)) = f(g).
2. F(xy) = F(x)F(y) by induction on a word for x. The base uses
   the unit. The step uses associativity in T.
3. With f = q the identity solves the equations. Uniqueness gives
   the right unit. For two admitted substitutions F and H,
   H after F solves the equations for g mapped to H(f(g)), by
   the product law for H. This proves associativity.
4. Relabeling is substitution by singleton images. The identity
   and composition laws for maps follow from the same proof.

These arguments require descent. They give no permission to apply a
new substitution without checking it. [The family laws](../test/engram/cell-families.lang)
cover all two-point bag presentations over Bool and all substitutions
on a unary word quotient by parity. [Words](../test/engram/cells.lang)
and [bags](../test/engram/bags.lang) also check particular instances.

### Indexed results

For `fold step z h x`, supply a section `h : (w : W p) -> B w`.
Require z in B(empty). Check h(empty) = z. At every g,w check the
whole map and its computation.

```
step g w : B(w) -> B(q(g) w)
step g w (h w) = h(q(g) w)   in B(q(g) w)
```

Check the type even on inputs other than h w. With no letters there
is only the unit. Check the closed step annotation with both fibers
at that unit. The generator map then has empty domain.

Return h x. Compare complete results at every cube vertex. A dependent
pair includes the evidence in the fiber of its first component.
The kernel first checks the family, sections and their transports.
For a change of presentation the square of the step and the two
fiber transports must commute. Therefore the computation also holds
after transport, by the section condition and the equation at each
vertex. Use `coe` or `unglue` before applying an operation that needs
fixed coordinates. Local truncation keeps its proposition restriction.

[Indexed folds](../test/engram/indexed-fold.lang) exercise a nonidentity
loop and a change from classes to Bool. [Reindexing](../test/engram/reindex.lang)
checks the fold inside the dependent line. A step with the right
index and a different path of types in the second field fails in
[wrong-evidence](../test/engram/reject/wrong-evidence.lang).

## The bounded dual

`Series G B` describes coefficients in E at words over G. Use a known
natural B. Coefficients beyond B are the zero `gate false`. A legal
zero `score (rat 0 1)` is different. See [duals](../test/engram/duals.lang)
and [scale](../test/engram/scale.lang).

- `unfold f x` at this type needs a finite inhabited X and
  `f : X -> Prod E (G -> X)`. Start with x. Apply f at each node and
  follow its second component once per letter. The table at a word
  equals direct execution on that word by induction on its length.
  The three-argument `unfold f x w` still observes a single word.
- `Series.at s w` takes a checked word `w : Fin n -> G`. The empty
  word reads the root. Read n letters in order when n is at most B.
  Even an overlong word must check, and n must be at most 4096.
- `out s` returns the empty coefficient and derivatives indexed by G.
  The derivative at g takes w to s(gw). Its budget is B minus one,
  floored at zero. At zero every child is the zero series. The
  derivative retains the incoming scale. For example, a factor 1/4
  on a residual of mass 1/2 gives a coefficient of 1/8.
- `in e children` places e at the root and copies each child under
  its letter. Require exactly the child type above. At budget zero
  require every child to vanish. Unique decomposition by the first
  letter proves the inverse laws on this boundary.
- `A G` abbreviates `Sum G Unit`. `inl g` emits a token and enters a
  derivative when a text step is possible. `end` abbreviates the
  closing case `inr unit`. Closing observes the current coefficient.
  It consumes no token and creates no derivative. Use `either` to
  observe the two cases. The separate `Exec` judgment checks directed
  budget traces. A complete decoder trace remains a later obligation.

## Histories and the two actions

Fix a closed series s, including its alphabet, coefficients and budget.
Write R(h) for its right state and M(h) for its two-sided class.

```
R(h) = R(k)   iff s(hr)  = s(kr)  for all r
M(h) = M(k)   iff s(lhr) = s(lkr) for all l,r
```

[The history check](../src/engram/history.c) enumerates all words of
length at most B. It includes a row for all longer histories if the
alphabet has a letter. This row outputs zero and every transition
stays there. Other histories may share that row. An empty alphabet
has only the empty history.

Compare the complete row of right coefficients for each history.
Then compare the row of right classes of lh for every l. Expanding
each such class gives all pairs l,r with combined length at most B.
All other pairs have value zero. This also covers an empty context
on either side. Every comparison uses both components of E.

- `State s` holds right states. `State.start s` gives R(eps).
  `out` on R(h) gives s(h) and the function g mapped to R(hg).
  Equality at r = eps justifies the output. Equality at every gr
  justifies appending g. Two histories can agree at different depths.
  A right state therefore exposes no remaining budget.
- `W s` is the monoid of M classes. In the defining equation replace
  l by la or r by br. This proves the left and right congruences.
  Hence multiplication M(a)M(b) = M(ab) is well defined. The checker
  tests every representative pair for a common product and action.
  It verifies generation, unit and associativity on the classes.
- `State.right` sends M(h) to R(h) by choosing l = eps.
  `State.act` sends R(h), M(u) to R(hu). Varying h is safe by the
  right congruence. Varying u is safe by taking l = h in the second
  equation. Acting by the unit changes nothing. Successive actions
  by M(a) and M(b) equal the action by M(ab).
- The action by M(g) is the transition from `out`. Induction on u,
  with the unit and composition laws, recovers the action by M(u)
  from those transitions. Reading at the empty suffix now gives
  exactly s(hu). The checker compares this projection with every
  class product. A guest fold also reconstructs the action from
  the derivatives on every state of the ab example.
- Define a twist by multiplying on the left and right. Applying
  (l,r) after (a,b) gives l(axb)r = (la)x(br). Thus the second
  component composes in reverse order. No extra primitive is needed.

[Contexts](../test/engram/contexts.lang) uses support just on ab.
The right states of b and bb agree. Prefix a gives 1/3 and zero.
A right state cannot support arbitrary prepending. With support just
on aba, even separate prefix and suffix tests on b and bb agree.
[Two contexts](../test/engram/two-contexts.lang) separates them with
l = a and r = a.

## Limits and trust

The [kernel bounds](KERNEL.md#resource-checks-and-evaluation) apply
before every entry. Each enumeration has at most 64 rows. Formation of
a presentation needs the enumerations of G and O. To enumerate the
presentation type itself, write g = size(G) and n = size(O).
There are n choices for the unit. Unit rows are forced. The search
has n raised to `1 + g + (n - 1)^2` candidates. Stop before a product
would exceed 4096. Filter by the equations and reachability tests.
Too many candidates or more than 64 solutions gives an unknown size.
An individual presentation can still check.

[Series tables](../src/engram/series.c) have
`N = 1 + g + ... + g^B` entries. Require B at most 4096 and N + 1 at
most 64. Check the next product before forming `1 + g N`. Enumerate in
breadth order with root 0 and child `1 + g i + t` for token rank t.
[The full table](../test/engram/full-table.lang) reaches 64 classes.
N bounds the number of stored coefficients for one series. E itself
has no small enumeration. An open series can have symbolic coordinates.
Deciding history classes requires closed coefficients.

Work and allocation are charged. A source outside the supported
fragment can be refused. An exhausted checker returns
`INCONCLUSIVE`. Neither result proves a difference or emptiness.
No test on a partial table can establish equality. Every operation,
including a discarded branch or a hidden proof, uses the same
whole-file judgment. Class values, states and raw tables have no
printable entry. Observe them with a checked guest term.

The trusted C code implements the finite decisions. The arguments
above explain their scope. General higher quotients, unbounded
coalgebras, an arbitrary dependent substitution principle and a
mechanized soundness and resource proof remain open. The finite
observations alone give no correctness result for a complete decoder.

[GGUF replay](GGUF.md) checks the presentation and every use again.
The right action check visits every state and pair of classes. It
computes a product row once per left operand. It computes the first
action once per state and left operand. This lets both checks of the
full table fit the same work budget. No rank or table enters the
instance bytes. A checked observation can expose a Boolean, a weight
or another first-order result.

See [storage](STORE.md#s4-compatibility) for canonical identity and
[validation](VALIDATION.md) for the cases and measured results.
