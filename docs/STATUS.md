# engram-lang status

S5, 2026-12-18. TinyCC builds the [finite kernel](KERNEL.md),
its [SQLite store](STORE.md) and the [GGUF index](GGUF.md).
The sample kit remains separate. The guest can package compiler
facts for a small F32 model. It cannot run a predictor yet.

## Available

- [PLAN](PLAN.md) section 1 records the seed requirements and all 13
  S1 decisions. [SPEC](../SPEC.md) maps the kit formers and states the
  program, safety, decoding and target contracts.
- `make build` builds the guest kernel and kit. `make check-engram`
  runs the positive files, hashes and C diagnostics. `make check`
  runs the kit gate. See [validation](VALIDATION.md) for the refusal
  checks, value observations and independent probes.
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
- [CAPABILITY](../probe/CAPABILITY.md) records the host checks and
  reproduction steps for the standalone GGUF probes. The fixture
  writer creates tiny synthetic models for those measurements.

## Measured limits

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
- Stock llama.cpp build 12774 loaded the three extra metadata keys.
  A 64 MiB byte array worked. The same model with an extra I32 or F32
  tensor failed to load. The generic GGUF reader listed those tensors.
- Memory-bearing targets still require key tensors. The planned stock
  export skips memory and carries a different probability law. No
  adapter, sidecar integration or Ollama load was tested.

## Next

S6 adds typed memory, the project's frozen C forward pass, fixed-point
keys in extra tensors, exact scan and the Gram law. S7 adds the
always-built exact decoder. S8 and S9 test the four target contracts.
Later slices cover proofs and agent tools.
The design equations have no machine-checked proof here.
There is no deployed service, registry listing, price or payment.
Discovery and paid service wait for S12 and separate approval.
