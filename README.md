# engram-lang

Which next token does the type checker allow, and how much do the frozen
model and its memory support it? engram-lang is a planned language that puts
the answer to both questions into one GGUF file.

The compiler will take a base GGUF model and a program. It will write a
frozen GGUF model with three additions: a semantic index, a type-indexed
nonparametric memory and a decoding specification. A decoder then gives
positive probability only to continuations that the compiler can accept.

## State

S5 writes a [semantic index](docs/GGUF.md) to a small F32 GGUF.
Use a source file or a checked [SQLite store](docs/STORE.md).
The [finite kernel](docs/KERNEL.md) checks the whole program, including
proofs, [quotients and bounded series](docs/CELLS.md). It rechecks the
restored declarations before publishing a new file. The original tensor
bytes are unchanged. Memory, inference and decoding are still planned.
See [status](docs/STATUS.md) and [the specification](SPEC.md).

## When to use engram-lang

| Task | Use |
|---|---|
| Inspect checked declarations in the generated GGUF fixture | `build/engram gguf facts` |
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

**Stock runtime warning.** This target skips memory and has a different
probability law. A grammar alone can admit ill-typed completions. The
planned export marks this with `engram.decode.law = stock-upper-bound`.
The [loader probe](probe/CAPABILITY.md#11-stock-gguf-loader) found that
the tested llama.cpp build refuses an extra memory tensor.

## Commands

Build with TinyCC and the SQLite 3.37 or newer C library and headers.
Try the guest kernel.

```
make build
make check-engram
build/engram check test/engram/weights.lang
build/engram eval test/engram/weights.lang projected
build/engram check test/engram/reject/increment.lang
```

The value is `(true, 1/2)`. The last command should refuse the file
with `ARITH_ADD` and exit 1. Run `make check` for the separate kit gate.
`docs/host/README.md` describes its sample language and `build/langc`.

Try a series supported only on the word `ab`.

```
build/engram check test/engram/contexts.lang
build/engram eval test/engram/contexts.lang contrast
```

Every suffix gives the same result after `b` and `bb`. Prefixing `a`
separates them. The result is `((true, 1/3), (false, 0/1))`.

Try a fresh database. The value of `quote` is 6.

```
build/engram --db build/shop.db add test/store/base.lang
build/engram --db build/shop.db query name quote
build/engram --db build/shop.db eval quote
```

See [the store guide](docs/STORE.md) for edits, rollback and imports.

Try a fresh GGUF example. Use unused file names under `build/`.

```
tcc -std=c99 -Wall -Werror -o build/fixture probe/fixture.c
build/fixture base build/base.gguf
build/engram gguf check build/base.gguf
build/engram gguf write build/base.gguf test/engram/index.lang build/example.gguf
build/engram gguf verify build/base.gguf test/engram/index.lang build/example.gguf
build/engram gguf facts build/base.gguf test/engram/index.lang build/example.gguf use
build/engram gguf eval build/base.gguf test/engram/index.lang build/example.gguf flags
```

The two slots of `use` link to distinct bindings with the same content.
The last line prints `((true, 1/3), ((true, 0/1), (false, 0/1)))`.
The [GGUF guide](docs/GGUF.md) gives the profile and limits.

## Layout

- `design/DESIGN.md`: the design, "Typed completion as a weighted language".
- `docs/PLAN.md`: requirements, decisions and slices.
- `docs/STATUS.md` and `docs/VALIDATION.md`: what works and the gate results.
- `AGENTS.md`: commands and rules for coding agents.
- `SPEC.md`: the language contract and the mapping of the kit formers.
- `formers/`: the host kit reference.
- `probe/CAPABILITY.md`: host and GGUF measurements and reproduction steps.
- `src/engram/` holds the guest checker, store and GGUF code.
- `test/engram/` and `test/store/` hold guest cases.
- `test/gguf/` holds file mutations and expected index observations.
- The rest of `src/` and `test/`, plus `domain/` and `examples/`, hold the kit.

## Funding

Sponsor link: https://github.com/sponsors/MavenRain

## License

MIT or Apache-2.0, at your option. See `LICENSE-MIT` and `LICENSE-APACHE`.
