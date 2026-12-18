# engram-lang status

S2, 2026-12-18. TinyCC builds a checker and evaluator for the
[finite kernel](KERNEL.md). The sample kit remains separate.
There is no knowledge-augmented model yet.

## Available

- [PLAN](PLAN.md) section 1 records the seed requirements and all 13
  S1 decisions. [SPEC](../SPEC.md) maps the kit formers and states the
  program, safety, decoding and target contracts.
- `make build` builds the guest kernel and kit. `make check-engram`
  runs the positive files and a C diagnostic check. `make check`
  runs the kit gate. See [validation](VALIDATION.md) for the refusal
  checks, value observations and independent probes.
- `build/engram` checks ordered definitions. It computes finite
  transport, Glue and univalence, local truncation and directed
  budget checks. It checks bounds even in proof bodies. It evaluates
  closed observations and entries with supported scalar inputs.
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
- Stock llama.cpp build 12774 loaded the three extra metadata keys.
  A 64 MiB byte array worked. The same model with an extra I32 or F32
  tensor failed to load. The generic GGUF reader listed those tensors.
- Memory-bearing targets still require key tensors. The planned stock
  export skips memory and carries a different probability law. No
  adapter, sidecar integration or Ollama load was tested.

## Next

S3 covers storage, transactions, queries and imports. S4 must check
general cell presentations, descent and bidirectional observation.
Later slices cover GGUF compilation, forward evaluation, decoding,
packages, proofs and agent tools.
The design equations have no machine-checked proof here.
There is no deployed service, registry listing, price or payment.
Discovery and paid service wait for S12 and separate approval.
