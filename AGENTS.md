# AGENTS.md

This file is for coding agents. It gives the commands that work now and the
work that is planned.

## State

engram-lang is at slice S0. The repository holds the tcc-wasm host kit from
lang-template, the design and the plan. The engram-lang compiler does not
exist. Only the kit sample language runs.

## Commands that work now

| Command | Result |
|---|---|
| `make build` | Builds `build/langc` and `build/fronttool` with TinyCC. |
| `make check` | Runs the kit gate. Exit 0 is a pass. |

Tools: tcc, cc, node, wasm-validate and wasm-objdump. `PIN` gives the
versions.

## Commands that do not exist yet

`langc fmt`, `langc check --json` and `langc mcp` for engram-lang are planned
for slice S11. No GGUF file is read or written at this time.

## Where to read

- `design/DESIGN.md`: the design. Do not edit it.
- `docs/PLAN.md`: requirements, default readings, slices and open questions.
- `docs/STATUS.md` and `docs/VALIDATION.md`: what works and the gate results.
- `docs/host/README.md`: how to build and test the host kit.

## Rules for a change

- Run `make check` before you propose a change.
- Write tests in the guest language.
- Use ASCII and short sentences in repository text.
- Do not add a core type or a core operation that the design does not give.

## Planned slices

`docs/PLAN.md` section 10 has the list (S1 to S12). The next slice is S1:
answers to the open questions, `SPEC.md` and the probes.

## Funding

Sponsor link: https://github.com/sponsors/MavenRain

No paid endpoint, registry entry or price exists.
