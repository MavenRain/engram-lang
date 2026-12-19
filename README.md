# engram-lang

engram-lang checks programs and adds compiler facts and typed examples
to a frozen GGUF model. Similar examples vote for the next token
or for ending a filling. The decoder checks whole programs and gives
exact probabilities for complete, well-typed fillings within a budget.

## State

S8 builds a [semantic index](docs/GGUF.md) and [memory](docs/MEMORY.md)
for a small F32 model. Use a file or a checked [SQLite store](docs/STORE.md).
The [finite kernel](docs/KERNEL.md) checks the entire program, including
proofs, [quotients and bounded series](docs/CELLS.md). A frozen C pass
produces forecasts and integer keys. The writer reopens the result and
replays the index, memory and [decoder](docs/DECODE.md). It keeps the
model tensors intact. The reference decoder enumerates at most two
remaining fixture tokens. The [C sampler](docs/TARGETS.md) loads
a checked base stream through llama.cpp. A native file stands alone
with its receipt. A sidecar needs its receipt and the unchanged base.
See [status](docs/STATUS.md) and [the specification](SPEC.md).

## When to use engram-lang

| Task | Use |
|---|---|
| Inspect checked declarations in the generated GGUF fixture | `build/engram gguf facts` |
| Add examples to a checked fixture without training | `build/engram gguf memory write` |
| Enumerate legal completions of a fixture body and check their exact law | `build/engram gguf decode step` |
| Sample a complete checked filling or replay it from bits | `build/engram-sampler` |
| Change the weights of a model | A training tool. engram-lang keeps the base tensors. |
| General application code | A general-purpose language |

## Targets

| Target | Output |
|---|---|
| llama.cpp native | One augmented GGUF and a C sampler. Available for the fixture. |
| Ollama bundle | Planned for S9. The GGUF file, a Modelfile and a local proxy. |
| Stock runtime | Planned for S9. A GBNF grammar and prompt facts. The probability law is different. |
| Sidecar GGUF | The base file stays identical. A second GGUF holds the additions. |

**Stock runtime warning.** This target skips memory and has a different
probability law. A grammar alone can admit ill-typed completions. The
planned export marks this with `engram.decode.law = stock-upper-bound`.
The [loader probe](probe/CAPABILITY.md#11-stock-gguf-loader) found that
the tested llama.cpp build refuses an extra memory tensor.

## Commands

Build with TinyCC, the system math library and SQLite 3.37 or newer.
Install the SQLite headers. The adapter also needs pkg-config and
the llama and ggml headers and libraries in [PIN](PIN). The guest
alone builds with `make build/engram`.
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

Complete the partial token `tru` at total text budget four. Use k = 2
and prior strength 3. The first command reads the S6 memory above.
The next two create and reopen a separate S7 package.

```
build/engram gguf decode oracle build/angled.gguf test/gguf/pick.lang aa build/pick.gguf pick txt:tru 4 2 3/1
build/engram gguf decode write build/angled.gguf test/gguf/pick.lang aa build/answer.gguf pick txt:tru 4 2 3/1
build/engram gguf decode step build/angled.gguf test/gguf/pick.lang aa build/answer.gguf pick txt:tru 4 2 3/1
build/engram eval test/engram/d9.lang answer
```

Only ID 104 completes `true`. The printed suffix is hex `65` for `e`.
Its conditional probability is 1. The last line uses D9's own five
tokens. It gives `((true, 2/5), (1/4, (3/4, 0/1)))`. See the
[decoder guide](docs/DECODE.md) for the end factor, the two cases
without a distribution and the distinction between words and text.

For a portable request, choose an unused file name. Keep the
128-digit receipt that the writer prints. Replace RECEIPT below.

```
build/engram gguf native write build/angled.gguf test/gguf/pick.lang aa build/native.gguf pick txt:tru 4 2 3/1
build/engram-sampler native build/native.gguf RECEIPT sample -
```

The only positive choice needs no bits. Expect `take 104 1/1`,
`take end 1/1` and `body 74727565`. See the [consumer guide](docs/TARGETS.md)
for sidecar use, store snapshots, verification and replay. A stored
receipt commits to one request. Verify against the current inputs
to detect changes since the build.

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
