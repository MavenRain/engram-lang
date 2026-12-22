# AGENTS.md

This file is for coding agents. It gives the commands that work now and the
work that is planned.

## State

Start with the [examples](SKILL.md) and [source tools](docs/TOOLS.md).
See [local discovery](docs/DISCOVERY.md) and [discovery.json](discovery.json)
for the S12 HTTP fixture.
Use `build/engram` or its alias `build/guest/langc` for the finite
kernel, SQLite store, GGUF commands and proofs. Use
`build/engram-sampler` for llama.cpp, exact replay and the local
Ollama API. Keep the separate stock law.
The separate `build/langc` runs the kit sample. It accepts a function
that can trap. Keep its overflow probe separate from guest checks.

## Commands that work now

| Command | Result |
|---|---|
| `make build` | Builds the kernel, sampler, kit and front tool with TinyCC. |
| `make check-engram` | Checks guest laws, hashes, HTTP examples and C diagnostics. |
| `build/guest/langc check --json FILE` | Gives one report. Inspect the exit code, counts and first diagnostic. |
| `build/guest/langc fmt FILE` | Checks, then prints canonical source. Omits comments. |
| `build/guest/langc fmt --check FILE` | Exits 0 only for checked canonical input. |
| `build/guest/langc mcp` | Serves inline check and fmt tools over stdio. |
| `build/guest/langc check-http` | Reads one request on stdin. Quotes a synthetic price. |
| `build/guest/langc check-http --simulate-payment` | Checks inline source. Accepts no money. |
| `build/guest/langc check-http --measure` | Counts synthetic event labels. |
| `build/engram check FILE` | Checks the whole file. |
| `build/engram eval FILE NAME [ARGS...]` | Checks first. Evaluates an observable definition. |
| `build/engram hash FILE` | Checks the whole file and lists content hashes. |
| `build/engram --db DB add FILE` | Commits one checked update. |
| `build/engram --db DB check` | Rechecks current bindings and their dependencies. |
| `build/engram --db DB query name NAME` | Returns a full SHA3-512 key. |
| `build/engram gguf check BASE` | Validates the small F32 base profile. |
| `build/engram gguf write BASE FILE NEW` | Reopens and checks a new package before publication. |
| `build/engram gguf verify BASE FILE PACK` | Rechecks the frozen file and compares the whole package. |
| `build/engram --db DB gguf facts BASE PACK NAME` | Reads the checked scope, slots and evidence of a binding. |
| `build/engram gguf forward BASE HISTORY [POS]` | Shows one causal observation and action masses. |
| `build/engram gguf memory write BASE FILE ID NEW` | Stores the index and memory after replay. |
| `build/engram gguf memory verify BASE FILE ID PACK` | Recomputes all rows and checks the tensors. |
| `build/engram gguf memory site BASE FILE ID PACK NAME HISTORY` | Shows a typed site and forecast. |
| `build/engram gguf memory lookup BASE FILE ID PACK NAME HISTORY K` | Lists every selected origin and the votes. |
| `build/engram gguf decode accept BASE FILE NAME HISTORY` | Checks one replacement and every caller. |
| `build/engram gguf decode oracle BASE FILE ID MEMORY NAME HISTORY B K N/D` | Scores every suffix against a checked S6 memory. |
| `build/engram gguf decode write BASE FILE ID NEW NAME HISTORY B K N/D` | Publishes the checked S7 package. |
| `build/engram gguf decode step BASE FILE ID PACK NAME HISTORY B K N/D` | Verifies the package and reports the law. |
| `build/engram gguf native write BASE FILE ID NEW NAME HISTORY B K N/D` | Publishes the model and all three additions. Prints its receipt. |
| `build/engram gguf sidecar write BASE FILE ID NEW NAME HISTORY B K N/D` | Publishes just the additions bound to the base. |
| `build/engram-sampler native PACK RECEIPT sample BITS` | Checks the package and samples a complete filling. |
| `build/engram-sampler sidecar BASE PACK RECEIPT replay BITS` | Checks the pair and rebuilds the unshared trace. |
| `build/engram gguf ollama write PROXY BASE FILE ID DIR NAME HISTORY B K N/D` | Publishes the exact bundle and prints its receipt. |
| `build/engram-sampler ollama DIR RECEIPT http BITS` | Serves one framed generate request on stdin. |
| `build/engram gguf stock write BASE FILE ID DIR NAME HISTORY B` | Exports a grammar, prompt and stock model. |
| `build/engram-sampler stock DIR RECEIPT coverage` | Audits actual masks and EOS against complete words. |
| `build/engram-sampler stock DIR RECEIPT accept SUFFIX` | Checks the entire filled program. |
| `build/engram proof claim native PIN BITS REPORT` | Computes the public statement digest. |
| `build/engram proof prove native PACK PIN BITS REPORT CLAIM NEW` | Writes a new checked proof. |
| `build/engram proof verify native PACK PIN BITS REPORT CLAIM PROOF` | Rebuilds the execution and checks the argument. |
| `make check` | Runs the kit gate. Exit 0 is a pass. |

Use tcc, cc, libm, SQLite 3.37 or newer with headers, node,
wasm-validate and wasm-objdump. For the adapter use pkg-config,
llama and ggml. `PIN` gives the versions.
Use `txt:` for empty history and a fresh path for every output.

## Local use

Run `check-http --example` to produce a complete local request.
Use synthetic data only. No registry listing or paid service exists.
The fixture writer in `probe/` supplies the base for model tests.

## Where to read

- `design/DESIGN.md`: the design. Do not edit it.
- `docs/PLAN.md`: requirements, dated user decisions and slices.
- `SPEC.md`: language contract. Section 3 governs the kit formers.
- `docs/KERNEL.md` gives the S2 rules, limits and command outcomes.
- `docs/STORE.md` gives the S3 commands, checks and replay steps.
- `docs/CELLS.md` gives the S4 rules, limits and proofs of descent.
- `docs/GGUF.md` gives the S5 file profile, index and replay commands.
- `docs/MEMORY.md` gives the S6 prompt, forecast, Gram law and scan.
- `docs/DECODE.md` gives the decoder bounds, judgments and replay steps.
- `docs/TARGETS.md` gives the portable format, trusted inputs and sampler.
- `docs/BUNDLES.md` gives the HTTP, stock grammar and receipt contracts.
- `docs/PROOFS.md` gives the proof roles, transcript and assumptions.
- `docs/TOOLS.md` gives the S11 formatter, JSON check report and local MCP contracts.
- `SKILL.md` gives four runnable examples.
- `probe/CAPABILITY.md`: measured host limits and GGUF loader results.
- `docs/STATUS.md` and `docs/VALIDATION.md`: what works and the gate results.
- `docs/host/README.md`: how to build and test the host kit.

## Rules for a change

- Run `make check` before you propose a change.
- Run `make check-engram`. Check `expect.txt`, `s4.txt`, `s5.txt` and
  `s6.txt` plus `s7.txt`, `s8.txt`, `s9.txt`, `s10.txt`, `s11.txt` and
  `s12.txt` in `test/engram/`. Check the HTTP and measurement examples.
  The S5 manifest tests emission.
- Compare full records in `reports.txt` and the MCP frames in
  `mcp.in` and `mcp.expected`. Check formatter fixed points and hashes.
- Generate fresh GGUF fixtures. Replay `test/gguf/` as in `docs/VALIDATION.md`.
- Replay store edits and imports on fresh databases for store changes.
- Check both streams and the status. Never count a crash or a timeout.
- Write tests in the guest language.
- Use ASCII and short sentences in repository text.
- Do not add a core type or a core operation that the design does not give.

## Planned slices

See `docs/PLAN.md` sections 9 and 10. Keep S12 local.
Include the exact reference decoder in every guest build. Keep
the four target contracts in `SPEC.md` section 7.

## Funding

Sponsor link: https://github.com/sponsors/MavenRain

[Funding metadata](funding.json) describes the human channel.
The USD 0.01 example uses synthetic payments only. Never initiate a
payment, change funding or publish a listing from these examples.
