# TinyCC and GGUF probes

2026-12-18. The host is the tcc-wasm kit in seed commit
`98181c98522c7462ba2497575c1a98e4108206bb`. The S1 probes add
guest inputs and a fixture writer. They leave the compiler unchanged.
[PIN](../PIN) identifies the tools.

**Result.** A checked kit function can trap. The tested stock llama.cpp
loads all three extra metadata keys, including a 64 MiB byte array.
It refuses the model with a single additional key tensor. Its generic
GGUF reader can still read that tensor.

## Method

Use a fresh checkout on macOS. Run `make build` at the repository root.
Run the commands below from that root. Each measured command used the
existing wrapper with this prefix, shown here for one check.

```
./probe/guard.py --rss-mb 1024 --timeout 45 -- build/langc check probe/host.lang
```

The guard polls process-group memory every 20 ms using macOS libproc.
The tables give one wall time and the largest child RSS in MiB from
the guard. The guard reports these as `wall_s` and `peak_child_mb`.
The largest child in this run used 211.4 MiB. The machine was shared.
Load was not controlled. Startup and polling count towards elapsed
time. These are observations, not performance guarantees.

Run `make check` for the kit regressions. The measurements here are
separate. Sections 1-10 concern the host. Sections 11-12 concern the
installed stock loader. Use the commands for an individual case or
repeat the tables in order. Put generated files under a fresh `build/`.
No network, model download or server is needed.

## 1. Commands

Each command in this table exited 0.

| Job | Command | Observation |
|---|---|---|
| Check | `build/langc check probe/host.lang` | `ok` |
| Normal form | `build/langc eval probe/host.lang squareOf 7` | `49` |
| Entries | `build/langc abi probe/host.lang` | Nine names, including `squareOf` and `movedPrice`. |
| Build | `build/langc build probe/host.lang -o build/host.wasm` | Wasm module. |
| Validate | `wasm-validate build/host.wasm` | No error. |
| Run | `node test/run-wasm.mjs build/host.wasm squareOf 7` | `49` |

## 2. Files and order

`build/langc check probe/host.lang probe/eta.lang` gave `USAGE` and
exit 2 for too many arguments. Checking a file containing `import Other`
gave `PARSE_EXPECT` and exit 1. The sample accepts earlier definitions.
`test/check/later.lang` gave `REFUSE_REC`. Supply one file in dependency
order. The planned hash imports have no implementation here.

## 3. Recursion and totality

`squareOf` is a fold on Nat. The checks on `test/check/rec.lang`,
`self.lang` and `later.lang` each exited 1. The explicit recursion
case gave this diagnostic.

```
langc: REFUSE_REC: loop: def rec is refused (rule R3); use fold or unfold
```

`build/langc ir` refused `test/ir/tree.lang` with `REFUSE_RUNTIME_TREE`
and `test/ir/closure.lang` with `REFUSE_RUNTIME_CLOSURE`. Both exited 1.
These are the F6 and F9 lowering limits. Structural termination alone
does not imply safe machine arithmetic.

## 4. Nat and the safety counterexample

Use the eval and run commands from section 1 with the named entry and
arguments below. Both engines returned the same observations.

| Entry | Observation |
|---|---|
| `floorSub` | `natSub 2 5` gives 0. |
| `product` | `natMul 6 7` gives 42. |
| `compare` | `natEq`, `natLe` and `flagIf` give 1. |
| `squareOf 7` | `fold` with `natAdd` gives 49. |
| `largest` | 18446744073709551615 |
| `increment 18446744073709551615` | `trap` |

A one-line `def tooBig : Nat := 18446744073709551616` gave
`LEX_NAT_RANGE` and exit 1. The `increment` definition passed both
check and build. Evaluation reported `EVAL_OVERFLOW` on stderr.
The evaluator and the Node harness both printed `trap` and exited 0.
S2 must rule out this execution before accepting a program.

## 5. Output

`eval` prints a value. `build` writes a Wasm file. The Node harness
calls its named exports. The ABI list contained the nine scalar entries.
It omitted the dependent pair, proofs and polymorphic function.
This route has no GGUF output.

## 6. Cost at 100 and 1000 definitions

For each N, generate `build/rowsN.lang` with one line per i from 1 to N.
Substitute the decimal i in the name and last argument. For i=1 use

```
def row1 : (x : Nat) -> Nat := fun (x : Nat) => natAdd x 1
```

Check and build as in section 1. Run `rowN 7` in the resulting module.
The results were 107 and 1007. All six commands exited 0.

| Step | N = 100, seconds / MiB | N = 1000, seconds / MiB |
|---|---|---|
| Check | 0.024 / 2.4 | 0.027 / 9.2 |
| Build | 0.027 / 2.9 | 0.049 / 13.8 |
| Run | 0.049 / 42.0 | 0.106 / 42.2 |

## 7. Parametric and indexed families

The embedded domain declares `Lot` with a Nat index. In
[host.lang](host.lang), `makeLot 3 250` checked at `Lot 3`.
`quoted` and `movedPrice` returned 250 on both engines.
The checker accepted the type parameter in `polyId`.
These one-line files each failed with exit 1.

| Input | Diagnostic |
|---|---|
| `def wrong : Lot 4 := makeLot 3 250` | `TYPE_MISMATCH` between `Lot 4` and `Lot 3`. |
| `family Box (A : Type 0) := box (x : A)` | `REFUSE_DATA`. |

A guest can use an indexed constructor. It cannot introduce this
family. This leaves F15 partial. A domain field whose type depends
on the index was not probed.

## 8. Sigma

`witness` produced 3 on both engines. `payload` checked as the proof
of that index. `build/langc check probe/eta.lang` printed `ok` and
exited 0. It uses `refl` to compare an open pair with the pair rebuilt
from its projections. Checking the following binder pattern instead
gave `PARSE_EXPECT` and exit 1.

```
def take : (s : Sigma (n : Nat) Nat) -> Nat := fun (pack x y) => x
```

## 9. Equality

The kit uses `Eq A x y`, `refl`, `cong f e` and `transport P e u`.
The same `typedId` in `probe/host.lang` checked at Flag and Nat.
`lifted` checked by congruence. Transport in the Lot family preserved
the price. `test/check/bad-refl.lang` gave `TYPE_REFL` and exit 1.
This test says nothing about cubical computation or univalence.

## 10. Axioms and names

`build/langc axioms probe/host.lang` gave `USAGE` and exit 2.
Use `check` for refusal. It accepted the positive file. On
`test/check/axiom.lang` it exited 1 with the following message.

```
langc: REFUSE_AXIOM: magic: an axiom has no proof (rule R2)
```

The same check on `test/check/core-name.lang` gave `REFUSE_NAME`.
On `test/check/data.lang` it gave `REFUSE_DATA`. Both exited 1.

## 11. Stock GGUF loader

Tested stock llama.cpp 1.1.0, build 12774, commit `171527522` on
Darwin arm64. The [fixture writer](fixture.c) emits a synthetic
GGUF v3 Llama model with one block, width 32, context 256, a
264-token vocabulary and 12 F32 tensors. Its embeddings and output
weights favor token `b`. It needs no external weights.

Check and build the writer once. For each tag in sections 11 and 12
use the last three commands, replacing `base` in both the argument
and file name. Use the guard prefix above. The writer refuses to
overwrite a file.

```
cc -std=c99 -Wall -Wextra -Werror -fsyntax-only probe/fixture.c
tcc -std=c99 -Wall -Werror -o build/fixture probe/fixture.c
build/fixture base build/base.gguf
llama-gguf build/base.gguf r n
llama-completion --device none --no-op-offload --no-kv-offload --fit off -lv 4 --offline --no-warmup --no-conversation --no-display-prompt -ngl 0 -t 1 -c 256 --temp 0 -p a -n 1 -m build/base.gguf
```

The file reader lists the GGUF directory. The `n` argument skips its
example data check. The second tool actually loads the model and asks
for one greedy token. Treat only exit 0 and output `b` as success.
The controls use the same CPU options. In an earlier run `-ngl 0`
alone still tried Metal. The explicit device settings remove that
dependency here.

The metadata cases add `engram.index.schema` (U32 value 1),
`engram.decode.law` (string `probe`) and `engram.memory.sites`
(U8 array). The extra tensor is `engram.memory.keys` with shape
(32,2) and 256 bytes. The writer prints the data offset. Starting
at that offset the first 108928 bytes matched the base byte for
byte in every variant. Only the tensor cases append another 256
bytes. The F32 case controls for the integer element type.
The `large` case adds F32 tensor `probe.pad.weight` with shape
(32,131073) and 16777344 zero bytes.

| Tag | File bytes | Metadata entries | Site bytes | Extra tensor | Model loader |
|---|---|---|---|---|---|
| base | 116192 | 18 | absent | none | 0, b |
| meta | 116352 | 21 | 32 | none | 0, b |
| key | 116512 | 18 | absent | I32 | 1, count mismatch |
| both | 116672 | 21 | 32 | I32 | 1, count mismatch |
| float | 116672 | 21 | 32 | F32 | 1, count mismatch |

`llama-gguf` read all eight files and exited 0. It listed 13 tensors
for key, both and float. On each of those three files the model
loader reported the same mismatch.

```
done_getting_tensors: wrong number of tensors; expected 13, got 12
```

A readable GGUF directory is insufficient for this model loader.
Keep the chosen key tensors in the knowledge package. A stock consumer
needs a separate export with base tensors only, or an adapter that
presents such a view. Neither integration was implemented here.

## 12. Size of metadata arrays

These variants increase just the length and payload of the one U8
array in meta. The array begins with 1, 2, 3, 4 and repeats the same
zero-padded 4096-byte block for the larger sizes. The verbose loader
reported the indicated array lengths. All three runs produced `b`.

| Tag | Elements | File bytes | Seconds | Peak child MiB | Exit |
|---|---|---|---|---|---|
| meta | 32 | 116352 | 0.220 | 25.3 | 0 |
| m1 | 1048576 | 1164896 | 0.171 | 27.1 | 0 |
| m16 | 16777216 | 16893536 | 1.806 | 68.3 | 0 |
| m64 | 67108864 | 67225184 | 9.010 | 211.4 | 0 |

64 MiB is the largest successful array tested. The maximum is unknown.
Plan for parser memory in addition to file size. These observations
cover this file shape, architecture and build. They do not establish
metadata preservation after rewriting, use of the added facts, the
accuracy of a decoder, or compatibility with Ollama or other versions.

## 13. Local generation and grammar

S9 used [the pinned builds](../PIN) on 2026-12-19. All inputs came
from the fixture writer. The shared Ollama service used a Q8_0 key
cache. We checked that the service was idle and that no model worker
remained before each run. We used fresh temporary model names. We
checked the registered digests and removed only those test names.

The [generated Modelfile](../docs/BUNDLES.md#exact-bundle) supplied
a relative model path, the identity template and context 256. Create
and show succeeded. Each POST to `/api/generate` used prompt `a`,
stream false, keep_alive 0, num_ctx 256, num_gpu 0, num_predict 1,
temperature 0 and seed 1. We observed these results.

| Input | HTTP | Result |
|---|---|---|
| Native with one key tensor | 500 | Loader expected 13 tensors and consumed 12 |
| Original base | 500 | Key cache block size 32 did not divide head width 8 |
| Wider head control | 200 | Response `b`, context 259,260,261 and length stop |

The control changed only offsets 332, 377 and 419 from 4, 4 and 8
to 1, 1 and 32. Offsets are zero based. The model fails the Engram
profile with GGUF_MODEL. It tests the local interface only. Model
SHA-256 values in table order follow.

```
b61d5f6a851050e4c2cc8c295246612092a8000fb37b1f962e7607d5732d627a
bcd0585f93cd9e34e33f0a1256d99566aa7e4de923a32612d15d919a80ce3f5d
49b370c3e59bd451532659f360843fad93fcacb9bfcd449c152e7f61b240cd9f
```

Registration does not establish generation. Keep the complete native
member and run the exact decoder in the proxy. The separate stock
consumer was unmodified llama.cpp. The
[mask audit](../docs/BUNDLES.md#grammar-judgment) checks the real
grammar sampler including EOS. See [validation](../docs/VALIDATION.md)
for its results and the standalone CLI checks.
