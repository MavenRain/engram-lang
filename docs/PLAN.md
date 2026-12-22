# engram-lang plan

Slice S12, 2026-12-21 UTC. USER marks a requirement or a user choice.
Section 1 records the answers. The other design choices are proposals.

## 1. Requirements and fixed choices

1. USER. Input: a base GGUF model and a program in engram-lang. Output: a
   frozen GGUF model with compiler-derived knowledge and type-indexed
   nonparametric memory. The output supports type-directed probabilistic
   decoding. It packages all that a consumer needs to use it directly, for
   example with Ollama or llama.cpp.
2. USER. Semantic index: symbols, type signatures, scopes, dependencies,
   declarations, obligations and compiler-derived relations.
3. USER. Nonparametric memory: contextual feature vectors, next-token
   identities, typed site descriptors, provenance and similarity indexes.
4. USER. Decoding specification: cyclotomic representation, similarity
   kernel, retrieval policy, interpolation parameters and admissibility
   rules.
5. USER. The denotational design is `design/DESIGN.md`.
6. USER. The compiler refuses each program that can cause a run-time error.
7. USER. TinyCC is the host language.
8. USER. The only type formers are first-class finite observational
   quotients of cell monads and their duals.
9. USER. The kernel is univalent, Dedekind and cubical. It keeps Glue,
   computational paths and local truncation. Twisted intervals are the
   computational interval. Twisted finite monoids give bidirectional
   observation.
10. USER. GGUF targets: all four targets in section 7 (answer of 2026-12-18).
11. USER. Strive to give a way to prove each program execution in zero
    knowledge, with post-quantum security and no lattice assumption.
12. USER. Typed, resolved and checked definitions are in one portable file. A
    hash identifies each definition. Names are metadata. A rename costs
    constant time with respect to callers. Text is input.
13. USER. Programs can import definitions from other programs.
14. USER. An update is one checked transaction. Typing is reused for
    unchanged types. All affected tests, contracts and proofs must pass.
    Diagnostics and queries are precise.
15. USER. Agent adoption: one canonical form for each operation and a
    `langc fmt` printer; `langc check --json` with fix hints and progress
    counts; a SKILL.md with 3 to 5 graded examples; an MCP server in TinyCC
    (`langc mcp`); AGENTS.md and a README table that says when to use the
    language; a token-count comparison against Python and Rust; discovery
    (MCP registries, an OpenAPI description, the price in the 402 response);
    paid tools at about 0.01 to 0.20 USD for each use; funding files; a
    measurement of actual agent traffic and payments before larger work.
16. USER. Name: engram-lang. The repository is public.

### S1 decisions

The numbers match the questions in section 12.

1. USER 2026-12-18. Use Dedekind dimensions for `Path` and `PathP`.
   Use twisted directed dimensions for executions.
2. USER 2026-12-18. The typed holes are in engram-lang itself.
3. USER 2026-12-18. Put memory keys in extra tensors. Put the rest in
   GGUF metadata.
4. USER 2026-12-18. Write the forward pass in our own C code for all
   models, including fixtures.
5. USER 2026-12-18. Round hidden states to fixed point with a declared
   scale to form integer keys.
6. USER 2026-12-18. The tests generate a tiny GGUF fixture.
7. USER 2026-12-18. Start with an exact scan only.
8. USER 2026-12-18. Use a FRI STARK for execution proofs.
9. USER 2026-12-18. Prove the compile and decode traces. Include the
   forward pass for fixture models. For other models bind committed
   outputs to the base GGUF hash.
10. USER 2026-12-18. Use one SQLite file.
11. USER 2026-12-18. Choose a non-lattice post-quantum hash for
    definition identity.
12. USER 2026-12-18. Mark the stock target's different probability law
    with a metadata key and a README warning.
13. USER 2026-12-18. Wait for S12 and separate approval before listing
    the service or offering a paid endpoint.

S1 selects SHA3-512 for decision 11. The user set the criterion and left
the algorithm to the project. [FIPS 202](https://csrc.nist.gov/pubs/fips/202/final)
defines this permutation-based hash. Keep all 64 bytes. Quantum collision
resistance is an assumption. The choice alone proves no security theorem.

## 2. Design readings

1. Keep base tensors unchanged. Use `engram.index.*`, `engram.memory.*`
   and `engram.decode.*` metadata. Store key vectors in separate tensors.
   See `probe/CAPABILITY.md` for the limits of stock loading.
2. Generate memory keys with the project's frozen C forward pass.
   Record the scale and rounding rule. Keep the first scan exact.
3. The reference decoder uses exact arithmetic: integer keys, the Gram triple
   in Z[X]/(X^n + 1), the kernel max(0, c)^2, top-k with ties, and rational
   numbers only. It has no floating-point square root.
4. Admissibility uses the upper-bound law of the design for early pruning
   and the exact check at the end. A target without the memory states that
   its probability law is different.
5. The language is total. The decoder step has three results: no legal
   completion, legal but not supported, and a certified distribution. Thus
   "no answer" is a value, not an error.
6. Type formers: cell monads give words and bags. Their duals give the
   series coalgebra. The finite quotient of histories by equal residual
   series is a first-class object.
7. Interval reading: Dedekind dimensions for `Path` and `PathP`, twisted
   directed dimensions for executions.
8. A FRI STARK covers the compile and decode traces. It includes the
   fixture forward pass. Other model outputs enter as committed inputs.
9. The database is one SQLite file. A hash identifies a definition. An
   import names a definition hash in the database file of another program.
10. No endpoint, registry entry, price or payment exists at S1.

## 3. Base types and operations

All come from `design/DESIGN.md`. No other core type or operation is allowed.

| Item | Meaning |
|---|---|
| `V`, `W`, `A` | Model tokens, words (free monoid on `V`), actions (`V` and `end`). |
| `Q` | Nonnegative rational numbers. |
| `E` | Coefficient: a legality bit and a mass. Positive mass needs legality. |
| `Series` | `W -> E`. Sum and product act on legality and on mass. |
| `World`, `Goal`, `Hole` | Workspace, typed hole, and the elaboration judgement. |
| `Knowledge` | Replies to `check(u)` and `site(h)` questions. Only the check decides membership. |
| `Site`, `Descriptor` | Open elaboration alternatives at a prefix, with an unknown case. |
| `Key` | Nonzero integer vector of a fixed dimension. |
| `Example`, `Memory` | Origin, descriptor, key and next action. Memory is a bag of examples. |
| `Gram` | The triple (x.y, x.x, y.y) from the constant term in the cyclotomic ring. |
| `Forecast` | Base distribution and optional key at each site. |
| `Step` | The three-way decoder result of reading 5. |
| `State` | Histories modulo equal residual series. |

Operations: `gate`, `score`, sum and product on `E`; `plug` and `accept`;
the upper-bound `feed`; `lookup` (top-k with boundary ties); the kernel;
the interpolation `p = (alpha * b + v) / (alpha + V)`; the residual series;
`out` on series; `emit`.

## 4. Type formers

- Cell monad: a finite presentation of a monad by cells (generators) and
  equations. First instances: words and bags.
- Dual: the comonad or coalgebra that observes the monad. First instance:
  the `out` map on series.
- A finite observational quotient has a finite range of observations.
  Identify representatives with equal observations. Check the decision
  procedure. The underlying words can have arbitrary length.
- Twisted finite monoid: the monoid of observations in both directions
  (prefix and suffix).
- Kernel features that stay: Glue, computational paths, local truncation.

`SPEC.md` section 3 maps each kit former to this boundary.
`formers/FORMERS.md` and `formers/tcc-wasm.md` describe the kit.

S2 gives the [finite kernel rules](KERNEL.md). Small set paths
compute by transport. Execution axes carry a directed budget.
S4 gives the [cell and series rules](CELLS.md). Check the full table of
equations for each word or bag presentation. Check descent for each
substitution and indexed fold. Right states compare all suffixes.
Two-sided classes compare all pairs of contexts. The twisted action
and its projection follow from the checked multiplication.

## 5. Safety

- The checker accepts total programs only. Recursion goes through folds
  over finite structures.
- Each partial operation returns a sum. The program gives each arm.
- Arithmetic in the language is exact. Overflow cannot occur in an accepted
  program, or the checker refuses the program.
- Limits (token budget, memory size, key dimension) are types or checked
  constants.
- The claim covers programs in the language. The C code of the compiler,
  the sampler and the proxy is tested, not proved.

S2 checks an entire file before evaluating an entry. Arithmetic
uses checked bounds, including in proofs. The checker can refuse a
safe term outside its supported fragment. Exhaustion is inconclusive.
The kit sample keeps its old behavior for comparison.

## 6. Database and transactions

- One file holds all definitions in typed, resolved and checked form.
- The key is SHA3-512 of a domain tag and a canonical encoding of the
  resolved definition. References contain hashes. Names live in separate
  rows. A rename changes one binding and visits no callers.
- `build/engram --db DB add FILE` is one transaction. Reuse a checked
  signature only with the same resolved type assumptions. Check a
  changed body and every affected test, contract and proof. A failed
  check leaves the prior state intact.
- Query by name, hash, type, references, callers, dependents and history.
- Import a hash from a second file. Verify and copy its closure before
  commit. See [the store](STORE.md) for the encoding and commands.

## 7. Targets

| Target | Output | Probability law |
|---|---|---|
| llama.cpp native | One augmented GGUF and a C sampler built against `llama.h`. The adapter reads the key tensors. | The law of the design. |
| Ollama bundle | The same GGUF, a Modelfile and a local proxy for the Ollama API. | The law of the design. |
| Stock runtime | Base tensors, a GBNF upper bound and prompt facts. Warn in the README and set `engram.decode.law` to `stock-upper-bound`. | Different. The memory is not used. |
| Sidecar GGUF | The base file stays identical. A second GGUF holds the three sections and names the base by hash. | The law of the design, with the sampler or the proxy. |

From S7 every build must include the exact reference decoder.
It is the test oracle for all targets on small fixture models.
The guest selects the package by a closed file kind. The consumer
checks the corresponding receipt before replay.

S5 implements the [checked index](GGUF.md) for the generated F32 base.
A file or one store snapshot fixes a closed program. Keep every binding
in predictor order. Check each dependency and proof before writing.
Recompute the index from the requested world. Check the file again
and replay its declarations before publishing it under a new name.
Only closed first-order data has instance bytes.

S6 adds [typed memory](MEMORY.md) on that snapshot. The guest runs
its own frozen C predictor. Keep the declared body header and observed
history in order. Check the signed Gram triple, boundary ties and
rational votes. The memory has its own schema. Retain the S5 index
and model bytes. Reopen and reproduce every row before publication.
Only the whole program check decides membership.

S7 builds the [reference decoder](DECODE.md) into the guest. The
[D9 laws](../test/engram/d9.lang) check all 31 toy words. Two words
pass. The exact result on f, g and log is (1/4, 3/4, 0). On generated
models keep up to two further tokens. Include end at every depth.
Recheck each file or store filling. Keep legality separate from mass.
Compare every total and branch with a direct bounded word sum.
Replay the versioned decoder fields and retain closed observations.

S8 adds [native and sidecar packages](TARGETS.md). Keep every
present key tensor. Stock llama.cpp build 12774 refuses the combined
directory. The adapter checks an exact private base stream, loads
the model through llama.h and reads key data separately. It replays
the program and law from a pinned member. The sidecar needs the
matching base. Both sample whole words and check the final filling.
Compare the complete trace with the unshared oracle on fixed bits.

S9 adds [two directory targets](BUNDLES.md). The proxy serves one
local generate request for the pinned native law. The measured
Ollama service imports the Modelfile but rejects direct generation
with the extra tensor. The stock CLI uses compiler facts, the base
tensors and a GBNF upper bound. Compare actual token masks and EOS
to whole-program membership, including legal words of mass zero.
Check each proposed suffix before certification. Omit all memory
from this separate target. Never silently downgrade an exact target.

## 8. Execution proofs

- Bind the program, base model hash, input, model observations, randomness
  and output. Prove the compile and decode traces by a transparent
  hash-based FRI STARK with no lattice assumption. Require zero knowledge.
- Prove the forward pass on generated fixtures. For other models the
  statement is conditional on committed observations. A commitment alone
  does not check the forward computation.
- No claim of quantum soundness is made without a written proof or a cited
  theorem for the exact construction.

S10 implements [public execution judgments](PROOFS.md) for the
finite profile. The verifier checks the public derivation and a
masked FRI STARK. It repeats work. Portable proofs fix snapshots.
Current verification also rebuilds the receipt from the supplied
source or database. The exact roles include D7 and the generated
C pass. The stock role checks the compiler and the filled program.
The guide gives the transcript, bounds, simulation and classical
assumptions. No program secrecy or quantum theorem is claimed.

## 9. Agent adoption, discovery and funding

- S11 exposes guest `langc fmt`, `langc check --json` and `langc mcp`
  in [build/guest](TOOLS.md). The kit stays at `build/langc`.
  Use the [skill](../SKILL.md) and the [comparison with Python
  and Rust](../bench/tokens/README.md). The measurement counts
  source tokens for the same finite tasks and outcomes.
- USER 2026-12-21. S12 covers local implementation and staged files
  only. Use USD 0.01 per completed check with synthetic payments only.
  No public or financial action is approved.
- [Local discovery](DISCOVERY.md) links the OpenAPI fixture, the
  existing MCP tools and the funding proposal. The HTTP command
  checks one inline source. Count acceptances and refusals once
  each. Quotes, invalid requests and cutoffs cost zero.
- Public listing, deployment, funding changes, a paid endpoint and
  measurement of real traffic or payments remain open. They need
  separate approval.
- Current funding link: https://github.com/sponsors/MavenRain

## 10. Slices

| Slice | Content |
|---|---|
| S0 | Kit, design, plan. Done. |
| S1 | Decisions in section 1, SPEC.md, host, loader and size probes. Done. |
| S2 | Kernel and refusal of unsafe programs. Finite fragment in [KERNEL](KERNEL.md). |
| S3 | [Store](STORE.md), checked transactions, queries and imports. |
| S4 | [Checked finite observational quotients, cell presentations and duals](CELLS.md). |
| S5 | [GGUF reader, writer, validation and semantic index](GGUF.md). |
| S6 | [Memory, frozen C forward evaluation, integer keys and the Gram law](MEMORY.md). |
| S7 | [Exact reference decoder](DECODE.md), typed admissibility and D9. |
| S8 | [llama.cpp native sampler and sidecar](TARGETS.md). |
| S9 | [Ollama bundle and stock-runtime target](BUNDLES.md). |
| S10 | [Compile, decode and fixture forward proofs with a FRI STARK](PROOFS.md). |
| S11 | [Agent tools](TOOLS.md) and local token measurements (section 9). |
| S12 | [Local discovery, proposed price and synthetic measurement](DISCOVERY.md). |

## 11. Risks

1. The tested stock model loader refused an extra tensor. One U8 array
   loaded at 64 MiB. The maximum and other loaders are unknown.
2. The exact decoder is exponential in the token budget. A practical
   decoder needs a search limit and must report it.
3. The design says that its equations are not machine checked.
4. A proof of a real forward pass remains outside the initial scope.
5. A univalent cubical kernel in C is a large task.
6. The kit writes WebAssembly. The guest GGUF writer accepts one small
   model profile. More families need their own checks and replay cases.
7. The market claims in the agent brief are not verified.

## 12. S1 question record

The original choices below are historical. The dated decisions in
section 1 govern. The selections were 1a, 2a, 3b, 4b, 5a, 6a, 7a, 8a,
9b, 10a, a written criterion for 11, 12a and 13a. The original reading
8 covered compile and decode traces with committed model outputs.

1. Interval: (a) reading 7; (b) one twisted interval for paths and
   executions; (c) other.
2. Object language of the typed holes: (a) engram-lang itself; (b) an
   external language through a checker interface; (c) (a) first, then (b).
3. Section layout: (a) metadata keys only; (b) extra tensors for keys;
   (c) decide after the loader probe.
4. Forward evaluations: (a) pinned llama.cpp for real models and own C code
   for fixtures; (b) own C code for all models; (c) pinned llama.cpp only.
5. Integer keys from hidden states: (a) fixed-point rounding with a declared
   scale; (b) sign bits; (c) other.
6. Fixture model: (a) a very small GGUF that the tests generate; (b) a small
   public model pinned by hash; (c) both.
7. Similarity index: (a) exact scan only at first; (b) an approximate index
   with an error contract in a later slice; (c) never approximate.
8. Proof system: (a) FRI STARK; (b) Ligero; (c) one interface, FRI first.
9. Proof scope: (a) reading 8; (b) add the forward pass for fixture models;
   (c) other.
10. Database: (a) SQLite in one file; (b) an own file format in C.
11. Definition hash: (a) SHA-256; (b) BLAKE3; (c) SHA3-256.
12. Label of the stock-runtime law: (a) a metadata key and a README warning;
    (b) a different file name also; (c) other.
13. Discovery and paid endpoint: (a) not before S12 and a go-ahead; (b) a
    free registry entry at S11; (c) none.

## 13. Sources

- `design/DESIGN.md`: "Typed completion as a weighted language".
- The request, seed choices and 13 S1 answers of the user, 2026-12-18.
- `SPEC.md` and `probe/CAPABILITY.md` for the S1 contract and evidence.
- lang-template, host kit tcc-wasm (`docs/host/README.md`).
