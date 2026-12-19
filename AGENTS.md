# AGENTS.md

This file is for coding agents. It gives the commands that work now and the
work that is planned.

## State

S4 checks cell presentations, descent and bounded series in the finite
kernel. Use `build/engram` for guest programs and the SQLite store.
The separate `build/langc` runs the kit sample.
It accepts a function that can trap. Neither tool emits GGUF yet.

## Commands that work now

| Command | Result |
|---|---|
| `make build` | Builds the kernel, kit and front tool with TinyCC. |
| `make check-engram` | Checks the positive guest files, hashes and C diagnostics. |
| `build/engram check FILE` | Checks the whole file. |
| `build/engram eval FILE NAME [ARGS...]` | Checks first. Evaluates an observable definition. |
| `build/engram hash FILE` | Checks the whole file and lists content hashes. |
| `build/engram --db DB add FILE` | Commits one checked update. |
| `build/engram --db DB check` | Rechecks current bindings and their dependencies. |
| `build/engram --db DB query name NAME` | Returns a full SHA3-512 key. |
| `make check` | Runs the kit gate. Exit 0 is a pass. |

Use tcc, cc, SQLite 3.37 or newer with headers, node, wasm-validate
and wasm-objdump. `PIN` gives the versions.

## Commands that do not exist yet

`langc fmt`, `langc check --json` and `langc mcp` for engram-lang are planned
for slice S11. The standalone GGUF fixture writer in `probe/` is for
loader measurements only.

## Where to read

- `design/DESIGN.md`: the design. Do not edit it.
- `docs/PLAN.md`: requirements, dated user decisions and slices.
- `SPEC.md`: language contract. Section 3 governs the kit formers.
- `docs/KERNEL.md` gives the S2 rules, limits and command outcomes.
- `docs/STORE.md` gives the S3 commands, checks and replay steps.
- `docs/CELLS.md` gives the S4 rules, limits and proofs of descent.
- `probe/CAPABILITY.md`: measured host limits and GGUF loader results.
- `docs/STATUS.md` and `docs/VALIDATION.md`: what works and the gate results.
- `docs/host/README.md`: how to build and test the host kit.

## Rules for a change

- Run `make check` before you propose a change.
- Run `make check-engram` and check both guest manifests in `test/engram/`.
- Replay store edits and imports on fresh databases for store changes.
- Check both streams and the status. Never count a crash or a timeout.
- Write tests in the guest language.
- Use ASCII and short sentences in repository text.
- Do not add a core type or a core operation that the design does not give.

## Planned slices

`docs/PLAN.md` section 10 has the list. S5 covers GGUF reading, writing,
validation and the semantic index. Keep the kit overflow case in
`probe/CAPABILITY.md` section 4 separate from the guest checks.

## Funding

Sponsor link: https://github.com/sponsors/MavenRain

No paid endpoint, registry entry or price exists.
