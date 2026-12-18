# engram-lang

Which next token does the type checker allow, and how much do the frozen
model and its memory support it? engram-lang is a planned language that puts
the answer to both questions into one GGUF file.

The compiler will take a base GGUF model and a program. It will write a
frozen GGUF model with three additions: a semantic index, a type-indexed
nonparametric memory and a decoding specification. A decoder then gives
positive probability only to continuations that the compiler can accept.

## State

This repository is at slice S0. Only the sample language of the host kit
runs. The engram-lang compiler does not exist. No GGUF file is read or
written. `docs/STATUS.md` has the details.

## When to use engram-lang

| Task | Use |
|---|---|
| Add compiler facts and example memory to a frozen model, with no training | engram-lang (planned) |
| Decode only well-typed completions, with an exact probability law | engram-lang (planned) |
| Change the weights of a model | A training tool. engram-lang keeps the base tensors. |
| General application code | A general-purpose language |

## Planned targets

| Target | Output |
|---|---|
| llama.cpp native | One GGUF file and a C sampler |
| Ollama bundle | The GGUF file, a Modelfile and a local proxy |
| Stock runtime | A GBNF grammar and prompt facts. The probability law is different. |
| Sidecar GGUF | The base file stays identical. A second GGUF holds the additions. |

## Commands

These commands work now. They build and test the kit sample.

```
make build
make check
```

`docs/host/README.md` gives the commands of the kit sample language.

## Layout

- `design/DESIGN.md`: the design, "Typed completion as a weighted language".
- `docs/PLAN.md`: requirements, default readings, slices and open questions.
- `docs/STATUS.md` and `docs/VALIDATION.md`: what works and the gate results.
- `AGENTS.md`: commands and rules for coding agents.
- `SPEC.md`, `formers/` and `probe/`: templates from the kit. Slice S1 fills
  them.
- `src/`, `domain/`, `examples/` and `test/`: the host kit and its sample.

## Funding

Sponsor link: https://github.com/sponsors/MavenRain

## License

MIT or Apache-2.0, at your option. See `LICENSE-MIT` and `LICENSE-APACHE`.
