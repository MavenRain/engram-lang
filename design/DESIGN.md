# engram-lang domain design

> Paste the domain design below the line, verbatim. Do not edit it.

This file is the only source of the core types and the core operations of
engram-lang. `SPEC.md` sections 5 and 6 cite its sections. Do not add a core
type or a core operation that this file does not give.

When the design changes, paste the new version. Then record the change as an
open item in `SPEC.md` section 9.

---

# Typed completion as a weighted language

**What is a specialist?** Given a particular workspace, a typed hole and a finite token budget, it assigns two observations to every possible filling. *Would the compiler accept it? How much probability did the frozen model and its memory give it?* A legal completion can have zero probability. Keeping these observations separate lets a decoder explain why it has no answer.

Fix a model with finite text-token type $V$. Write $W=V^*$ for the free monoid of words, $\epsilon$ for its unit and $A=V+\mathbf 1$ for actions. Write $\mathsf{end}$ for the extra action. It closes the hole and never becomes source text. Put $Q=\mathbf Q_{\geq 0}$, the nonnegative rationals.

## The central equation

For goal $g$, budget $B$, compiler interpretation $K$, frozen predictor $F$ and example memory $M$, define

$$
\boxed{\displaystyle
  S_{g,B} =
    \mathsf{gate}(\mathsf{fits}_B\land\mathsf{accept}_{K,g})
    \ \odot\ 
    \mathsf{score}(\mathsf{words}(\mathsf{predict}_{K,g,F,M})) .}
$$

Each factor is a function of a **complete word** $u$. The product is pointwise. The test $\mathsf{fits}_B(u)$ decides $|u|\le B$. The compiler interprets a word as a judgment. The predictor interprets it as the probability of emitting exactly that word and then ending, starting at $\epsilon$. A decoder will follow from this equation.

## The two observations form one algebra

Use $\mathsf T(b)=\mathsf{Path}\ \mathbf 2\ b\ \top$. The coefficient type is

$$
 E=\sum_{b:\mathbf 2}\ \sum_{z:Q}\bigl((z>0)\to\mathsf T(b)\bigr),
 \qquad \mathsf{Series}=W\to E.
$$

Suppressing the proposition-valued last component, the operations are

$$
\begin{aligned}
 (b,x)\oplus(c,y)&=(b\lor c,x+y), & 0_E&=(\bot,0),\\
 (b,x)\otimes(c,y)&=(b\land c,xy), & 1_E&=(\top,1),\\
 \mathsf{gate}(b)&=(b,[b]), & \mathsf{score}(x)&=(\top,x).
\end{aligned}
$$

Here $[b]$ is zero or one in $Q$. These operations restrict the product semiring. For example, a positive product has two positive factors. The proof field is a proposition, so the semiring paths reduce to the two coordinate paths. Write $\odot$ for pointwise $\otimes$.

The two projections are **legality** and **mass**. In particular, $\mathsf{score}(0)=(\top,0)$ is different from $0_E$. For a finite collection of alternatives, $\bigoplus$ asks whether *any* alternative is legal and adds their masses.

This follows [Elliott's denotational design principle](https://conal.net/papers/type-class-morphisms/) and his [weighted account of languages](https://conal.net/papers/convolution/). The types and equations below are a proposed design in mathematical cubical notation. They have not been machine checked.

\newpage

# 1. What the compiler knows

Let $w:\mathsf{World}$ identify immutable repository revisions, the working overlay, dependencies, build configuration and compiler semantics. A request names a project in $w$. Its goal is an indexed object

$$
 g:\mathsf{Goal}(w)
   = \sum_{\Gamma:\mathsf{Ctx}(w)}
     \sum_{\tau:\mathsf{Ty}(w,\Gamma)}
       \mathsf{Hole}(w,\Gamma,\tau).
$$

A hole includes the left and right source context and a fixed rendering convention. $\mathsf{plug}_g(u)$ inserts the detokenized bytes of $u$ at that site. Parsing and elaboration include the surrounding source. This accounts for tokens that cross lexical boundaries, incomplete identifiers and declarations introduced during generation.

## The judgment comes before the index

$$
\begin{aligned}
 \mathsf{Good}_g(u)
  &=\left\|\sum_{e:\mathsf{Term}(w,\Gamma,\tau)}
       \mathsf{Elaborates}_w(\mathsf{plug}_g(u),g,e)\right\|_{-1},\\
 \mathsf{Solution}_{g,B}
  &=\sum_{u:W} (|u|\le B)\times\mathsf{Good}_g(u).
\end{aligned}
$$

The elaboration relation includes any required whole-file checks. Propositional truncation makes two derivations of one accepted word count once. Distinct token sequences rendering the same text remain distinct events. For a distribution on source text, push the result forward along rendering by summing the masses in each fiber.

**Decidability is an input.** Assume a terminating decision for this judgment on the chosen domain. For a compiler with timeouts one can instead specify success of a fixed bounded check as the judgment. A timeout alone cannot establish that the original judgment is false.

## A knowledge base denotes answers to typed questions

$$
\begin{aligned}
 \mathsf{Question}_g &=
       \mathsf{check}(u:W)\ \mid\ \mathsf{site}(h:W),\\
 \mathsf{Reply}_g(\mathsf{check}\ u)&=\mathsf{Dec}(\mathsf{Good}_g(u)),\\
 \mathsf{Reply}_g(\mathsf{site}\ h)&=\mathsf{Site}_w(g,h),\\
 \mathsf{Knowledge}_g&=\prod_{q:\mathsf{Question}_g}\mathsf{Reply}_g(q).
\end{aligned}
$$

$\mathsf{Dec}(P)=P+(P\to\mathbf 0)$. The Boolean of the first reply is $\mathsf{accept}_{K,g}(u)$. A site gives canonical scoped declarations with their types, residual obligations and relevant examples. It may report ambiguity or missing information. Only the check decides final membership.

For an index $I$ built from $w$, the specification is a single path in $\mathsf{Knowledge}_g$ from $\mathsf{ask}_I$ to the reference answers. Thus implementations may change layout freely. A change in the prompt's observable ordering needs its own justification.

\newpage

# 2. How the compiler guides a prefix

The exact type constraint after history $h$ is a language of *suffixes*

$$
 H_h:W\to\mathbf 2,\qquad H_h(u)=\mathsf{accept}_{K,g}(hu).
$$

Closing now observes $H_h(\epsilon)$. Consuming a token observes the function $u\mapsto H_h(tu)=H_{ht}(u)$. Both come from the same judgment. Failure to close now says nothing in general about whether a suffix can succeed.

## A concrete interpretation of a site

One possible site is a finite set of open elaboration alternatives, with a separate unknown case. Each alternative $s$ contains a local context $\Delta_s$, an unfinished lexical fragment, a required type $\tau_s$, residual constraints and a typed scope. For an identifier hole a useful query is

$$
\begin{aligned}
 \mathsf{Decl}_s &=
   \sum_{d:\mathsf{Symbol}(w,\Delta_s)}
          \mathsf{DeclaredScheme}(w,\Delta_s,d),\\
 \mathsf{Uses}_s(d,\sigma) &=
   \sum_{\theta:\mathsf{Instantiation}(\sigma)}
      \mathsf{Checks}_s(d,\sigma[\theta],\tau_s),\\
 \mathsf{Candidates}_s &=
   \sum_{p:\mathsf{Decl}_s}\left\|\mathsf{Uses}_s(p)\right\|_{-1}.
\end{aligned}
$$

The check accounts for scope, expected use and outstanding constraints. Keep $\mathsf{Uses}$ when the caller wants a particular instantiation. Truncate only to ask about membership. A descriptor for retrieval might retain the receiver's interface and the result type. Unknowns may widen the search. This query describes existing declarations. New binders, alternative parses and other expressions also have to be considered before ruling out a continuation.

## A sufficient law for safe early pruning

Suppose an incremental analyzer has state $x$, transition $\mathsf{feed}$ and an upper bound $U_x:W\to\mathbf 2$ on possible suffixes. Let $\subseteq$ mean pointwise implication of truth. It suffices to prove

$$
 H_\epsilon\subseteq U_{x_0},\qquad
 (\lambda u.\,U_x(tu))\subseteq U_{\mathsf{feed}(x,t)} .
$$

Induction gives $H_h\subseteq U_{x_h}$. A proof that the child upper bound is empty within the remaining budget rules out its token. An unknown state can always return the universal upper bound. At end, use the exact check.

For example, suppose $\mathsf{log}$ returns unit but $\mathsf{login}$ returns a Boolean. At a Boolean hole, the bytes of $\mathsf{log}$ still admit the suffix $\mathsf{in}(\ldots)$. Pruning those bytes on the type of the shorter name would violate the upper-bound law.

\newpage

# 3. A memory denotes a finite measure

Choose a feature space $D$ with a fixed tokenizer, frozen model, layer, input convention and dimension $d>0$. Its keys are nonzero integer vectors

$$
 \mathsf{Key}_D =
   \sum_{x:\mathsf{Fin}(d)\to\mathbf Z}\left(\sum_i x_i^2>0\right).
$$

One may clear a positive common denominator separately for each rational vector. This preserves its direction. If the feature extractor rounds, the exact semantics refer to those rounded features. Treat a zero vector as an absent key.

An occurrence has a source identity, a typed site descriptor in a shared interface vocabulary, a key and the action that actually followed the observed prefix. Keys use **only the preceding context** and any right context also available at prediction time. The next token is the label. A provenance policy selects eligible revisions and prevents counting the same occurrence twice.

$$
\begin{aligned}
 \mathsf{Example}_D
   &=\mathsf{Origin}\times\mathsf{Descriptor}\times\mathsf{Key}_D\times A,\\
 \mathsf{Memory}_D&=\mathsf{Bag}(\mathsf{Example}_D),\\
 \mathsf{Counts}&=A\to Q,\qquad
 \mathsf{Dist}(X)=\sum_{p:X\to Q}\mathsf{Path}\ Q\ \left(\sum_x p(x)\right)\ 1.
\end{aligned}
$$

Here $X$ is finite. A bag is the free commutative monoid, so multiplicity matters and insertion order does not. Distinct source occurrences of the same idiom provide distinct evidence. For a family of repositories, combine the selected bags **before** neighborhood selection. Reuse cross-project examples only through compatible descriptors and the same feature space.

## What a lookup means

Let $s_h=K(\mathsf{site}\ h)$. Eligibility is a decidable policy on $s_h$ and a descriptor, for example scope and receiver-type compatibility. It affects votes only. At key $x$, let $N$ contain the eligible occurrences $e$ for which **strictly fewer than** $k$ eligible occurrences have larger cosine with $x$. This includes every tie at the boundary. Put $N=\emptyset$ when the key is absent or $k=0$.

$$
 v_h=\sum_{e\in N}
        \kappa(\cos(x,e.\mathsf{key}))\,\delta_{e.\mathsf{next}},
 \qquad \kappa(c)=\max(0,c)^2 .
$$

The unit mass $\delta_a$ gives one to $a$ and zero elsewhere. For a fixed neighborhood this sum is the unique additive extension of individual votes. Top-$k$ selection itself is not additive. An index must preserve the selected multiset or its resulting counts.

This specializes [nearest-neighbor language modeling](https://arxiv.org/abs/1911.00172). The kernel, tie policy and prior on the next pages are explicit design choices. Constructing the bag requires frozen forward evaluations and no parameter updates.

\newpage

# 4. Calculate cosine in a cyclotomic ring

The meaning of similarity is ordinary cosine on the specified keys. Here is one exact realization. Fix a power of two $n\ge d$. Use the [cyclotomic polynomial](https://mathworld.wolfram.com/CyclotomicPolynomial.html) $\Phi_{2n}=X^n+1$. Indeed every root of $X^n+1$ has order dividing $2n$ but not $n$, forcing order $2n$.

$$
\begin{aligned}
 R_n&=\mathbf Z[X]/(\Phi_{2n}),&
 P_x&=\sum_{i=0}^{d-1}x_i X^i,\\
 P^\ast(X)&=P(X^{-1}),&
 \mathsf{ct}(P)&=[X^0]\mathsf{rem}_{X^n+1}(P).
\end{aligned}
$$

The involution is well defined since $X^{-1}=-X^{n-1}$. For $i,j<d$ the difference $i-j$ has magnitude below $n$. Thus $\mathsf{ct}(X^{i-j})=[i=j]$, including negative differences. By bilinearity,

$$
 \boxed{\mathsf{ct}(P_xP_y^\ast)
 =\sum_{i,j}x_i y_j[i=j]=\sum_i x_i y_i.}
$$

## The representation law

Use $\mathsf{Gram}=\mathbf Z\times\mathbf Z_{>0}\times\mathbf Z_{>0}$ and bundle the three observations with the same inputs into one law

$$
\begin{aligned}
 \mathsf{gramPath}:\prod_{x,y:\mathsf{Key}_D}
    \mathsf{Path}\ \mathsf{Gram}\quad
    &\big(\mathsf{ct}(P_x P_y^\ast),\mathsf{ct}(P_x P_x^\ast),
                                   \mathsf{ct}(P_y P_y^\ast)\big)\\
    &\big(x\cdot y,x\cdot x,y\cdot y\big).
\end{aligned}
$$

The previous calculation at $(x,y),(x,x),(y,y)$ gives the three coordinates of this path. Positivity transports from the key proofs. For a resulting triple $(m,a,b)$,

$$
 c=\frac{m}{\sqrt{ab}}, \qquad
 \kappa(c)=\frac{\max(0,m)^2}{ab}\in Q .
$$

For exact ordering, compare signs first. For two positive scores compare $m_1^2 a_2 b_2$ with $m_2^2 a_1 b_1$. Reverse that comparison for two negatives. Two zeros tie. The same triple therefore suffices for ranking, ties and votes. No floating-point square root is needed.

**Arithmetic boundary.** The cyclotomic computation yields an exact representation of the cosine. The normalized real need not belong to this ring. For example, the cosine of $(1,0)$ and $(1,1)$ is $1/\sqrt{2}$. A modular implementation must first justify exact signed reconstruction, including sufficient range for the comparisons. An approximate index owes a separate error contract.

\newpage

# 5. From observations to word weights

The predictor sees the current prefix $h$, the goal and the site $s_h$. The type of the model interface makes the two frozen observations explicit

$$
 F_g:\prod_{h:W}\mathsf{Site}_w(g,h)\to
        \mathsf{Dist}(A)\times(\mathbf 1+\mathsf{Key}_D).
$$

Write $(b_h,x_h)=F_g(h,s_h)$. The input convention can render a small canonical selection of compiler facts into the prompt. Its choice is part of the predictor. $b_h$ denotes the normalized finite-precision masses exposed by that interface, viewed as rationals. This avoids assuming decidable equality of arbitrary constructive reals.

## Combine evidence once at each history

For a fixed prior strength $\alpha:\mathbf Q_{>0}$, require each action to receive the frozen predictor's pseudocount plus the empirical vote. Normalization determines a unique forecast

$$
 p_h(a)=\frac{\alpha b_h(a)+v_h(a)}{\alpha+V_h},
 \qquad V_h=\sum_{a:A}v_h(a).
$$

The denominator is positive. Summing the numerator gives $\alpha+V_h$. Thus $p_h$ inhabits $\mathsf{Dist}(A)$. When the votes vanish $p_h=b_h$. Otherwise this is interpolation with memory share $V_h/(\alpha+V_h)$. Eligibility influences preference. It never supplies a typing derivation.

## Extend a forecast to complete words

The meaning of $\mathsf{words}(p)$ at history $h$ is the unique family $G_h:W\to Q$ satisfying

$$
 G_h(\epsilon)=p_h(\mathsf{end}),\qquad
 G_h(tu)=p_h(t)\,G_{ht}(u).
$$

Existence and uniqueness follow by induction on $u$ with $h$ generalized. An explicit end action prevents counting a prefix event as if it were a complete word. For remaining budget $r$, define the fresh residual at $h$ by

$$
 R_{h,r}(u)=
   \mathsf{gate}\big((|u|\le r)\land\mathsf{accept}_{K,g}(hu)\big)
     \otimes\mathsf{score}(G_h(u)).
$$

The central equation is $S_{g,B}=R_{\epsilon,B}$. This is a finite subprobability on $\mathsf{Solution}_{g,B}$ with each accepted word carrying mass $G_\epsilon(u)$. To see the bound, first drop the check. At $r=0$ the mass is $p_h(\mathsf{end})\le 1$. At $r+1$ it is bounded by $p_h(\mathsf{end})+\sum_t p_h(t)=1$. Reinstating the check only decreases it.

At the budget boundary the generator must still score the end action. Forcing its probability to one there would define another distribution.

\newpage

# 6. Derive the decoder

For a series $L$, let $\partial_t L=\lambda u.\,L(tu)$. Its one-step observations and their inverse are

$$
\begin{aligned}
 \mathsf{out}&:\mathsf{Series}\simeq E\times(V\to\mathsf{Series}),\\
 \mathsf{out}(L)&=(L(\epsilon),\lambda t.\,\partial_t L),\\
 \mathsf{in}(e,f)(\epsilon)&=e,\qquad
 \mathsf{in}(e,f)(tu)=f(t)(u).
\end{aligned}
$$

The inverse paths use word cases and function extensionality. In particular, $\partial_t(L\odot J)=\partial_tL\odot\partial_tJ$ by evaluation. This uses the pointwise product. The decoder is the observation of the product, so a single step advances both the type constraint and the weighted prediction.

## Calculate the observations

Write $b=\mathsf{accept}_{K,g}(h)$, $e_h=\mathsf{gate}(b)\otimes\mathsf{score}(p_h(\mathsf{end}))$ and $x\star L=\lambda u.\,\mathsf{score}(x)\otimes L(u)$. Then

$$
\begin{aligned}
 \mathsf{out}(R_{h,0})&=(e_h,\lambda t.\,0),\\
 \mathsf{out}(R_{h,r+1})&=(e_h,\lambda t.\,p_h(t)\star R_{ht,r}).
\end{aligned}
$$

For the second line, evaluate at $tu$. The length test becomes $|u|\le r$, the judgment is about $(ht)u$ by associativity, and $G_h(tu)=p_h(t)G_{ht}(u)$. These are precisely the three factors on the right. The scale $0\star L$ retains all of $L$'s legal words.

## Fold over all possible tails

Let $(C_{h,r},Z_{h,r})=\bigoplus_{|u|\le r} R_{h,r}(u)$, omitting the proof field. Partition the words into $\epsilon$ and the disjoint first-token fibers. At $r+1$ this gives

$$
\begin{aligned}
 C_{h,r+1} &= b\lor\bigvee_{t:V}C_{ht,r},\\
 Z_{h,r+1} &= [b]p_h(\mathsf{end})+\sum_{t:V}p_h(t)Z_{ht,r}.
\end{aligned}
$$

At zero budget both indexed terms vanish. The first coordinate decides

$$
 \mathsf{T}(C_{h,r})\ \simeq\
 \left\|\sum_{u:W}(|u|\le r)\times\mathsf{Good}_g(hu)\right\|_{-1}.
$$

Finite enumeration and the decision procedure prove this equivalence. In particular, a proposed text token is viable exactly when its child has some well-typed continuation. A token need not be a complete identifier or even form a parseable prefix in isolation.

\newpage

# 7. Normalize only where justified

Collect the coefficient of each possible first action. Use $\mathsf{ok}$ and $\mathsf{mass}$ for the projections from $E$ and $\mathsf{tot}$ for the finite $\oplus$-sum of a residual.

$$
\begin{aligned}
 J_{h,r}(\mathsf{end}) &= e_h, \qquad J_{h,0}(t)=0_E,\\
 J_{h,r+1}(t)&=\mathsf{score}(p_h(t))\otimes\mathsf{tot}(R_{ht,r}),\\
 \mathsf{Live}_{h,r}&=\sum_{a:A}\mathsf T\big(\mathsf{ok}(J_{h,r}(a))\big).
\end{aligned}
$$

For $j:\mathsf{Live}_{h,r}$, write $m(j)=\mathsf{mass}(J_{h,r}(\pi_1 j))$. An end choice witnesses acceptance now. A text choice witnesses a possible completion. Proof components contribute no multiplicity.

## A total type for the next observation

Suppress $h,r$ in $C,Z,\mathsf{Live}$. The decoder returns one of the three summands

$$
\begin{aligned}
 \mathsf{Step}_{h,r}={}&
    \neg\mathsf T(C)\\
 &+\big(\mathsf T(C)\times\mathsf{Path}\ Q\ Z\ 0\big)\\
 &+\sum_{\_:Z>0}\sum_{q:\mathsf{Dist}(\mathsf{Live})}
   \mathsf{Path}\ (\mathsf{Live}\to Q)\
      (\lambda j.\,Z\,q(j))\ m .
\end{aligned}
$$

The cases are **no legal completion**, **legal but unsupported**, and **a certified next-action distribution**. In the last case $q(j)=m(j)/Z$ is forced. Proof irrelevance and the coefficient invariant imply $\sum_j m(j)=Z$. Thus $q$ normalizes and assigning positive mass to an illegal action is unrepresentable.

## Why the decoder implements the meaning

Let $\mathsf{emit}_{h,r}$ be the distribution obtained by recursively taking a step from a positive-mass node, following only positive-probability branches. Every such text branch has $Z_{ht,r-1}>0$, so recursion is defined and decreases the budget. Extend by zero to rejected and over-budget words. Then

$$
 \mathsf{Path}\ (W\to Q)\
 \mathsf{emit}_{h,r}\
 \left(\lambda u.\,\frac{\mathsf{mass}(R_{h,r}(u))}{Z_{h,r}}\right).
$$

For $\epsilon$ the identity is the end branch. For $tu$, a zero branch has zero mass on every tail by nonnegativity. On a positive branch the child normalizer cancels

$$
 \frac{p_h(t)Z_{ht,r-1}}{Z_{h,r}}
 \frac{\mathsf{mass}(R_{ht,r-1}(u))}{Z_{ht,r-1}}
 =\frac{\mathsf{mass}(R_{h,r}(tu))}{Z_{h,r}} .
$$

Word cases and cubical function extensionality assemble the path. This proves both type soundness relative to the stated checker and the exact conditional distribution.

\newpage

# 8. What an implementation must preserve

Use [cubical path notation](https://agda.readthedocs.io/en/stable/language/cubical.html). For a De Morgan interval $\mathbf I$ with endpoints $0,1$, write $\mathsf{PathP}\ (\lambda i.\,A_i)\ x\ y$ for a line from $x:A_0$ to $y:A_1$. Ordinary $\mathsf{Path}$ uses a constant family. In particular, $(\mathsf{funExt}\ p)\ i\ x=p(x)\ i$.

## One evaluation law for a concrete machine

Let $X$ be a concrete state type, $o:X\to E\times(V\to X)$ its observation and $\mu:X\to\mathsf{Series}$ its proposed meaning. A state may carry a parser, type constraints, a model cache, a memory index and a prefix weight. The representation must make this square commute

$$
\begin{aligned}
 \mathsf{preserve}:\prod_{x:X}
   \mathsf{Path}\ \big(E\times(V\to\mathsf{Series})\big)\quad
   &\mathsf{out}(\mu(x))\\
   &\big(\pi_1(o(x)),\lambda t.\,\mu(\pi_2(o(x))(t))\big).
\end{aligned}
$$

For a start state $x_0$ require $\mathsf{Path}\ \mathsf{Series}\ (\mu(x_0))\ S_{g,B}$. The two conditions characterize all observable word coefficients by induction on a word. In particular a child must retain its incoming scale. Dropping it would implement a different coalgebra.

## Why a dependent path matters

For a series $L$ supported on words of length at most $B$, let $\mathsf{Branches}(L)$ sum its coefficients by first action, with the empty word assigned to end. Define $\mathsf{Step}(L)$ from these branch coefficients as in section 7. The three cases and normalization give a function $\mathsf{step}:\prod_{L:\mathsf{Series}_{\le B}}\mathsf{Step}(L)$.

Suppose $\ell:\mathsf{Path}\ \mathsf{Series}_{\le B}\ L_0\ L_1$ is proved by replacing the reference compiler, the memory lookup or the arithmetic. Then

$$
\begin{aligned}
 \mathsf{stepPath}(\ell)&:
   \mathsf{PathP}\ (\lambda i.\,\mathsf{Step}(\ell\,i))\
     (\mathsf{step}(L_0))\ (\mathsf{step}(L_1)),\\
 \mathsf{stepPath}(\ell)\ i&=\mathsf{step}(\ell\,i).
\end{aligned}
$$

The action type contains evidence indexed by the series. This line carries the distribution and its evidence together. For example, $\mathsf{gramPath}$ gives paths for **both** comparison and vote functions by congruence. Pointwise paths through selection, $p$, $G$ and the gate yield $\ell$ by function extensionality. Layout equivalence alone does not supply those paths.

## Transport across compiler representations

Two compilers may present different types of evidence. Let $e_u:\mathsf{Good}_0(u)\simeq\mathsf{Good}_1(u)$ for each word. Univalence gives the following line of solution types. The same $\ell$ as above transports their unnormalized measures $\nu_j(u,p)=\mathsf{mass}(L_j(u))$ directly

$$
\begin{aligned}
 T(i)&=\sum_{u:W}(|u|\le B)\times(\mathsf{ua}(e_u)\,i),\\
 \mathsf{measurePath}&:\mathsf{PathP}\ (\lambda i.\,T(i)\to Q)\ \nu_0\ \nu_1,\\
 \mathsf{measurePath}\ i\ (u,p)&=\mathsf{mass}((\ell\,i)(u)).
\end{aligned}
$$

Evidence equivalence preserves membership. Preserving weights also requires the predictor to agree, including the facts it actually sees.

\newpage

# 9. A worked completion

The goal has type $\mathsf{Bool}$. The names in scope include three functions

$$
 f:\mathsf{Int}\to\mathsf{Bool},\qquad
 g:\mathsf{String}\to\mathsf{Bool},\qquad
 \mathsf{log}:\mathsf{Int}\to\mathsf{Unit}.
$$

Here $g$ is a function name local to the example. In a toy vocabulary each name is one token and each of the two argument lists, $(0)$ and $(\text{""})$, is one token. There are no coercions or further productions. For budget two the accepted words are exactly $f(0)$ and $g(\text{""})$.

## First use the memory

At the root the frozen model gives each name probability $1/3$. The eligibility policy admits examples of all three in-scope functions. Take $\alpha=3$, $k=2$, query $x=(1,0)$ and ring $\mathbf Z[X]/(X^2+1)$. Each row is one occurrence. The last column is the normalized forecast.

$$
\begin{array}{c|c|c|c|c|c}
 \mathsf{next}&P_y&(m,a,b)&\cos(x,y)&\kappa&p_\epsilon\\ \hline
 f&1&(1,1,1)&1&1&4/10\\
 g&1+X&(1,1,2)&1/\sqrt{2}&1/2&3/10\\
 \mathsf{log}&1-X&(1,1,2)&1/\sqrt{2}&1/2&3/10
\end{array}
$$

For example, $(1+X)^\ast=1-X$ and $(1+X)(1-X)=2$. The two tied rows both qualify for the second position. The pseudocounts are $(1,1,1)$, votes are $(1,1/2,1/2)$ and the sum is five.

## Then account for the rest of the program

Suppose the forecast after $f$ assigns $1/4$ to $(0)$ and $3/4$ to the string argument. After $g$ the string argument is certain. End has probability one after an argument list. Neither argument rescues $\mathsf{log}$ at a Boolean goal. Thus

$$
\begin{aligned}
 (Z_{f,1}, Z_{g,1}, Z_{\mathsf{log},1})&=(1/4,1,0),\\
 (m_f,m_g,m_{\mathsf{log}})&=(1/10,3/10,0),\\
 Z_{\epsilon,2}&=2/5,\qquad
 (q_f,q_g,q_{\mathsf{log}})=(1/4,3/4,0).
\end{aligned}
$$

**The preferred name changes.** Simply deleting $\mathsf{log}$ and renormalizing gives $(4/7,3/7,0)$, favoring $f$. Conditioning on successful completion favors $g$. Both methods can be type sound. They implement different probability laws. The analogous distinction for grammar constraints is studied in [Grammar-Aligned Decoding](https://arxiv.org/abs/2405.21047).

\newpage

# 10. Sharing work without changing the answer

**Which histories can no future observation distinguish?** Fix a workspace, goal, memory and budget. The finite observational quotient is available to both the constructor that appends tokens and the observer that reads possible futures.

$$
\begin{aligned}
 D_h(u)&=S_{g,B}(hu),\\
 h\sim k&=\mathsf{Path}\ \mathsf{Series}\ D_h\ D_k,\\
 \mathsf{State}_{g,B}&=W/{\sim}\quad\text{(set quotient)}.
\end{aligned}
$$

$\mathsf{Series}$ is a set since $E$ is a set. Function extensionality identifies the path above with agreement on **every** suffix. Applying $\partial_t$ to the path proves $ht\sim kt$. Thus $[h]\mapsto[ht]$ and $[h]\mapsto D_h(\epsilon)$ descend to the quotient. Reading a word from $[\epsilon]$ and observing its output recovers exactly $S_{g,B}$.

Every prefix longer than $B$ has the zero derivative. There are therefore at most $1+\sum_{i=0}^B |V|^i$ states, including the dead state. Equality can be decided by comparing the finitely many suffixes of length at most $B$. Finiteness alone says little about size. Unbounded histories need a separate argument.

## Which weight is cached?

Let $\rho(h)$ multiply the forecast probabilities of the text tokens in the prefix, excluding end. For $|h|\le B$ the relationship is

$$
 D_h=\rho(h)\star R_{h,B-|h|}.
$$

This follows by induction on $h$. For $\rho(h)>0$ normalization cancels the scale. If a user forces a zero-probability prefix, restart from the fresh residual $R$ at that prefix. $D_h$ still knows the legality of every suffix but it has lost their relative masses. Equal expected types alone do not justify sharing model or memory state.

## Three ways to realize the design

1. **Exact reference.** Fold the finite tree to obtain $C,Z$ and the step distribution. Time can grow exponentially with the budget. A compiler may prune a branch as soon as it proves no extension can be accepted.
2. **Exact samples.** Independently draw from $p$ until end or budget overflow. Reject an overflow or a rejected word and restart from the root. For $Z>0$ each trial succeeds with probability $Z$, so the expected trial count is $1/Z$. Rejecting early on a sound impossibility proof preserves this law. A finite retry limit needs a separate inconclusive result.
3. **Practical approximation.** Estimate remaining mass or restrict only by certified impossibility, then recheck at end. This can preserve soundness while changing preferences. Report any search cutoff explicitly. A failed search does not prove emptiness.

All three representations can change while preserving the same contract. Adding examples or changing a repository revision generally changes the denotation and requires a fresh cache identity.
