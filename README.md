# engram-lang

engram-lang checks programs and adds compiler facts and typed examples
to a frozen GGUF model. Similar examples vote for the next token
or for ending the filling. The planned decoder will use the checker
and those votes to assign probabilities to complete, well-typed fillings.

## State

S6 builds a [semantic index](docs/GGUF.md) and [memory](docs/MEMORY.md)
for a small F32 model. Use a file or a checked [SQLite store](docs/STORE.md).
The [finite kernel](docs/KERNEL.md) checks the entire program, including
proofs, [quotients and bounded series](docs/CELLS.md). A frozen C pass
produces forecasts and integer keys. The writer reopens the result and
replays both the index and the memory. It keeps the model tensors intact.
The exact scan returns votes. Completion and sampling remain planned.
See [status](docs/STATUS.md) and [the specification](SPEC.md).

## When to use engram-lang

| Task | Use |
|---|---|
| Inspect checked declarations in the generated GGUF fixture | `build/engram gguf facts` |
| Add examples to a checked fixture without training | `build/engram gguf memory write` |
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

Build with TinyCC, the system math library and SQLite 3.37 or newer.
Install the SQLite headers.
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

Build a small memory and query the start of the body of `pick`.
Use the fixture writer built above.

```
build/fixture angled build/angled.gguf
build/engram gguf memory write build/angled.gguf test/gguf/pick.lang aa build/pick.gguf
build/engram gguf memory verify build/angled.gguf test/gguf/pick.lang aa build/pick.gguf
build/engram gguf memory site build/angled.gguf test/gguf/pick.lang aa build/pick.gguf pick txt:
build/engram gguf memory lookup build/angled.gguf test/gguf/pick.lang aa build/pick.gguf pick txt: 2
build/engram eval test/engram/memory.lang totals
```

The scan gives token 119 a vote of 1 and end a vote of 1/2. A vote for
end does not make an empty body legal. The final command checks the
separate three-token D9 example. It prints `(1/1, (1/2, (1/2, 0/1)))`.
See [the memory guide](docs/MEMORY.md) for the trace and wire format.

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
- `test/gguf/` holds file mutations, source programs and expected observations.
- The rest of `src/` and `test/`, plus `domain/` and `examples/`, hold the kit.

## Funding

Sponsor link: https://github.com/sponsors/MavenRain

## License

MIT or Apache-2.0, at your option. See `LICENSE-MIT` and `LICENSE-APACHE`.
