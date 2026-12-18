# engram-lang plan

Slice S0, 2026-12-18. An item with the mark USER is a requirement or a choice
from the user. All other items are default readings. S1 asks the user to
confirm them (section 12).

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

## 2. Default readings

1. The three additions are namespaced GGUF metadata sections
   (`engram.index.*`, `engram.memory.*`, `engram.decode.*`). The base tensors
   do not change. Not verified: that stock llama.cpp and Ollama load such a
   file. S1 probes this.
2. Memory keys need frozen forward evaluations of the base model. Candidate:
   a pinned llama.cpp for real models and a small C forward pass for fixture
   models. No parameter changes.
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
8. Execution proofs are hash-based (a FRI STARK or Ligero). The predictor
   outputs are committed inputs that bind to the hash of the base GGUF. A
   proof of the transformer forward pass is out of the first scope.
9. The database is one SQLite file. A hash identifies a definition. An
   import names a definition hash in the database file of another program.
10. No endpoint, registry entry, price or payment exists at S0.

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
- Finite observational quotient: a finite carrier, an observation and the
  quotient by equal observations, with a decision procedure.
- Twisted finite monoid: the monoid of observations in both directions
  (prefix and suffix).
- Kernel features that stay: Glue, computational paths, local truncation.

`formers/FORMERS.md` and `formers/tcc-wasm.md` hold the kit list. S1 maps
that list to the formers above and marks each former as kept or removed.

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

## 6. Database and transactions

- One file holds all definitions in typed, resolved and checked form.
- The key of a definition is the hash of its content. A name is a row that
  points to a hash, so a rename changes one row.
- `langc add` is one transaction. It checks the new text, reuses typing for
  unchanged hashes, and runs each affected test, contract and proof. On a
  failure nothing changes.
- Queries: name, hash, type, references, callers, dependents, history.
- An import names a hash in a second database file.

## 7. Targets

| Target | Output | Probability law |
|---|---|---|
| llama.cpp native | One GGUF file with the three sections, and a C sampler built against `llama.h`. | The law of the design. |
| Ollama bundle | The same GGUF, a Modelfile and a local proxy for the Ollama API. | The law of the design. |
| Stock runtime | A GBNF grammar from the admissibility upper bound, and compiler facts in the prompt template. | Different. The memory is not used. |
| Sidecar GGUF | The base file stays identical. A second GGUF holds the three sections and names the base by hash. | The law of the design, with the sampler or the proxy. |

The exact reference decoder is always built. It is the test oracle for all
targets on small fixture models. A closed `Target` type selects the targets
of a build.

## 8. Execution proofs

- Statement: this output came from this program, this base model hash and
  this input, by the semantics of the language.
- System: hash-based and transparent, with no lattice assumption.
- First scope: the compile trace and the decode trace. Model outputs enter
  as committed inputs.
- No claim of quantum soundness is made without a written proof or a cited
  theorem for the exact construction.

## 9. Agent adoption, discovery and funding

- S11: `langc fmt`, `langc check --json`, SKILL.md, `langc mcp`, and the
  token-count comparison against Python and Rust.
- S12: discovery files, an OpenAPI description, funding files, a price
  proposal, one paid endpoint and a measurement of traffic and payments.
- A registry entry or a paid endpoint needs a go-ahead from the user.
- Current funding link: https://github.com/sponsors/MavenRain

## 10. Slices

| Slice | Content |
|---|---|
| S0 | Kit, design, plan. Done. |
| S1 | Answers to section 12, SPEC.md, host and loader probes. |
| S2 | Kernel and refusal of unsafe programs. |
| S3 | Database, transactions, imports. |
| S4 | Type formers. |
| S5 | GGUF reader and writer. Semantic index. |
| S6 | Memory, keys and the Gram law. |
| S7 | Decoding specification and the exact reference decoder. First test: the worked example of the design, result (1/4, 3/4, 0). |
| S8 | llama.cpp native target and sidecar target. |
| S9 | Ollama bundle and stock-runtime target. |
| S10 | Execution proofs. |
| S11 | Agent tools (section 9). |
| S12 | Discovery, pricing, funding, endpoint, measurement. |

## 11. Risks

1. A stock loader can refuse or ignore large metadata sections.
2. The exact decoder is exponential in the token budget. A practical
   decoder needs a search limit and must report it.
3. The design says that its equations are not machine checked.
4. A proof of a real forward pass is too expensive at this time.
5. A univalent cubical kernel in C is a large task.
6. The kit writes WebAssembly. A GGUF writer must replace that writer.
7. The market claims in the agent brief are not verified.

## 12. Questions for S1

Each question has one default (a). The user selects one option.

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
- The request and answers of the user, 2026-12-18.
- lang-template, host kit tcc-wasm (`docs/host/README.md`).
