# Ollama bundle and stock export

Choose the target before writing. Use the [Ollama bundle](#exact-bundle)
for a local HTTP client that needs the exact law. Use the
[stock export](#stock-export) for a plain llama.cpp installation.
Both use the [fixture profile](GGUF.md). Neither command changes the
input, installs a model, starts Ollama or contacts a remote service.

**Stock runtime warning.** This target skips memory and has a different
probability law. Its grammar can admit ill-typed words. Only an exact
final check certifies a completion. Never label a raw stock sample as
certified.

[Execution proofs](PROOFS.md) use the complete directory receipt.
The exact role checks a draw. The stock role checks a proposed
suffix, even after a grammar match. Keep the API replay and the
loader checks for their respective targets.

## Common inputs

Build the [guest and adapter](../README.md#commands). Start with
fresh names. This example needs no model download.

```
make build
tcc -std=c99 -Wall -Werror -o build/fixture probe/fixture.c
build/fixture base build/base.gguf
build/engram gguf check build/base.gguf
```

Use one checked source file or put `--db DB` before `gguf` and
omit FILE. ID is a project ID. NAME selects a checked definition.
HISTORY describes a prefix of the replacement body. Use `txt:` for
empty history or `ids:` and comma-separated decimal text IDs for an
exact spelling. Each ID in this profile spells one byte. B counts
history and new text IDs together. End takes no text position.
Keep the [decoder limits](DECODE.md#limits-and-failure). A cutoff
anywhere in whole-program checking stops the computation.

Each writer prints one SHA3-512 receipt in lowercase hex followed
by LF. Save the 128 digits separately. Substitute the receipt for the
corresponding directory in each command. Repeat the writer with
`verify` in place of `write` and the same inputs to check freshness.
Success prints `ok`. This includes a check of the current source or
store revision. Direct use checks the pinned snapshot. A historical
receipt remains usable after a rename or relink. Check freshness
again when it matters.

## Exact bundle

```
build/engram gguf ollama write PROXY BASE FILE ID DIR NAME HISTORY B K N/D [MORE]
build/engram gguf ollama verify PROXY BASE FILE ID DIR NAME HISTORY B K N/D [MORE]
```

Supply the trusted adapter executable as PROXY. The native compiler
uses the same [additional inputs](TARGETS.md), k, prior, compiler,
program, model, tokenizer, goal, exact IDs, budget and scan policy.
The only model member is the byte-identical [native GGUF](TARGETS.md).
It has all three sections and all present key tensors. The Modelfile
binds its SHA3-512, uses a relative FROM, an identity prompt template
and context 256. Any template change fails replay.
The third member is the exact supplied executable, called
`engram-proxy`. It also supports the native and sidecar commands.

```
build/engram gguf ollama write build/engram-sampler build/base.gguf test/gguf/hole.lang aa build/ollama chosen txt: 1 2 3/1
build/engram gguf ollama verify build/engram-sampler build/base.gguf test/gguf/hole.lang aa build/ollama chosen txt: 1 2 3/1
build/engram-sampler ollama build/ollama RECEIPT audit
build/ollama/engram-proxy ollama build/ollama RECEIPT replay 1
```

The last command emits ID 260 then end. Its body is `61` in hex.
ID 100 also spells `a`. The two paths have different mass.
Tape 1 gives emitted weight 4018398/4025731 and rendered weight 1/1.
Use `step`, `audit`, `sample BITS`, `replay BITS`, `rows`, `list`,
`facts NAME`, `value NAME` or `eval NAME [ARGS...]` as in the
[native consumer](TARGETS.md). No authoring path is required.

### One request

Use `http BITS` for one complete HTTP/1.1 request on stdin and one
response on stdout. Close stdin after the body. Use `unix SOCKET BITS`
for a single local client. Choose a fresh socket name in a private
directory. The listener uses AF_UNIX, accepts once and removes the
name before parsing. It never binds a TCP port. For the example
above, start this command from the repository root.

```
build/ollama/engram-proxy ollama build/ollama RECEIPT unix build/one.sock 1
```

From a second terminal use the same working directory. Replace
RECEIPT inside the model name. Save the complete reply including
headers for verification.

```
curl --noproxy '*' --unix-socket build/one.sock --include --output build/reply.http -H 'Content-Type: application/json' --data-binary '{"model":"engram-RECEIPT","prompt":"chosen ids:","stream":false}' http://localhost/api/generate
```

The interface is a subset of [Ollama generate](https://docs.ollama.com/api/generate).
Only `POST /api/generate HTTP/1.1` is defined. Require CRLF lines,
a final empty line, one Host, Content-Type application/json and
a positive decimal Content-Length without leading zeros. Host is
localhost or 127.0.0.1 with an optional port in 1..65535. Extra
headers may be User-Agent, Accept, Accept-Encoding and Connection
close. Header names are case insensitive. Reject duplicate fields,
folds, transfer encodings, unsupported headers and missing bytes.
Stdin must end at the declared length. The socket serves one frame
and closes. There is no pipelining. Allow 4096 header bytes including
the separator and 8192 body bytes. The listener waits 30 seconds.
The socket read and write each have a 15 second alarm.

The JSON object needs exactly one of each required field. Order
does not matter. The only option is `"raw":true`. Compare keys after
unescaping. Accept ASCII strings, standard escapes and nonzero
ASCII Unicode escapes. Reject duplicate or unknown keys, trailing
data, NUL and malformed JSON.

| Field | Required value |
|---|---|
| model | `engram-` followed by the directory receipt |
| prompt | NAME, one space and `ids:` followed by the actual history IDs |
| stream | false |

Use `chosen ids:` for the empty history in this example. For a
one-ID prefix use `chosen ids:260`. A different ID for the
same text changes the request. The proxy computes its own forecast.
It never asks Ollama to choose a token. The llama.cpp loader gets
the checked private base stream. The C forward pass sees the pinned
inputs and rechecks the observations. See [memory](MEMORY.md) and
[exact choices](TARGETS.md). Use `-` for zero bits, up to 4096 binary
digits or `random` for fresh local bits. Only the consumed prefix
appears in the trace. Use that prefix for replay.

### Replies and failures

A complete 200 reply has the model name, `response` containing the
new suffix, `done_reason` equal to `stop`, `engram_trace` and
`done` equal to true. The trace is the entire sampler report with
LFs. It records the choice of end, IDs and hex bytes of the complete
body and both exact probabilities. JSON maps a byte to the scalar
of the same number. Decode those scalars back to bytes. Do not
UTF-8 encode a non-ASCII scalar as the original source byte.

All responses use application/json, Connection close, Content-Length
in bytes and a final LF in the body. A 422 response contains only
`error` and `engram_trace`. It distinguishes `no legal completion`
from `legal but unsupported`. It has no sampled word. Both 200 and
422 are completed computations with exit 0.

| Status | Meaning |
|---|---|
| 400 | Invalid request, JSON or tape |
| 404 | A different model receipt |
| 409 | Prompt mismatch or failed package check |
| 413 | Header or body above the byte cap |
| 503 | Inconclusive, including insufficient random bits |

Check the full decimal length for valid digits. A positive length
above the body cap gives 413 even if it exceeds U64. A malformed
length gives 400. Parse all of the JSON before comparing the model
and then the prompt. An overlong value cannot match a shorter
expected string. A model mismatch gives 404 even if the prompt also
differs. An overlong prompt with a valid model gives 409.

These errors carry an `error` code. Diagnostics go to stderr.
Invalid invocation, unreadable replies, broken transport or a
failure before request handling can give only a diagnostic. Check
process status as well as both streams. A signal, timeout, truncated
message, incomplete end or failed write gives no certificate.
The reply including its framing must fit in 1 MiB.

```
build/engram-sampler ollama DIR RECEIPT verify-reply BITS REPLY
```

Supply the original request on stdin, through its last byte and EOF.
Use a fixed tape. Verification checks every byte of REPLY against
an independent unshared replay, including status, headers, lengths
and escaped trace. It prints `ok` only on equality. For 422 this
confirms the absence of a draw. Verification cannot turn a 422 or a
resource cutoff into a certified filling.

## Stock export

```
build/engram gguf stock write BASE FILE ID DIR NAME HISTORY B
build/engram gguf stock verify BASE FILE ID DIR NAME HISTORY B
```

There is no memory, key tensor, nearest-neighbor search, prior or
D7 distribution in this target. The ordinary model supplies logits.
A grammar masks actions. Even a perfect language match says nothing
about probability agreement. Use the [pinned CLI](../PIN) directly.

```
build/engram gguf stock write build/base.gguf test/gguf/hole.lang aa build/stock chosen txt: 1
build/engram gguf stock verify build/base.gguf test/gguf/hole.lang aa build/stock chosen txt: 1
build/engram-sampler stock build/stock RECEIPT coverage
llama-completion --device none --no-op-offload --no-kv-offload --fit off --offline --no-warmup --no-conversation --no-display-prompt --no-escape --no-perf --simple-io -ngl 0 -t 1 -c 256 --temp 0 --seed 1 -n 3 -lv 2 -m build/stock/model.gguf --file build/stock/prompt.txt --grammar-file build/stock/suffix.gbnf
build/engram-sampler stock build/stock RECEIPT accept txt:a
```

The expected suffix is `a`. The CLI's end-of-text display and extra
newlines are outside the suffix. Keep any actual layout in the
suffix. For exact control use IDs, such as `accept ids:100`. Require
a completed word and EOS. A length stop alone makes no such claim.
Use `accept` only to test the supplied suffix. It prints `accept`
or `reject CODE` after checking the entire replacement, obligations
and callers. This test does not establish how the suffix was sampled.
It needs the authoring inputs only for freshness, via `verify`.
A stock consumer can run directly from the three CLI files. It
does not perform the Engram checks. Check the receipt and the inputs
before use. Require a new whole-program check before certification.

### Grammar judgment

Let H be the pinned history and let R be B minus its length. Require
0 <= R <= 2 and B < 256. For every byte suffix of length 0..R,
check the complete source with the decoded H and that suffix in the
hole. Include the empty suffix exactly when legal, except for the
empty-language case below. Include each legal single byte. For a
two-byte word, group all second bytes after a given first byte.
Use hex escapes and ordered alternatives in one GBNF root. If there
is no legal suffix, emit the empty string rule. This admits one
false positive. The final check still rejects it. The construction
never drops a word because of a zero weight or an unlikely history.

This profile requires printable ASCII, HT, LF or CR for the history
and every legal suffix. Reject the export if even one legal word
needs other bytes. Comments can trigger this condition. The GBNF
consumer operates on text. Its tokenizer may merge the aliases of
a rendered byte. The finite model has one text action per byte plus
aliases. The coverage requirement includes **every** legal ID word.

`coverage` loads the exact stock GGUF through the pinned, unmodified
llama.cpp library. It tokenizes the rendered prompt, checks the
pieces and allowance for the remaining suffix and EOS, and builds
the real grammar sampler. It separately enumerates all 261 text
IDs to depth R, including words below masked prefixes. It computes
membership on the entire program. A grammar word must pass every
action mask and the final EOS mask. Check every logit by ID.
Report the following counts.

| Field | Meaning |
|---|---|
| prompt | Stock prompt tokens including BOS |
| words | Visited ID words including the empty word |
| legal, texts | Legal ID words and distinct byte strings |
| admitted, rendered | Accepted grammar words and distinct byte strings |
| missed, extra | Legal words outside the grammar and grammar words outside the legal set |
| beyond | Text transitions allowed at the length boundary |

A miss fails the audit. Require zero beyond for this profile.
The command measures the pinned consumer on finite inputs. Other
versions, tokenizer rules and grammars need their own checks.
`list`, `facts NAME`, `value NAME` and `eval NAME [ARGS...]` give
the checked closed observations. The stock role has no `sample`,
`replay`, `rows` or proxy operation.

### Stock GGUF

Preserve all 12 original tensor descriptors and the full data area.
Keep the original metadata and append the eleven canonical S5 index
fields and the following ten fields in order. All scalar integers
are little endian. A byte array is a GGUF array of U8.

| Field | Type and value |
|---|---|
| engram.decode.law | String `stock-upper-bound` |
| engram.stock.schema | U32 1 |
| engram.stock.compiler | String `engram.finite.s9.ascii.suffix.1` |
| engram.stock.project | Project ID string |
| engram.stock.world | Byte array. U32 0 and exact file bytes or U32 1 and 64 store history bytes |
| engram.stock.goal | Checked goal name string |
| engram.stock.history | Byte array of U32 history IDs |
| engram.stock.budget | U32 total text budget |
| engram.stock.template | Exact prompt template string |
| engram.stock.grammar | Exact GBNF string |

Recheck the index from the world and reconstruct the goal. Render
the owner number, scope limit and remaining length in a comment.
Emit visible declaration names and kinds in order while space
permits. Follow them with the checked goal header and one literal
`{{ .Prompt }}` slot. The prompt file replaces this slot once with
the decoded history. These facts guide generation. The index and
the whole-program check determine scope. Reserve positions for BOS,
a possible space, remaining IDs and EOS. A prompt or mandatory header
that cannot fit causes refusal. Consumers must preserve prompt bytes,
including whitespace and escapes. If a CLI trims a trailing LF,
supply the prompt directly with a byte-preserving input method.

## Directory receipt and trust

Feed SHA3-512 the following fields. A part consists of a U32 byte
length and exactly those bytes. A U32 is little endian. Begin with
the role as a part and a U32 member count. Then feed each file name
as a part and its full content as another part in the order below.
Names are ASCII without any directory prefix.

| Role | Ordered names | Maximum bytes in the same order |
|---|---|---|
| `engram.ollama.1` | model.gguf, Modelfile, engram-proxy | 16 MiB, 1024, 16 MiB |
| `engram.stock.1` | model.gguf, suffix.gbnf, prompt.tmpl, prompt.txt, README.md | 16 MiB, 65536, 256, 256, 1024 |

Each member must be a nonempty regular file. Use the directory
name without a trailing slash. Reject extra names, missing members,
symlinks at the directory or member, and a proxy without owner
execute permission or with set-ID bits. Recompute the digest and
compare before interpreting the snapshot. Rebuild every derived
field in order. For the exact bundle compare the canonical Modelfile
and replay the native member. For stock regenerate the complete GGUF,
prompt pair, grammar and README. Check the original base byte for byte
at publication and verification. No automatic fallback is allowed.

Use a trusted executable and pinned dynamic libraries. Run the
trusted adapter to check a received bundle **before** executing
the bundled copy. Its protocol string is only a format check.
A digest binds bytes under the hash assumption. It neither signs
them nor identifies the sender. Obtain the expected digest through
a trusted channel. Keep the parent directory and files stable and
under trusted control while checking and using them.

Write in a private sibling directory. Flush each member, reopen,
check and publish with one exclusive directory rename. Fail closed
when exclusive rename is unavailable. Existing destinations are
preserved. Ordinary failures remove the private members. A kill
or crash can leave a private directory or a stale listener name.
No durability guarantee spans a crash or failure of receipt output
after rename. Treat such an output as unconfirmed. Verify it against
the authoring inputs. Never trust partial output.

## Measured boundary

On the generated model the local Ollama 0.40.9 service registered
the [Modelfile](https://docs.ollama.com/modelfile) and kept the
native model digest. A direct generate request failed with a
tensor count mismatch. Its Q8 cache also refused the eight-wide
heads of the original base. A separate out-of-profile control with
32-wide heads generated one token and stopped at the length cap.
This only tested the API. The exact path is the local proxy above.
It keeps every key tensor. See [validation](VALIDATION.md) for
the bounded tests and [the proof boundary](../SPEC.md#9-decisions-and-open-items).
