# engram-lang status

S12, 2026-12-21 UTC. TinyCC builds the [finite kernel](KERNEL.md),
its [SQLite store](STORE.md), the [GGUF index](GGUF.md),
[typed memory](MEMORY.md), [exact decoder](DECODE.md),
[llama.cpp sampler](TARGETS.md) and [directory targets](BUNDLES.md).
The sample kit remains separate.

## Available

- [PLAN](PLAN.md) section 1 records the seed requirements and all 13
  S1 decisions. [SPEC](../SPEC.md) maps the kit formers and states the
  program, safety, decoding and target contracts.
- `make build` builds the guest, adapter and kit. `make check-engram`
  runs the positive files, hashes and C diagnostics. `make check`
  runs the kit gate. See [validation](VALIDATION.md) for the refusal
  checks, value observations and independent probes.
- [Guest source tools](TOOLS.md) use `build/guest/langc`, an alias
  of `build/engram`. Print checked source with `fmt`. Use
  `check --json` for completed counts and a first diagnostic.
  The local `mcp` command accepts inline check and format requests.
  Start with [four graded examples](../SKILL.md).
- The [local check fixture](DISCOVERY.md) quotes USD 0.01 per
  completed check. It simulates a payment only on request. Its
  event counter accepts no source. Actual traffic and payments
  remain unmeasured.
- `build/engram` checks ordered definitions. It computes finite
  transport, Glue and univalence, local truncation and directed
  budget checks. It checks bounds even in proof bodies. It evaluates
  closed observations and entries with supported scalar inputs.
- The [cell rules](CELLS.md) check finite observations of words and
  bags. They verify each map, substitution and fold on all generator
  edges. Indexed folds check the whole result in its fiber.
  Bounded series give derivatives, right states and a two-sided
  monoid of histories. The guest laws reconstruct the right action.
- `hash` computes SHA3-512 after a whole-file check. `--db` adds
  checked edits, rename, queries and import by hash. It copies the
  verified closure. A closed file works without its source database.
  Affected tests, contracts and proofs are ordinary guest terms.
- `gguf check` validates a base. `gguf write` takes a whole guest
  file or a store snapshot. It checks the dependency closure and
  publishes a new file after replay. `verify` compares the package
  with the expected base and world. `list`, `facts`, `value` and
  `eval` expose the restored index and guest observations.
- `gguf tokens` and `gguf forward` show the fixture tokenizer and
  frozen forward pass. `gguf memory write` stores a checked index,
  a record for each body prefix and a tensor of present keys.
  `verify` checks these against the base, project and snapshot.
  `rows`, `site` and `lookup` expose origins, constraints and votes.
- `gguf decode accept` checks a replacement in a live definition.
  `mix` shows all forecasts and votes. `oracle` and `audit` use S6 memory.
  `write`, `verify` and `step` bind the S7 request to the checked world.
  The output distinguishes no legal word, legal words without mass
  and an exact conditional law on actions, complete words and bytes.
- `gguf native write` and `gguf sidecar write` freeze a request.
  `verify` checks current inputs. `build/engram-sampler` uses the
  receipt to replay the frozen world. It checks a private base stream
  through llama.h. The sidecar needs the exact base. Both formats
  support exact choices, complete trace replay and closed queries.
- [Execution proofs](PROOFS.md) bind compilation and exact decoding,
  including the C pass on listed fixtures. A separate stock proof
  checks the compiler and final whole program. Use `proof verify`
  to check a snapshot or `proof current` with the authoring inputs.
  The verifier checks both public semantics and a masked FRI STARK.
- [CAPABILITY](../probe/CAPABILITY.md) records the host checks and
  reproduction steps for the standalone GGUF probes. The fixture
  writer creates tiny synthetic models for those measurements.

## Measured limits

- Across [three source comparisons](../bench/tokens/README.md),
  o200k_base counts 425 Engram, 324 Python and 394 Rust tokens
  with checks. The implementation totals are 156, 112 and 150.
  On the budget task, Python and Rust wrap both input roles in
  `Budget` and `Used` types while Engram takes plain `Nat` inputs.
  These figures cover the pinned tasks only.
- A checked kit function traps at the largest Nat input. The evaluator
  and Wasm harness both print `trap` with exit 0. This kit alone cannot
  enforce the required safety rule.
- The guest kernel refuses that increment on unrestricted Nat.
  A finite index bound admits the neighboring safe call. The checker
  can reject safe inputs outside its fragment. Work or arena exhaustion
  gives an inconclusive result. The trusted C implementation is tested.
- Observation tables have at most 64 rows. The series bound includes
  room for one dead row. Finite observations do not enumerate all
  words or series. General higher quotients and a mechanized proof of
  the kernel remain open.
- Reopen checks live content. An edit reuses evidence inside that
  process. A rename reads only the selected binding and its forward
  closure. Equality of hashes assumes collision resistance. History
  records changes. It has no signature or external trust anchor.
- Index schema 1 accepts little-endian GGUF v3 with 12 F32 tensors
  and the specified 264-token vocabulary. Files have at most 16 MiB.
  Index tables have at most 8 MiB total. The file tests compare
  independent bytes and guest results. No model server is required.
- Memory schema 1 uses 32 signed components at scale 256. The guest
  checks one Gram path for all pairs at this width. A snapshot holds
  at most 4096 observations and 8192 prompt positions. There is no
  right context. Unknown site facts cannot justify early pruning.
  Up to four inputs share one exact scan. D9 retrieval gives
  `(1, 1/2, 1/2)` at k = 2. End gets zero.
- The [D9 guest](../test/engram/d9.lang) gives Z = 2/5. The law on
  f, g and log is (1/4, 3/4, 0). The model oracle accepts at most
  two remaining text IDs. It visits up to 68383 nodes, including
  zero-mass edges. A cutoff gives no decoder outcome.
- Stock llama.cpp build 12774 loaded the three extra metadata keys.
  A 64 MiB byte array worked. The same model with an extra I32 or F32
  tensor failed to load. The generic GGUF reader listed those tensors.
- The CPU adapter reads the key tensors separately. With one fixture
  request the isolated native and sidecar runs agree on all 768 output
  bytes. The bounded replay reaches 68383 histories on a two-ID suffix.
  A 4096-bit tape can be insufficient. This gives no D7 verdict.
- The local proxy reads one nonstreaming generate request. Stdin
  and private Unix sockets are supported. Replay checks the entire
  framed reply against an unshared computation. The tested Ollama
  service imported the Modelfile but failed on the extra tensor.
- The stock CLI loads the exported base tensors and uses compiler
  facts and GBNF. The grammar audit covered all 88 legal ID words
  in 13 cases. The empty-language approximation admitted one extra
  word. Its whole-program check refused it. The stock law skips
  memory. The audit covers the pinned ASCII fixture profile.

- Proofs use public programs, models, results and bit tapes.
  The verifier repeats the bounded computation. For other models
  the proof assumes committed observations bound to the base.
  There is no quantum soundness claim.

## Next

Support for general models, private programs and the full design
remains open.
There is no deployed service, public listing or payable price.
Real funding changes, deployment and publication need separate approval.
