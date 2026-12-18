# AGENTS.md

This file is for coding agents. It gives the commands that work now and the
work that is planned.

## State

S2 adds a finite cubical kernel in `src/engram/`. Use `build/engram`
for guest programs. The separate `build/langc` runs the kit sample.
It accepts a function that can trap. Neither tool emits GGUF yet.

## Commands that work now

| Command | Result |
|---|---|
| `make build` | Builds the kernel, kit and front tool with TinyCC. |
| `make check-engram` | Checks the positive guest files and C diagnostics. |
| `build/engram check FILE` | Checks the whole file. |
| `build/engram eval FILE NAME [ARGS...]` | Checks first. Evaluates an observable definition. |
| `make check` | Runs the kit gate. Exit 0 is a pass. |

Tools: tcc, cc, node, wasm-validate and wasm-objdump. `PIN` gives the
versions.

## Commands that do not exist yet

`langc fmt`, `langc check --json` and `langc mcp` for engram-lang are planned
for slice S11. The standalone GGUF fixture writer in `probe/` is for
loader measurements only.

## Where to read

- `design/DESIGN.md`: the design. Do not edit it.
- `docs/PLAN.md`: requirements, dated user decisions and slices.
- `SPEC.md`: language contract. Section 3 governs the kit formers.
- `docs/KERNEL.md` gives the S2 rules, limits and command outcomes.
- `probe/CAPABILITY.md`: measured host limits and GGUF loader results.
- `docs/STATUS.md` and `docs/VALIDATION.md`: what works and the gate results.
- `docs/host/README.md`: how to build and test the host kit.

## Rules for a change

- Run `make check` before you propose a change.
- Run `make check-engram` and check the refusal manifest for guest changes.
- Check both streams and the status. Never count a crash or a timeout.
- Write tests in the guest language.
- Use ASCII and short sentences in repository text.
- Do not add a core type or a core operation that the design does not give.

## Planned slices

`docs/PLAN.md` section 10 has the list. S3 adds hashes, transactions,
queries and imports. Keep the kit overflow example in
`probe/CAPABILITY.md` section 4 separate from the guest checks.

## Funding

Sponsor link: https://github.com/sponsors/MavenRain

No paid endpoint, registry entry or price exists.
