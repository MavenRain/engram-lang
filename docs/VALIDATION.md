# Validation

## S12, 2026-12-21 UTC

Run the [S11 checks](#s11-2026-12-21-utc) on new paths. Keep the
guest, the kit and the standalone sampler separate. Repeat with
TinyCC, Clang with ASan and UBSan, and a fresh TinyCC build from
the staged files. Use generated data. No listener, hosted model,
public listing, funding change or real payment is needed.

### Local price rule

Run [the four guest rows](../test/engram/s12.txt). Check the
[law](../test/engram/charge.lang) at every input. Its first
implementation failed with PATH_END. The checked result has 11 typed
definitions and one discharged law. The observations give zero for
a quote or cutoff and 1/100 for either completed judgment. The three
negative programs must refuse both check and evaluation with
PATH_END and no partial value. Recheck the canonical print and
compare all hashes. Keep the written source and the print separate.

### Local HTTP and measurement

Run `make check-engram`. Compare the [three frame digests](../test/engram/http/frames.sha256)
and the [measurement](../test/engram/http/measurement.json).
Use [the wire contract](DISCOVERY.md#wire-contract). Require one
complete response with the exact body length, event, mode, status,
process exit and empty stderr for each handled frame.

- Frame each of the accepted, refused and cutoff JSON bodies under
  [test/engram/http](../test/engram/http/). Include its final LF.
  Require the same 402 for all three. With simulation, compare
  each body with its expected JSON line. Require 200, 200 and 503.
  Match the ordinary checker with null for the inline file.
- Cover missing and repeated fields, invalid lengths, an extra byte,
  two requests, a short body, other routes, unsupported headers,
  a repeated key after unescaping, invalid UTF-8 and unknown options.
  Include mixed case, JSON whitespace and an escaped newline.
  The first complete example caught a refusal of legal JSON LF.
- Test the exact 4096-byte header, 8388608-byte body and 1048576-byte
  decoded string. Exceed each by one byte. Include a multibyte
  escape. Require 413 for size and 400 for malformed input.
- Check empty input, the six event labels, a quote and retry, 65536
  repeated completions and one more event. Reject a partial final
  line, a bad row after a valid one and request data. Require
  MEASURE_INPUT with no partial count. Check both actuals are null.

Validate [OpenAPI](../openapi.json) as 3.1 and check all nine
examples against their own schemas. Reject altered examples. Compare
the operation, command, price and limits across the discovery files.
Check the local MCP configuration against the guest handshake.
Read the inactive funding template as YAML. Render a private copy
using only the existing README sponsor link and verify that one
destination. Never install the copy or send a payment.

## S11, 2026-12-21 UTC

Run every [S10 gate](#s10-2026-12-20) on fresh paths. Include both
the original C pass and the exact decoder in the guest and sampler.
Preserve all four target checks, the independent public statements
and the separate proof arguments. Use the checked fixture profile
only for its listed bases. Keep the conditional roles separate.
Repeat the source gates below with TinyCC, Clang with ASan and
UBSan, and TinyCC on a clean index export.

### Source judgments

The [tool contract](TOOLS.md) and expected records precede the
commands. The earlier guest refused fmt, check --json and mcp with
USAGE. The placeholder declarations in [format](../test/engram/format.lang),
[progress](../test/engram/progress.lang) and
[session](../test/engram/session.lang) failed with PATH_END.
The first format attempt also needed an equivalence annotation.
Keep the guest laws and the seven unrelated negative inputs.
Check every [S11 row](../test/engram/s11.txt). On refusal also try
evaluation. Require the stated failure with no partial value.

- Check every accepted file in the guest manifests through S11
  and the ten hash examples from the store. Recheck the printed
  text, compare a second print byte for byte, run fmt --check and
  compare the full ordered hash listing. Require 56 fixed points.
  For the 240 refused and 4 inconclusive rows compare fmt with the
  expected status and code. Check empty stdout.
- Compare [format.expected](../test/engram/format.expected) directly.
  Expect the same nested product before and after printing.
  Exercise a global shadow, equal global contents, a function head,
  Sigma, transport and a directed square. Require FMT_DIFF on the
  original and silent success on the printed form.
- Use the generated base and [index.lang](../test/engram/index.lang).
  Write and verify both versions independently. Compare the full
  slot listings and all 64 program bytes. Require distinct revisions.
  Both crossed checks must fail with INDEX_WORLD.
- Each [report row](../test/engram/reports.txt) gives a path under
  test/engram, an exit status and the complete JSON line. Parse each
  result independently. Compare every byte including LF. Require
  empty stderr. Check the missing file, usage errors, quoting and an
  invalid path byte. Include failures in the lexer, parser, type
  checker, bounds, entry preparation and the checker work limit.
  Check both completed counts and the absent verdict for a later
  obligation. The cutoff retains 4 parsed, 2 typed and 1 discharged.
- Parse reports for all 290 guest manifest rows through S11. Require
  46 accepted, 240 refused and 4 inconclusive. Accepted files contain
  1005 typed definitions and 233 discharged laws. Keep the partial
  counts from the other files separate. Require a matching exit and
  verdict, a location and hint on failure, and no diagnostic on
  success. Discharged cannot exceed typed. Typed cannot exceed parsed.

### Local transport

Send [the frames](../test/engram/mcp.in) to a single mcp process.
Append a complete ping without its final LF and close the stream.
Require the [37 exact replies](../test/engram/mcp.expected) for
40 complete frames. Check IDs, protocol version, capability, both
schemas, tool payloads, errors and notification silence. Parse each
reply independently. Require exit 0 and empty stderr. Include escaped
duplicates, invalid Unicode, a NUL in the source, a missing name
from an earlier call, a cutoff and the successful retry. Run the
[guide exchange](TOOLS.md#local-mcp) separately.

Use a frame of exactly 8388608 bytes, then one extra byte. Check
bad UTF-8, an embedded zero, a malformed number and recovery at the
following ping. Separately exceed the decoded 1048576-byte source
limit and require IO_SIZE inside the tool result. Check another ping.

### Examples and token counts

Use the [skill](../SKILL.md), README and tool guide on the clean
export. Use only synthetic inputs. Check the statuses, complete
streams and expected answers. Keep the rejected examples. Repeat
the [benchmark procedure](../bench/tokens/README.md). Match all
12 observations in each language before counting. Compare all
42 rows including the Python prompt controls. Recheck the input
and ID digests. Decode the token sequences and compare every byte.
Use the pinned counts only for those samples.

## S10, 2026-12-20

Use [PIN](../PIN) and the [proof guide](PROOFS.md). Keep every
[S9 gate](#s9-2026-12-19). Run the kit overflow check separately.
Use fresh output paths for every build. Run large scans in series.
Check both guest executables with strict Clang diagnostics. Repeat
the full battery under AddressSanitizer and UndefinedBehaviorSanitizer
and on a clean export of the staged tree.

### Laws and independent statements

Check all rows in [s10.txt](../test/engram/s10.txt). An OK row
must succeed. For each refusal check the exit and diagnostic code on
both check and the attempted use. Compare locations in the logs. Require
empty stdout. Initial placeholders failed `compileLaw` and
`forwardLaw` with PATH_END. The first decoder example failed
BOUND_DOMAIN. After using a closed predictor state it failed
`residualLaw` with PATH_END. The arithmetic placeholder failed the
function path `air` with PATH_END. The earlier guest refused the
proof command with USAGE. The four positive examples and eight
negative controls now give 20 checks. These are finite examples.
The argument for the full verifier is in the proof guide.

Fix the expected report before asking for a proof. Construct the
seven framed fields independently, using the writer's checked
receipt as 64 raw bytes. Hash them with OpenSSL SHA3-512. Compare
the hex with the entire `proof claim` output including the final LF.
A claim can name a false output. It must still fail at proof time.
Compare `prove`, `verify` and, where applicable, `current` with
exit 0, exactly `ok` and LF on stdout and empty stderr. Check the
four saved files (member, claim, proof and full answer) before
and after verification. Use a new directory for the detached
check. Take just the verifier, the public members, pins, claims,
reports and proofs. Include the sidecar base. Exclude the project,
source store, writer, test tree and intermediate products.

### Execution coverage

- Compare forward reports for base and asymmetric at ID 260,
  position 1, zero at BOS, and the aligned file at `txt:a`,
  position 1. Keep the [S6 checks](#s6-2026-12-19) on layer
  outputs, exact bytes and key association. Check the six whole
  file digests. Change a base while keeping its predictions.
  Require the three given roles and reject a fixture claim.
- For each row of [draws.txt](../test/gguf/draws.txt) use the
  frozen request from [oracle.txt](../test/gguf/oracle.txt).
  Concatenate the fixed step and tape trace. Compare every byte
  for native, sidecar and Ollama. Include no completion,
  unsupported, positive mass, legal zero, forced zero history,
  ties, explicit close, longer valid fillings and aliases.
  Separately compare the two-decision digit draw to the unshared
  enumeration and [digit-pair.trace](../test/gguf/digit-pair.trace).
- Check all [stock rows](../test/gguf/stock.txt) with the S9
  five-member receipt. Require the proposed IDs and the independent
  whole-program result even after an admitted grammar word.
- Check repeated and joined memory requests. Change or omit an
  extra project. In a checked store freeze an import and a live
  caller separately. Rename the import and rename it back. Relink
  a caller. Require the old portable verification to pass and the
  current check to refuse each stale statement. Preserve all S3
  schema, transaction and caller checks.

### Refusal controls

Change the proof header fields, receipt, statement, execution
digest and field encodings. Swap commitments. Damage a cubic,
lose a round, replace a word, fold or final layer, or change a
salt, opened value, authentication sibling or transcript seal.
Test trailing, truncated, missing, empty and oversized files.
Exercise short, extra and reordered reports, changed observations,
the same position with a changed history tail, and noncanonical
positions. Use an independent claim even for the wrong results.
Make a second proof of the asymmetric forward run. Compare the
first 168 bytes. This run needs no cubic. Check that the next 64
bytes differ and verify both proofs.

For the chosen request change the role, fixture profile, source,
goal, prior, memory count, history ID, budget or tape. Alter an
unused bit while keeping the emitted suffix. Require the old
proof to fail. A short tape must give INCONCLUSIVE. A timeout or
signal supplies no judgment. Reject publication over a prior
file. Check all old bytes, including the previous proof. Require
no partial success output. Check exact diagnostics separately
from elapsed time, raw bytes and status. Keep failures as well as
successes.

### S9 compatibility

The S9 commit changed request handling after the published test
snapshot. Keep the old 64-request run. It exits 1 with three
expectation mismatches. Each child still refuses with exit 2.
Only these three HTTP responses and diagnostics differ.

| Input | Earlier status | Current status | Current diagnostic |
|---|---:|---:|---|
| Decimal length above U64 | 400 | 413 | HTTP_LIMIT |
| Long model | 400 | 404 | HTTP_MODEL |
| Long prompt with a wrong model | 400 | 404 | HTTP_MODEL |

Repeat all 64 with the [landed rules](BUNDLES.md). Require the same
child status and both streams as the first run. Only those three
test labels change from FAIL to PASS. Keep four more controls.
With the right model, a long prompt gives 409. With the right
prompt, a long model gives 404. A true stream flag after a long
field and a nondigit after a long length both give 400.

Four proxy diagnostics now name the offending file. Check a missing
proxy, a wrong executable, a nonexecutable source and a member over
the size cap. The S9 snapshot named the base GGUF for all four.
The exits and diagnostic codes are unchanged. Check byte lengths
before replacing a run prefix or executable path for comparison.

### Results

The TinyCC run passed 5941 retained observations across 41 reports.
The ledger uses the 64 landed HTTP checks. It excludes the expected
failure of the old suite, the four extra HTTP controls, the kit,
host, socket clients and separate process checks. There were 237
before snapshots. All 5810 status headers had the right payload
lengths. The counts for exits 0 through 3 were 3488, 874, 1403 and 45.

| Additional checks | Passes | Snapshots | Status headers |
|---|---:|---:|---:|
| Guest examples and refusals | 20 | 0 | 20 |
| Fixture forward | 16 | 4 | 16 |
| Proof and public input damage | 62 | 1 | 58 |
| Native | 150 | 30 | 150 |
| Trace and request changes | 19 | 1 | 19 |
| Sidecar | 150 | 30 | 150 |
| Ollama | 150 | 30 | 150 |
| Stock | 65 | 13 | 65 |
| Extra memories and model role | 25 | 3 | 25 |
| Conditional sidecar and Ollama | 16 | 2 | 16 |
| Store and stale bindings | 41 | 11 | 41 |
| Two choices | 6 | 1 | 5 |
| Portable file set | 45 | 0 | 45 |
| Detached verification | 18 | 1 | 18 |
| Private file check | 1 | 0 | 1 |
| Total | 784 | 127 | 779 |

The new headers showed 687 successes and 16 refusals with exit 1.
There were 75 exits with status 2 and one with status 3. All lengths
matched. Compare every raw claim and complete output before
checking the saved digests. In a second pass, check the SHA-256
of each proof in the snapshots.
For that comparison only, replace a verified proof digest by the
SHA-256 of its 168 public header bytes. The first combined digest
check ran out of runner memory after six rows. The same check
passed in four batches covering rows 1 to 5, 6, 7 and 8 to 15.
Every count matched the complete first pass.

The three exact roles produced the same 30 full reports. Each
triple had three different claims and three different proofs.
Each of the 56 files taken to the detached check kept its original
digest. This includes nine proofs and the standalone verifier.

The independent Clang build used AddressSanitizer and
UndefinedBehaviorSanitizer with recovery disabled. It repeated
the 41 retained and 15 proof reports with the same counts. All
1285 original GGUF files, four renamed models, 47 receipts and
39 request and reply pairs matched the TinyCC run before adding
the new proof files. The 40 matching retained report digests used
the checked prefixes. The remaining limits report agreed after
substituting the absolute executable name and checking the new
diagnostic length.

Compare the three path-dependent databases by schema and by both
directions of set difference on each table. Replay each entropy
draw. Verify the two isolated adapters and the first packaged
proxy against their own build. Use the same checked TinyCC proxy
for the remaining directory comparisons. Keep the separate kit
overflow product out of the sanitizer run.

The new runs agree on all 1303 GGUF files, 128 claim files
and 130 report files across the two builds. These counts include
the detached copies and refusal inputs. For the large archive
compare the 116 successful proofs separately. Check the nine
small detached copies against their originals. The two remaining
proof inputs are empty and oversized controls.

### Comparing proof files

Check all 25 saved mutations against the proof used in that run.
Reconstruct each by replacing its declared half-open byte range.
Reject a reversed interval, an out-of-bounds edit or a no-op.
Include swaps, deletions and appends. The cut at byte 39 leaves
only fixed header bytes. All other saved changes keep some
randomized data. Measure the whole proof first. The incomplete
trailer diagnostic must give that size minus 64. Check the
original proof digest on both sides of the refusal run. Use
these verified values to compare the complete damage reports.

Check copies in a detached directory against that same run.
Check the verifier digest separately. Compare the complete
verified reports after accounting for the fresh roots, file
prefixes and exact executable names. Preserve every original
file. Accept no change in a public claim, result, execution
digest or count.

### Cross checks

In a second directory, take the other build of the verifier, two
case lists and the complete public inputs. Check all 541 files.
There are no project sources, databases or links. The sanitizer
build verified all 116 TinyCC proofs for 115 distinct statements.
It checked 115 independently framed claims, all public headers
and the second masking of the asymmetric fixture. Compare the
complete original and detached file lists and hashes again.

Repeat this check for the sanitizer archive with the clean TinyCC
verifier. Use the sanitizer verifier for the clean archive. Compare
the 115 headers and the complete streams after replacing only the
exact directory prefixes. Require 348 different proof digests
across the three sets of 116. Include each second masking. Recheck
the nine proofs and five refusal cases in the smaller directory
with each alternate verifier as well.

In this TinyCC run, proofs ranged from 566488 to 580472 bytes.
Their lengths depend on the queries. The number of distinct
equations ranged from 89 to 49157. The use counts ranged from
29048 to 141282857. Do not use the size of the compressed table
as the cost of reconstructing the public execution.

As an extra control, compile the two-choice digit case with k zero
twice. Select the primary bag once and use no bag once. Both
reports have the same 3943 bytes. Both runs select IDs 12 and 55
and assign 1/1365 to the emitted word and its rendering. The
published proof headers differ.

| Selected bags | Distinct equations | Uses |
|---|---:|---:|
| Primary | 6982 | 141283071 |
| None | 6876 | 141282857 |

Use the matching report and public claim on each side. Swap only
the proof. Both swaps give PROOF_INVALID at the header, exit 2
and empty stdout. An earlier development proof for the primary
bag also failed this check. Keep that refusal separate from the
checks of the current proof format.

### Host checks

Run the strict diagnostic checks with C99 for the guest and C11
for the sampler. Keep both the C predictor and reference decoder
in both builds. The kit had 10 examples, 9 parse refusals, 19
check refusals, 32 evaluations, 10 IR cases and 13 valid Wasm
modules. All 813 differential cases matched. The review and
domain regressions passed. The separate kit overflow check
reproduced the traps in the evaluator and Wasm and the safe
value 18446744073709551615 in each.

### Local interface checks

Recheck the shared service and workers before a live test.
Defer the call if the state is unclear, a model is loaded or a
worker is stopping. Keep the mock and fixture checks separate.
The [S9 interface results](BUNDLES.md) repeated on the idle
shared service. The packaged fixture and the matching base
control returned HTTP 500. For the first, the service expected 13
tensors and reported 12. For the second, its cache block size was
32 with head width 8. The 32-wide control returned HTTP 200 and
one token, b, with context IDs 259, 260 and 261. It lies outside
the execution proof profile.
Each generated name was absent before the test and after removal.
Compare the model identity before generation and removal.

TinyCC and the sanitizer each checked 11 private socket exchanges.
Repeat all 11 on the clean export. They include
the two 422 cases, a short tape, an oversized request and a
relocated proxy. Interrupting the body produced signal 14 and an
empty reply. The next full request gave the correct 1089 bytes.
Check all four streams, process statuses and socket removal.

Interrupt prove, verify and current in separate processes on a
positive statement. Check the time limit, termination signal and
both streams. With a 20 ms limit all three gave status 124 and
empty streams. No new proof appeared. The original member, claim,
proof and report kept their digests.

## S9, 2026-12-19

Use [PIN](../PIN) and the [bundle guide](BUNDLES.md). Use new
outputs throughout. Run the large scans one at a time. The
[S8 checks below](#s8-2026-12-19) still apply to the exact member.

### Guest laws

Check every row of [s9.txt](../test/engram/s9.txt). On the first
attempt the [bundle example](../test/engram/bundle.lang) used a
state the guest could not recognize as a closed finite domain.
After fixing that input, the initial implementation failed
`exchangeLaw` with PATH_END. The [stock example](../test/engram/stock.lang)
failed `coverageLaw` with PATH_END. S8 rejected the two new writers
and the two consumers with USAGE.

```
build/engram eval test/engram/bundle.lang answer
build/engram eval test/engram/stock.lang view
```

Expect `inr ((0, (1, inr unit)), (true, 1/4))` and
`((true, 1/2), ((true, 1/2), (true, (false, true))))`.
The laws cover all frames and all actions of the two finite
examples. The five refusal programs claim a partial answer, reuse
a choice, prune a legal zero, certify an extra or equate the laws.
Require PATH_END on check and on evaluation of the earlier sentinel.

### Exact package and API

Use the S7 oracle inputs with the [requests](../test/gguf/generate.txt).
Each line gives a report name, the exact prompt, the history length
and the expected outcome. Publish all 16 cases. Compare the entire
model member with the S8 native bytes. Compare `step` and `audit`
and test each row of [draws.txt](../test/gguf/draws.txt). Use
`POST /api/generate` with the packaged receipt and the same tape.
Check the entire HTTP frame against the expected trace, including
the explicit end, suffix, complete body and both probabilities.
Then pass the request and saved reply to `verify-reply`. It must
recompute the unshared result. Successful negative judgments have
status 422 and no draw. Check all 30 cases.

Keep both spellings of a byte, exact ties, the selected union and
zero-mass legal actions. Check normalized live actions, words and
texts by integer cross multiplication. Require `Z*q = m` and unit
total for each positive distribution. Verify the first deciding
prefix of the supplied bits. For entropy, replay only the bits
actually used. Repeat the login and digit examples below. For
digits use `000000000111`. The first choice takes nine bits, the
second takes three. The emitted IDs are 12 and 55. Nine bits alone
give no completed word. Require exit 3 and HTTP 503.

Test request framing, headers, duplicate keys, escapes, lengths,
model names, actual IDs, invalid tapes and short bodies. Mutate
status, headers, end, bytes, weights and termination in saved replies.
Test a private socket, collision and idle timeout. Interrupt both
generation and verification. A cutoff has no D7 answer. Check for
empty output on the forced process timeouts. Require a fresh
successful request after interruption. See the
[local service probe](../probe/CAPABILITY.md#13-local-generation-and-grammar)
for the direct Ollama results. The service is outside the exact path.

### Unmodified stock runtime

Use [stock.txt](../test/gguf/stock.txt). Read the first 12 fields as
tag, base fixture, source stem, goal, history, B, word count, legal
ID count, legal text count, extra count, test suffix and expected
judgment. The rest of each line is literal GBNF, including any
alternation bars. Compare the entire grammar and all fields, then
run `coverage`. Across the 13 requests there were 138604 ID words,
88 legal words and 71 distinct legal texts counted per request.
There were zero misses and zero text actions beyond the limit.
The empty-language control admitted exactly one extra, the empty
suffix. The complete program rejected it with PARSE_EXPECT. The
two-digit example alone has 68383 words, 60 legal ID words and
50 legal texts.

Run the [pinned CLI](BUNDLES.md#stock-export) on all 13 exports.
Strip exactly the CLI end display and its three LFs. Preserve
all suffix bytes. Require EOS, no stderr and exit 0. Check each
output in the pinned world. Only the empty-language control fails
the whole-program check. Also force EOS alone, a double quote and
backslash, tab and digit, space and LF with small independent
grammars on the stock model. Reject oversized prompts, unknown
IDs and legal byte words outside the supported text profile.

### Replay and publication

For the base and `chosen` with empty history and B = 1, stock has
12 tensors and 39 metadata entries. Compare bytes 6573..7261 of
the base with 11889..12577 in stock. Compare the entire original
data area starting at 7264 with the stock data starting at 12608.
The first eleven added fields agree with the native index. Check
the marker and every following field. Use
[export.txt](../test/gguf/export.txt) for named byte changes.
Supply a new digest after mutations to reach the inner checks.
Keep the old digest tests as well.

Repeat file and store cases after edits, imports, rename, relink
and rejected updates. Compare immutable snapshots before and after
each refusal. Compare the closed observations. Remove all authoring
paths from the consumer's view. Run the shipped proxy in its new
directory. Run the stock CLI with just the relocated inputs.
Check the wrong role, extra and missing names, bad file kinds,
limits at and above the caps, an occupied destination and cleanup.
A failed write must preserve prior outputs and the user's base.

## S8, 2026-12-19

Use [PIN](../PIN) and [the consumer guide](TARGETS.md). These are
local CPU measurements on generated fixtures. The kit overflow
probe has its own gate. No model server, registry or paid endpoint
is needed.

### Laws and refusals

[The sampler example](../test/engram/sampler.lang) puts end first
and uses four equal intervals. An initial implementation that closed
on every interval failed `traceLaw` with PATH_END. On S7 the new
author commands returned USAGE. The consumer commands also failed
before the adapter was in place.

```
build/engram check test/engram/sampler.lang
build/engram eval test/engram/sampler.lang bytes
```

Expect `ok`, then `((true, 1/4), ((true, 3/4), (true, 0/1)))`.
Check Live, exact action weights, normalization and Z*q = m on every
legal action. The two nonzero text IDs render the same byte. The
last ID is legal at zero. Its weighted derivative has mass zero.
Its fresh residual has mass one. All four negative programs in
[s8.txt](../test/engram/s8.txt) fail with PATH_END, including when
asked to evaluate the earlier sentinel. They put a tie on the wrong
side, drop a legal zero, discard an alias or reuse a weighted prefix.

With the [hole fixture](../test/gguf/hole.lang), use the body
`fold (fun (x : Bool) => x) true 4097` at `chosen`. Set B = 36.
The first run reported BOUND_FOLD as an ordinary refusal and the
oracle returned no legal completion. Require exit 3 and empty stdout
in `accept`, `oracle` and both writers. The bound gives no D7 case.

### Model and consumer

Build the fixture writer as in the [README](../README.md#commands).
Its base is 116192 bytes. Check the digest against S6. Both
`build/engram-sampler check BASE` and the check with the correct
SHA3-512 succeed. Use a native package digest as the expected base
digest. Require VIEW_DIGEST before loader use. Check the base again.
The private stream is closed on both paths.

Repeat the stock check on the base and the native fixture. Supply
each file as MODEL. Use only generated local inputs.

```
llama-completion --device none --no-op-offload --no-kv-offload --fit off -lv 4 --offline --no-warmup --no-conversation --no-display-prompt -ngl 0 -t 1 -c 256 --temp 0 -p a -n 1 -m MODEL
```

The base loaded. The combined file failed with a tensor count of
13 against 12. Listing a directory did not test this. The adapter
keeps the I32 data. It passes only the exact base stream to the
loader and checks the API's vocabulary and model dimensions.

For [chosen.step](../test/gguf/chosen.step) use the two writer
commands in [TARGETS](TARGETS.md#commands). This fixture has
83 present rows. Use a fresh copy of the guest source. Set that
copy aside after writing. Copy the consumer into two fresh
directories. Give the first only the native package. Give the
second the sidecar and the base.
Use `sample 1` on the first and `replay 1` on the second. Require
exit 0, empty stderr and the same 768 bytes. The complete S7 report
is followed by these lines.

```
bits 1
take 260 4018398/4025731
take end 1/1
ids 260
body 61
emitted 4018398/4025731 rendered 1/1
```

| File | Metadata | Tensors | Data start | Total bytes |
|---|---:|---:|---:|---:|
| Base | 18 | 12 | 7264 | 116192 |
| S7 | 76 | 13 | 24576 | 144128 |
| Native | 85 | 13 | 25504 | 145056 |
| Sidecar | 67 | 1 | 18272 | 28896 |

For an independent byte check use half-open ranges. Start with
native [0,8). Append U64 counts 12 and 18. Append [24,6573) and
[24742,25431), two zero bytes and [25504,134432). Compare all
116192 bytes to the original. Compare the S7 additions [6573,23828)
to the same native span and sidecar [24,17279). Compare the final
10624 bytes of all three packages. Compare the S7 decoder span
[21269,23828) by SHA3-512 with native [24678,24742). Repeat model
loading and replay with alignment 128. Reject nonzero final padding.

### Words and tapes

Use [oracle.txt](../test/gguf/oracle.txt) for the 16 file requests.
Write and verify each role with the same project, history, budget,
k and prior. Its last column gives the S7 report. Compare the whole
report, including the observation and law digests. Check the zero
predictor's empty table. It gives 12 native tensors and zero
sidecar tensors. Preserve the closed row, list, fact, instance and
evaluation bytes for both roles.

[draws.txt](../test/gguf/draws.txt) gives the report, base, bits,
action and, for a draw, final IDs, full hex body, word probability
and text probability. An end action has no further action. Otherwise
append end with probability one in these one-step examples. A row
marked `none` must give only the original nonpositive report.
Use each of the 30 rows with both roles and with both sampling and
unshared replay. Compare all 120 results. Cover each positive action
in all 16 reports, including end and both spellings of a space.
Keep forced zero history, legal zero branches and the three cases
without a draw.

For digits repeat 0011 exactly 1024 times. The first endpoint is
1/5. Require INCONCLUSIVE on this entire tape. Change only the last
bit to 0. Require ID 51 after all 4096 bits. A 4097th bit is invalid.
For equal halves require 1 to choose the second ID. A random draw
must match one of the two exact traces. Replay its bit in both roles.
No statistical claim follows from that check.

At `chosen` give `txt:log`, B = 5, k = 0, prior 3/1 and `none`.
Compare [login.step](../test/gguf/login.step) to the exact oracle
and independent audit. Require 68383 nodes and one word. In both
roles sample and replay with `-`. The choices are 108, 113 and end,
each with probability one. Require IDs 111,114,106,108,113, body
6c6f67696e and identical 723-byte reports with traces.

For two choices with positive entropy use the zero fixture and
[digits.lang](../test/gguf/digits.lang). Use project aa and the
request `digit txt: 2 0 3/1 none`. Rebuild the full unshared report.
There are five single-digit words and 55 two-ID words. For 50 of the
latter, a space, tab, LF or CR sits next to a digit.
Two IDs spell a space. Five more words have a leading zero.
This gives 50 texts. Each action has raw weight 1/262. Hence Z = 1365/17984728.
The tab branch has mass 5/17984728 and conditional weight 1/273.
Nine zero bits select it. A fresh 111 selects digit 4 with weight
1/5. Require the report and [this trace](../test/gguf/digit-pair.trace)
in both roles for sample and replay. With only the first nine bits
require INCONCLUSIVE and no partial report.

### Snapshots, limits and failures

Check the file and store forms of the two-project vote against
[combined.step](../test/gguf/combined.step). Check a four-slot
request with a repeated project. Each extra input is a checked S6
package. Check duplicates before union and reject stale revisions
even at k = 0. Recheck imports after moving the source database.
A rename and its inverse still change the revision. Relink an alias
with the same key and reject the old receipt. Refuse a broken slot.
Check the database bytes before and after a rejected edit. Replay
the frozen imported binding and its caller even with the store offline.

For the `store` rows start with two fresh databases. Import the
key returned by the second command. Rename back before writing.
Use MODE once for native and once for sidecar with separate outputs.

```
build/engram --db SRC add test/gguf/hole.lang
build/engram --db SRC query name twin
build/engram --db DB import SRC KEY copy
build/engram --db DB add test/gguf/client.lang
build/engram --db DB rename copy newPin
build/engram --db DB rename newPin copy
build/engram --db DB gguf MODE write BASE aa NEW reader txt:cop 4 1 3/1
```

For `four` use the angled fixture and a new DB. The two identical
arguments at the end are intentional.

```
build/engram --db DB add test/gguf/changed.lang
build/engram --db DB gguf memory write ANGLED bb MEMB
build/engram gguf memory write ANGLED test/gguf/pick.lang cc MEMC
build/engram gguf MODE write ANGLED test/gguf/pick.lang aa NEW pick txt:tru 4 2 3/1 db bb DB MEMB file cc test/gguf/pick.lang MEMC file cc test/gguf/pick.lang MEMC
```

The damage manifests are relative to the files above. Offsets are
decimal and zero-based. The columns give a label, native offset,
sidecar offset, replacement hex or `cut`, and diagnostic. A missing
offset is `-`. Use `cut` to keep only the preceding bytes. At EOF
append the replacement. Recompute the supplied member digest after
each mutation so a stale receipt alone cannot explain refusal.

- [targets.txt](../test/gguf/targets.txt) covers all 67 fields,
  descriptors, model bytes, key bytes, padding, types and lengths.
  Also swap the first two fields of each namespace. Require exit 2,
  empty stdout and the specified error. The first sweep exposed a
  change from k = 2 to 88 that left all observations unchanged.
  Bind the complete decoder span to reject this inconsistency.
- [snapshots.txt](../test/gguf/snapshots.txt) prefixes the row
  with `store` or `four`. Check the imported binding, caller,
  coordinates, history, secondary projects and each extra tensor.
  These cases are in addition to receipt, role and base mismatches.

Repeat the 28 `decode.*` edits in each role. This time also
recompute `target.request` after the edit. For native hash
[21269,23828) and replace 64 bytes at 24678. For sidecar use
[14720,17279) and 18130. Recompute the receipt last. Require all
27 inconsistent requests per role to fail, including changes to the
observation digest and the oracle digest. The k edit has a different
outcome. With k = 88 the new member is valid. Both the original
receipt and verification against k = 2 must fail. Verify against
k = 88 and compare the unshared report to `chosen.step` exactly.

A native member exactly 16777216 bytes long must reopen. On a base
32 bytes larger, require GGUF_SIZE, no new output and no replacement.
An explicit sidecar still fits. Test failed creation, existing
destinations and failed checks. Verify the unchanged base, prior
outputs, store and cleanup of private names. A timeout, signal,
arithmetic cutoff or incomplete output cannot pass a law.


### Reproduction counts

Use fresh paths for each build. Keep the counts for S2 through S7
below. The full unshared S7 replay adds four checks. The S8 checks
are as follows.

| Cases | Checks |
|---|---:|
| Guest check, negative controls and alias sum | 10 |
| Initial write, reopen, load and sample | 19 |
| Checker cutoff | 7 |
| File requests and reports | 130 |
| Tapes with expected traces or no draw | 120 |
| Tape bounds | 12 |
| Imported pins and relinking | 94 |
| Multiple worlds | 116 |
| Damaged members, including setup and base check | 203 |
| Member sizes | 22 |
| Private view | 10 |
| Closed observations | 28 |
| Receipts, publication and stale inputs | 51 |
| Subtotal | 822 |
| Base, decoder and key byte comparisons | 12 |
| Alternate alignment and padding | 15 |
| Damaged primary and extra snapshots | 60 |
| Decoder edits with both digests recomputed | 62 |
| Random choices replayed with each reader | 4 |
| Full sample and replay at log | 7 |
| Two successive choices with fresh bits | 13 |
| S8 total | 995 |

Run the guest and adapter with TinyCC and independently with the
sanitizers in [PIN](../PIN). Repeat on a clean index export.
Compare status, both streams, product bytes and all store tables.
Use the S7 comparison rules for source paths. Compare each random
result to its own deterministic replays. Check `make build`,
`make check-engram` and `make check`. Check the separate kit probe.
Require 37 positive guest checks, ten hashes, 813 differential
cases with zero mismatches and both host regression suites.

## S7, 2026-12-19

Use [PIN](../PIN), the [decoder guide](DECODE.md) and fresh paths.
The guest and the kit have separate judgments. Every guest build
includes the finite oracle. No model server is involved.

### Before and after

On the landed S6 build the first 21 guest outcomes failed. D9 reached
the reserved head `mix`. The other positive files reached `words`.
The first four decoder command cases returned USAGE. Later checks
exposed a demand to enumerate a function space. Observe the exact
branch table and the conditional series instead. Keep the full path
on every action and both complete series.

The first package replay rejected `engram.decode.schema` as an
unexpected memory field. Give S7 its own explicit layout. Six closed
reads initially gave USAGE. Compare them now with the corresponding
S6 observations. Strict diagnostics also caught a prior initializer
and a token layout change. Keep source offsets outside the token.

A candidate `rat 1 0` first gave an ordinary refusal. Conditioning
then reported no legal completion and publication succeeded.
The corrected admission, oracle and writer all exit 3 with empty
stdout. Reopening the earlier package is inconclusive too. The
neighbor `rat 1 3` passes. Arithmetic exhaustion never justifies
an exact negative result.

### Reproduce the judgments

- Run [s7.txt](../test/engram/s7.txt) in order. Each file must give
  its listed check result. On refusal also try `eval FILE sentinel`.
  Require empty stdout, the same code and the right status. Check
  D9 in the file, S5 index and SQLite store. The result must be
  `((true, 2/5), (1/4, (3/4, 0/1)))`.
- In [bodies.txt](../test/gguf/bodies.txt) the four columns are
  binding, history, file result and store result. Use
  [hole.lang](../test/gguf/hole.lang) and the base fixture. Compare
  each whole result. Require an unchanged database. With
  [adjacent.lang](../test/gguf/adjacent.lang) keep the parentheses.
  Merging tokens or swallowing the next declaration must fail.
- [oracle.txt](../test/gguf/oracle.txt) gives fixture, source stem,
  project, memory stem, binding, history, B, k, alpha and expected
  report. Use the S6 fixture writer in [probe](../probe/fixture.c).
  For each distinct memory stem first write and verify an S6 package.
  Compare `oracle` and `audit` with every byte of the listed report.
  Write a fresh S7 package. Reopen with `verify` and `step`. Require
  the same report. Check status and both streams at each step.
- For the tilted case start with the angled fixture. Set the F32
  coordinate at byte 40672 to 0 and that at 74592 to 16. Use
  little-endian bytes 00000000 and 00008041 in hex. Only ID 261 has
  positive root mass. [Live](../test/gguf/live-zero.step) still has
  all four legal actions. With [two names](../test/gguf/two-names.lang)
  only the two IDs for a are legal. Neither has root mass.
  Forcing a gives a fresh end factor of 1/262.
- With zero keys and [digits](../test/gguf/digits.lang), exactly
  five words pass. Each weighs 1/68644. Check Z = 5/68644 and
  every q = 1/5. For [a legal prefix](../test/gguf/prefix.step),
  stopping now and five whitespace continuations pass. The two
  space IDs give one rendered extension.
- At [k = 2](../test/gguf/tied.mix) check the mixed end probability
  `(3 * 7333/4011065 + 1/2)/(3 + 3/2) = 4055063/36099585`.
  Compare S6 lookups with the mix reports. Include duplicate inputs,
  an absent key, an unknown descriptor and an empty selection.
  For [three projects](../test/gguf/joint.mix) all three equal top
  scores survive. Check the [wide vote](../test/gguf/wide.mix) and
  [large prior](../test/gguf/large.step) by integer cross products.

### Bytes and state

Use the base fixture, hole.lang, project aa, binding chosen, empty
history, B = 1, k = 2 and alpha = 3/1. Compare all 6549 base metadata
bytes from offset 24, 4322 index bytes from 6573 and 10374 memory
bytes from 10895. The 28 fields occupy [21269,23828). Compare the
689 model descriptor bytes and the 58 key descriptor bytes. The
108928 model bytes start at 24576. All 10624 key bytes follow.

Apply each line of [decode.txt](../test/gguf/decode.txt) to a fresh
copy. Use the tag, decimal offset, hex replacement or `cut`, and
expected diagnostic. Require exit 2 and empty stdout. This covers
every field, the inherited scan, model and keys, truncation, extra
bytes and padding. Reopen older packages with their own readers.
Reject mismatches between readers and formats.

Check imports with the private source database offline. Preserve
the alias and caller obligations after relinking two equal keys.
Check rollback after a failing proof. Change a name and restore it.
The old revision must still fail. Corrupt a disposable link.
Require rejection on read, write and plug. Compare digests around
failed writes and verify the previous result again.

Use the directory-only mode `llama-gguf FILE r n` from the probe.
It accepts the valid directory and a copy with a changed decode
law. Only the Engram reader checks that law. The sample data mode
expects its own first tensor value of 100. This fixture starts at 1.

### Regression gates

Run `make build check-engram check`. Require 36 guest checks,
ten hash commands and strict C diagnostics. Keep the host regressions
and their 813 differential cases. Repeat the seven kit overflow and
safe-value observations separately.

Run S2 through S6 below. The five groups have 284, 677, 441, 804
and 723 checks. The S7 groups use the following counts.

| S7 group | Checks |
|---|---:|
| Guest paths and refusal controls | 26 |
| D9 proofs and stored answers | 16 |
| Plugging in files and stores | 67 |
| Forecasts and eligible bags | 51 |
| Direct and unshared sums | 66 |
| Closed observations | 15 |
| Format damage | 51 |
| Bytes, versions and publication | 47 |
| Limits and arithmetic | 37 |
| Stale inputs and parameters | 37 |
| Relinking, imports and aliases | 40 |
| Write, reopen and compare | 118 |
| Extension of log to login | 4 |
| Total | 575 |

Repeat the 3504 checks in a fresh index export. Also use a separate
guest with the sanitizers in [PIN](../PIN). Use fresh paths and
compare status, both streams, bytes and database contents. The S3
bulk and fan databases store the source path. Compare all tables
in both directions after substituting just the run prefix in that
column. Check each raw digest against its own database first.

Separately run the full unshared `audit` for `chosen txt:log 5 0
3/1 none` on the base fixture. It reconstructs 68383 prompts.
Require [login.step](../test/gguf/login.step) exactly. A timeout
is a failed test.

## S6, 2026-12-19

Use [PIN](../PIN) and [the memory guide](MEMORY.md). Build the
fixture with TinyCC. Use a fresh directory for each run. The guest
uses its own forward pass even for generated bases.

### Before and after

The [guest suite](../test/engram/s6.txt) missed 57 of 58 outcomes
on S5. Only the file of ordinary typed sites already passed. The
first eight command checks returned `USAGE`. Later checks exposed
a finite table demand during key substitution and incomplete type
rendering. Fresh binders and resolved types fixed these cases. The open Gram path still
quantifies over both full keys.

### Frozen arithmetic

For [the asymmetric trace](../test/gguf/asym.forward), use BOS and
token 260 at positions 0 and 1. Let e be 10995116/2^40. Put
u = 1/sqrt(1/32 + e) and v = 2/sqrt(4/32 + e). The two nonzero
query pairs are v/4 at angle 1 and v/2 at angle 1/1000. Relative
to self, the BOS scores on heads 0 and 3 are
u v cos(1)/(16 sqrt(8)) and -u v cos(1/1000)/(8 sqrt(8)).
The two BOS weights are 0.59434937 and 0.19561492.

The attention residual adds 0.55357564 and -0.56876339 at 3 and 6.
The down projection adds -0.75392662 and 0.41166975 at 4 and 7.
The five final coordinates at 1, 3, 4, 6, 7 round to
(1250,346,-942,-355,257). Their squared norm is 2761654. The end
mass is 2518002. IDs 260, 261 and 263 get 13522571, 124652 and
16777216. Adding 258 copies of 4949336 gives 1309871129 in total.
Compare every line of the trace, including intermediate observations.

Transposing the query weights gives a zero query and norm 2484157.
Moving the observation one position gives 2333046. A later token
that would overflow leaves the earlier trace unchanged. The
[original base](../test/gguf/base.forward) gives 1448 at 0, squared
norm 2096704 and mass sum 32088520. The [zero case](../test/gguf/zero.forward)
has no key and total mass 4395630592.

### Laws, bytes and state

Use [gram.lang](../test/engram/gram.lang) for one `Path Gram` over
both keys. The padded example gives (-7,14,21). The extreme opposite
keys give (-2146959392,2146959392,2146959392).
The [D9 example](../test/engram/memory.lang) gives (1,1/2,1/2)
at k = 2. The [wide sum](../test/gguf/wide.votes) for
263 agrees by cross multiplication with six terms from the rounded
rows. Both reduced limbs have 36 decimal digits. At k = 1 all 4096
equal maxima survive. The selected origins and counts include 205
end actions.

For `angled`, [pick](../test/gguf/pick.lang) and project `aa`, compare
689 descriptor bytes at 6573 and 9364 and 108928 model bytes at
7264 and 10112. The extra tensor occupies [119040,119680).
Changing a label leaves the prior forecast and 128 key bytes equal.
Changing an unseen suffix leaves all five vectors equal.
The separate GGUF directory reader reports 48 fields and 13 tensors,
including a 32 by 5 I32 tensor at relative offset 108928. It also
opens a file with a flipped sign. Engram rejects it with `MEMORY_KEY`.
This reader tests layout only.

### Gates

`make build check-engram check` passed 32 positive guest files,
ten hash checks, strict C diagnostics, the host regressions and
813 differential cases with zero mismatches. Keep the S4 kit probe
separate. The bad evaluation and Wasm call still print `trap` with
exit zero. The safe neighbor gives 18446744073709551615.

TinyCC and Clang with address and undefined behavior sanitizers each
passed 284 S2, 677 S3, 441 S4, 804 S5 and 723 S6 checks. There was no
sanitizer diagnostic. S3 counts the reopen and retry as evidence after
a deliberate interruption. Never accept a crash, timeout, cutoff or
an incomplete run as a judgment.

| S6 group | Checks | Evidence |
|---|---:|---|
| Guest | 61 | Five positive files and 28 refusals under both check and eval. |
| Forward | 36 | Tokens, traces, rotations, orientation and range errors. |
| First package and bags | 77 | File queries, ties, origins, zero, absence and multi-project votes. |
| Wire | 163 | 71 [mutations](../test/gguf/memory.txt), setup and independent slice comparisons. |
| Store and replay | 286 | Links, shadows, pins, stale worlds, offline data, rollback and S5 results. |
| Limits and sums | 54 | Context, rows, total positions, wide counts and the 16 MiB boundary. |
| Sites and identity | 46 | Resolved types, unknown facts, causality and four independent digests. |

Compare statuses and both streams with run paths accounted for.
Of 585 generated files per run, 582 matched byte for byte, including
all 463 GGUF files. Three S3 databases record the run prefix in
`bindings.file`. After replacing just that prefix, the schema and all
five tables matched in both directions. The 31 S6 preservation checks
include old outputs and inputs across failed writes.

## S5, 2026-12-18

Use [PIN](../PIN) and the [file and index judgments](GGUF.md).
Use new paths for tests. Keep generated bases, packages and databases
outside the source tree or in an ignored build directory. The kit
and the guest have separate entry points.

### Before and after

The first run on the S4 baseline generated the base but missed all
17 requested guest outcomes with `USAGE`. After the first round trip,
rechecking the largest history table exceeded the work limit. Reusing
the state-independent products and the first action kept every triple
check. Both passes now fit. The existing cutoff still gives no evidence.
A full-size base exposed an unclear output error. The writer now
measures the exact layout first and reports `GGUF_SIZE` at the output.

### Gates

`make build check-engram check` checked 27 positive files, ten hash
files and strict C diagnostics. The kit passed 813 differential cases
with zero mismatches, the review regressions and domain tests.
The separate overflow probe still prints `trap` with exit zero on
the bad call. The safe neighbor gives 18446744073709551615. This
test demonstrates the kit limit. It confers no guest judgment.

TinyCC and a separate Clang build with the S2 sanitizers each passed
284 S2, 677 S3, 441 S4 and 804 S5 checks. No sanitizer diagnostic
appeared. S3 includes the deliberate interruption. Only the subsequent
reopen and retry check guest state. Compare exit status, stdout and
stderr. A crash, timeout or exhausted check certifies nothing.

| S5 group | Checks | Required evidence |
|---|---:|---|
| Emission and mutations | 145 | Fixture, [guest manifest](../test/engram/s5.txt), 126 byte rows, a short header declaring 64 tensors and direct package queries. |
| Checked worlds | 359 | All 27 positives as files and stores. Compare 49 observations in four ways. |
| Store changes | 121 | Rename, edits, relinks, old data, rollback, offline import, stale proof and history. |
| Independent bytes | 65 | Directory, weights, digests, root order, repeatability, failure paths and 43 instance results. |
| Metadata | 58 | All scalar tags, array tags and alignment. Reopen each accepted variant. |
| Counts and work | 18 | Exact and excess key, text, entry and array limits. |
| File and table sizes | 17 | Maximum base, maximum package and excess bytes. |
| Restored facts | 21 | Exact closed scope and slot answers. Compare program and revision. Confirm no file after cutoff. |

The S5 runs include 66 unchanged-file checks each. Their 267 GGUF
files and 33 closed databases per build matched byte for byte. This
includes deliberately invalid inputs. Three S3 databases record
different generated source names. Both directions of a row comparison
on all five tables agreed after substituting the run prefix in the
file column. The two renamed 512-caller stores produced identical
packages. Cross-reading one gave 515 for `caller512`.

### Build and reopen

Follow the [README example](../README.md#commands) with the base mode
of [fixture.c](../probe/fixture.c). The first file below is the base.
The second uses the exact [index source](../test/engram/index.lang).
The third uses a new store after adding that same source once.

| Input | SHA-256 of complete file |
|---|---|
| Base | `bcd0585f93cd9e34e33f0a1256d99566aa7e4de923a32612d15d919a80ce3f5d` |
| File package | `b458f394b140f2d8b9660e41de72f0a261f5994d5c8f48140d21a69d53bb649f` |
| Store package | `7e0e9fe18ca1aa5b3dbed029c18638388bb439571c3394751ef53d8b079eef2b` |

```
build/engram --db build/fresh.db add test/engram/index.lang
build/engram --db build/fresh.db gguf write build/base.gguf build/store.gguf
build/engram --db build/fresh.db gguf verify build/base.gguf build/store.gguf
build/engram --db build/fresh.db gguf facts build/base.gguf build/store.gguf shadow
build/engram --db build/fresh.db gguf eval build/base.gguf build/store.gguf observed
```

The store exposes 31 globals at this binding. File binding 4 sees
only the first three. The binder named `choice` becomes `v0` on store
replay. Its use still refers to location 5 in binding 4. Expect
`((false, true), (true, false))` from both packages. Compare files
and stores directly and after `gguf eval`. Include `full-table.lang`
on `visit 61`. All four answers must give `(true, 61/64)`.

Run `gguf write` on every row of [s5.txt](../test/engram/s5.txt).
Use `test/engram/` as the prefix. Require exit 0 and `ok` only on
the first row. The nine guest errors require exit 1 and their code.
The cutoff requires exit 3 and `INCONCLUSIVE`. Require empty stdout
on each refusal. Retest the cutoff with an absent output. It must
stay absent. Never publish on an unused, hidden or proof failure.

### Check the wire without the writer

Use zero-based byte offsets with an exclusive end. The generated base
is 116192 bytes. The file package is 130688 bytes. The generic reader
reports GGUF v3, alignment 32, 29 keys and 12 tensors in the package.

```
llama-gguf build/example.gguf r n
cmp build/base.gguf build/example.gguf 7264 21760
```

Compare the first 16 bytes, the new count 29 at 16, all 6549 bytes of
base metadata at 24 and the 689 descriptor bytes moved from 6573 to
21045. The last command checks all 108928 bytes after the two data
starts. Re-emit to a new path and compare the entire files.

Compute each SHA3-512 independently, for example with OpenSSL. Read
64 bytes at the package offset in the left column.

| Offset | Input to the hash |
|---:|---|
| 6706 | Every byte of the base |
| 6816 | Base bytes from 477 to 6573 |
| 7101 | Little-endian U32 31 and the 31 raw keys from `hash` in order |
| 7210 | One zero byte, the raw source digest, then package bytes 13882 to 20401 and 20444 to 21045 |

Compare every name and key in `gguf list` to `hash`. File and store
have identical program bytes and different revisions.
Compare `gguf facts` to the five `.facts` files in [test/gguf](../test/gguf).
For [values.txt](../test/gguf/values.txt) the first field selects the
index source or [store cells](../test/store/cells.lang) as a source
file. The second names the binding. Require the last field as exact
hex or the exit 2 diagnostic `NO_INSTANCE`. In particular the two
proofs inside `evidence` and `duplicate` give the same instance. Their
declaration keys differ. The left and right proof alternatives keep
tags 08 and 09. A legal zero retains a one bit.

### Refusals and boundaries

Use a fresh copy for every row. [base.txt](../test/gguf/base.txt)
and [tensors.txt](../test/gguf/tensors.txt) apply to the base.
[pack.txt](../test/gguf/pack.txt) applies to the file package.
Each row gives a label, decimal offset, hex bytes or `cut`, and
expected result. Overwrite at that offset, append at EOF or keep
only the bytes before a cut. Run `gguf check` on bases. Run
`gguf verify` against the unchanged base and source on packages.
Expect exit 2 with the stated code and empty stdout, or exit 0 with
`ok` and empty stderr for `OK`. A 24-byte header claiming 64 tensors
gives `GGUF_TRUNCATED` without following a tensor offset.

The `pkg-twin-link` row assigns slot 0 of `use` to the other binding
with the same key. The generic reader accepted the directory and
read all tensors. Verification gave `INDEX_SLOT`. The same structural
test alone cannot check a legal zero, a local use or a proof key.
Verification against a different valid world also fails.

For [extra.txt](../test/gguf/extra.txt), set the metadata count to
19. Insert the third field as raw hex at 6573. Follow it with the
689 descriptor bytes and the number of zero bytes in the second
field. Append the unmodified tensor area. Require the fourth field
as above. Write and verify the accepted bases.

- Try 110 more U32 keys named `user.aa` through `user.jk` with first
  letter a through j and second a through k. Accept 128 total keys.
  Refuse 129. Try key sizes 127 and 128 and string sizes 65536 and 65537.
- Add two Bool arrays with 65536 and 64744 elements. With the three
  token arrays this fills the 131072 element budget. One more element
  gives `GGUF_WORK`. An oversized byte array gives `GGUF_COUNT`.
- Insert two byte arrays named `user.a` and `user.b`. Use 8388608
  U8 zeros then 8257860 I8 zeros. The new package fills 16 MiB.
  With 8272356 I8 zeros the base fills 16 MiB. Writing its index
  gives `GGUF_SIZE`. Reject a file one byte over. A base above 16 MiB
  gets the view checks of [GGUF.md](GGUF.md) section F first. In the file package
  expand the object array to 8 MiB and realign. The other tables
  then exceed the total limit. Require `INDEX_SIZE`.
- Try a previous output, the base itself and a child of a regular
  file as destinations. Require `GGUF_EXISTS` or `GGUF_IO` as
  appropriate. Check the hashes of the input and previous output.
  Inspect the directory after failure for leftover private links.

### Store replay

Add [base.lang](../test/store/base.lang), freeze and observe 6 for
`quote`. A rejected edit keeps that result and package valid.
[good.lang](../test/store/good.lang) changes the answer to 8.
Renaming `rate` to `cost` keeps 8 and changes the revision.
Use [index-relink.lang](../test/store/index-relink.lang) on the index
store. The links of `use` change from 1,2 to 2,2. Refuse the old
package. [index-edit.lang](../test/store/index-edit.lang) must
fail at `localLaw` and preserve the new state.

Import `selected` from the cell store as `transferred` with
[cell-import.lang](../test/store/cell-import.lang). Move the
closed donor offline. Verify and re-emit. Require identical package
bytes and `(true, (true, 1/3))`. On separate disposable databases
change the initial transaction number, delete a live link, remove a
hidden reference and drop a proof dependency. Expect `DB_HISTORY`,
`DB_LINK`, `DB_REFS` and `DB_REFS` respectively. Check rollback,
integrity and foreign keys before deliberate damage. Reopen unmodified
S3 and S4 data too. The checked results for `paid` and the scale
example remain 7 and `((true, 1/8), ((true, 0/1), (false, 0/1)))`.

These checks cover closed declarations, their relations and selected
observations. They do not establish the open-site law, model behavior,
Gram law, exact decoder or target compatibility.

## S4, 2026-12-18

Use [PIN](../PIN), [the cell guide](CELLS.md) and the
[store replay](STORE.md#s4-compatibility). Use a new database for each
positive file. Never reuse an earlier run's edit or import target.

### Before and after

The landed S3 checker missed all 75 outcomes in the first cell run.
A lexical error or an unknown form cannot establish descent. Subsequent
tests exposed a lost Nat annotation under `fold` and repeated work on
the 64-class fixture. The count test still accepts the old nested
`either`. The full table now fits the unchanged budget. Reuse requires
the same checked series value in the same type and arena.

The first indexed rule accepted two wrong steps. One changed its
result type away from the proposed section. The other had no letter
at which to observe a wrong arrow. Both now give `TYPE_MISMATCH`.
The positive fold under transport still checks. The direct function
space for the four-state action has 256 elements. Its use as a table
domain gives `BOUND_DOMAIN`. Keeping three images and fixing the sink
lets the guest prove equality of the full action on every input.

### Gates

`make build check-engram` checked 26 positive files, ten hash files
and strict C diagnostics. Run both manifests separately. Each build
passed the 284 S2 and 677 S3 checks described below. This includes
the original 42 unchanged-state checks. The deliberate interruption
gave no guest result. Reopen and retry supplied the state checks.

TinyCC and Clang with address and undefined behavior sanitizers each
passed the following 441 S4 checks. No sanitizer diagnostic appeared.
The count includes setup, storage and explicit request errors.

| Group | Checks | Required result |
|---|---:|---|
| [Manifest](../test/engram/s4.txt) | 128 | Check 12 positive files and 58 controls. Try eval of the early sentinel on every control. |
| File observations | 15 | Exact results with empty stderr. |
| Store | 140 | Add and reopen the 12 positive files. Try hash and add on every control. |
| Stored observations | 15 | Replay the same values after reopen. |
| Edits | 45 | Check lookups, evidence, propagation, rollback and rename. |
| Imports | 47 | Verify closure checks, damaged inputs, failed updates and removal of the source path. |
| Independent checks | 51 | Reopen S3 data. Test alpha conversion, range errors, complete key bytes, integrity and foreign keys. |

For each of check, eval, hash and add, require exit 1 and the stated
code on 57 controls. Require exit 3 and `INCONCLUSIVE` on
`cell-cutoff.lang`. All have empty stdout. The cutoff says nothing
about the false path later in that file. Compare both streams and
status. A missing result or a signal cannot pass.

### Observations to replay

```
build/engram eval test/engram/cells.lang substitution
build/engram eval test/engram/bags.lang visible
build/engram eval test/engram/reindex.lang result
build/engram eval test/engram/contexts.lang contrast
build/engram eval test/engram/two-contexts.lang two
build/engram eval test/engram/scale.lang result
build/engram eval test/engram/full-table.lang visit 61
```

Expect these lines, in order.

```
(2, 1)
((2, 1), (2, 0))
true
((true, 1/3), (false, 0/1))
((true, 1/1), (false, 0/1))
((true, 1/8), ((true, 0/1), (false, 0/1)))
(true, 61/64)
```

Input 62 must give `ARG_RANGE` and exit 2. A bare class, series or
state gives `ENTRY`. The S4 builds agreed on every observation.
Their 16 closed S4 databases matched byte for byte. The files cover
12 positive cases, the renamed fixture, the edited database and
both sides of the transfer. Thirteen unchanged-state checks include
the old S3 replay file. It still returns 7 for `paid`.

### Evidence and identity

Start with [cells.lang](../test/store/cells.lang). Try each of the
following files as its own edit. Check the dependency chain and
require the previous bytes after each refusal.

| File in test/store | Code | Chain |
|---|---|---|
| cell-map.lang | REFUSE_DESCENT | mapped, policy |
| cell-decision.lang | CELL_DECISION | parity, sameBit |
| cell-proof.lang | PATH_END | validVote, mapped, Bits, parity, tag |
| cell-budget.lang | PATH_END | law, selected, arrived, weighted, budget |
| cell-resource.lang | BOUND_SERIES | weighted, budget |

The valid edit in `cell-valid.lang` checked 14 definitions and reused
seven. Twelve were affected. The store grew from 18 to 32 objects.
Renaming `parity` to `seenParity` retained the new key of `selected`.
The history has 36 rows after the rename.

Rebuild the [version 1 frames](STORE.md) in SQLite from canonical
fields and all ordered slots. Check the entire 64-byte key per object.
Six separate OpenSSL checks agree on the four S3 vectors and two map
frames. One map frame uses the wrong generator policy. Its digest
matches but its descent fails. Lookup and import must refuse it.
Also change a body, add noncanonical spacing, remove a proof reference
or replace a slot without updating the key. Each import must fail
without changing the destination. A valid import still gives
`(true, (true, 1/3))` and `copiedMass` still gives `1/3` after the
source path disappears.

### Host checks

`make check` passed the host gate, 813 differential cases with zero
mismatches, review regressions and domain regressions. The separate
kit arithmetic probe still gives `trap` with exit 0 in both modes.
Only the evaluator reports `EVAL_OVERFLOW` on stderr. Each safe
neighbor gives 18446744073709551615. No live model was used.

## S3, 2026-12-18

Use [PIN](../PIN) and the [store replay](STORE.md#replay). The
[guest files](../test/store) contain the terms and obligations. Run
each update as a fresh process. Check status, both streams and the
committed state. A byte comparison uses the closed SQLite file.
A file digest used for this comparison has no role in guest identity.

### Guest and store

Before storage, the S2 driver returned usage errors for the new
commands. The positive base file already checked. The hidden false
path and overflowing body already failed file checking. A usage error
did not discharge either control.

`make build check-engram` passed 14 positive checks, eight whole-file
hash runs and the strict C syntax check. The target runs no negative
cases. The full S2 run below passed all 284 checks on TinyCC and on
Clang with address and undefined behavior sanitizers. Their byte
streams agreed. No sanitizer diagnostic appeared.

Each build also passed 677 store checks. The count includes state
comparisons, setup checks and explicit error outcomes.

| Group | Checks | Evidence |
|---|---:|---|
| S2 manifest | 254 | Add and reopen 14 good files. Try hash and add on 112 refusals and one inconclusive file. |
| Database evaluation | 39 | Match 27 exact values and 12 invalid requests. |
| Transactions | 98 | Check query rows, reuse, relinking, invalidation and rollback. |
| Identity and cubical evidence | 39 | Check alpha conversion, capture, repeated slots, type changes and import of a path. |
| Fan-out and indexing | 53 | Check rename, type assumptions, old names and dependent bounds. |
| Imports | 88 | Verify sharing, missing or corrupt objects, cycles, conflicts, failed updates and source removal. |
| Stale data | 27 | Refuse inconsistent content, binding history and live links. |
| Aggregate limit | 11 | Each 176-definition file fits. Combining them exceeds the token budget. |
| Interrupted import | 18 | Check prior bytes, reopened state and successful retry. |
| Store replay | 36 | Check hashes, query rows, revisions and observations from the guide. |
| Changed operands | 10 | Point to the failing second input and preserve both original values. |
| Twin bindings | 4 | Edit one of two names that share a stored object. The other name keeps its value. |

A deliberate timeout interrupted an import on a blocking input.
The timeout itself gives no judgment. The prior state survived.
The suite made 42 unchanged-state comparisons per build. The final
edit, import and two replay databases matched byte for byte across
builds. Integrity and foreign key checks passed on the valid files.

### Controls to replay

Use [the version 1 vectors](STORE.md#definition-identity-version-1).
OpenSSL independently matched all three and a fourth preimage for
type `Nat` with body `false`. The fourth key was correct. Import
refused the body with `TYPE_MISMATCH`. Other controls changed the
schema, removed a transitive object, changed a slot or key, added
a cycle or supplied a noncanonical numeral. Check the original
destination after each failure. Compare objects, refs, bindings,
links and history. A copy already in the destination must never
excuse a bad source.

Start each row with a fresh database. Add the named files in order
from `test/store/`. Append `.lang` to each name.

| Accepted prefix | Next file | Required result |
|---|---|---|
| `base` | `unsafe` | `ARITH_ADD`. No early binding. |
| `base` | `broken-body` | `TYPE_MISMATCH` with the same declared type. |
| `base` | `wrong` | `TYPE_MISMATCH` at `amount`. |
| `base` | `bad` | `PATH_END` at `testQuote`, line 8, column 41. |
| `base`, `tight-contract` | `lower` | `PATH_END` at `boundedQuote`. |
| `base`, `tight-proof` | `good` | `PATH_END` at `checkedPair`. |
| `base`, `relink` | `good` | `quote` stays 6. Its dependency now follows `twin`. |
| `indexed` | `shrink` | `INDEX_RANGE` through `last -> Slot -> size`. |
| `indexed` | `same-index` | Same value, new key. Recheck five bodies. |
| `operands` | `wrong-right` | `TYPE_MISMATCH`, line 3, column 31. Follow `due -> fee`. |

In the fan-out check, bind `fan` to 3. Give each caller a distinct
`natAdd fan N` body. With one caller and with 512 callers,
`--stats rename fan basePrice` reported one restored object, one
binding, one event and two row writes. Ordered digests of the caller
bindings, objects, refs and links stayed fixed. The last caller
returned 4 and 515 respectively. Its slot named `basePrice`.

### Separate kit

`make check` passed 10 examples, nine parse refusals, 19 checker
refusals, 32 evaluations, 10 lowerings, 13 Wasm validations and
813 differential cases with no mismatch. Review and domain
regressions passed. The separate kit overflow probe still printed
`trap` with status 0 in both engines. Only its evaluator also
reported `EVAL_OVERFLOW`. The safe neighbor returned the largest
Nat in both. No model was run for S3.

## S2, 2026-12-18

[PIN](../PIN) gives the host tools. [KERNEL](KERNEL.md) states the
judgment and the finite bounds. The S1 results below are historical.

### Guest kernel

`make build check-engram` built the kernel with TinyCC, checked the
14 positive guest files and passed the strict C syntax check. The
full run also used [the manifest](../test/engram/expect.txt) and
compared actual observations. The make target alone runs no refusals.

Before implementation there was no Engram target. The first seven
positive files and 73 controls all missed the required result on
the kit. The kit accepted the unrestricted increment, intermediate
overflow and overflowing product. A kit parse error on a path did
not count as a refusal by the guest.

Further cases first exposed missing finite map enumeration, an
unchecked result size, incorrect reduction after substitution and
incomplete name checks. In particular, treating 2/2 and 1/1 as
different after applying a map had allowed a false empty domain.
The checker now reduces closed fractions again and requires evidence
of separation before eliminating an empty path domain. Duplicate
binders also fail in constant families and universe lines.

| Final run | Count | Required observation |
|---|---:|---|
| Positive check | 14 | Exit 0, exactly `ok` and a newline, empty stderr |
| Refusal by check | 112 | Exit 1 and the manifest code |
| Refusal by eval of sentinel | 112 | Same source refusal before evaluation |
| Work limit by check and eval | 2 | Exit 3 and `INCONCLUSIVE` |
| Values | 27 | Exit 0, exact value and newline, empty stderr |
| Invalid requests or inputs | 17 | Exit 2 and the expected diagnostic |

All 284 checks passed on TinyCC. A separate Clang build with address
and undefined behavior sanitizers passed the same checks. The full
observations matched byte for byte. No sanitizer diagnostic appeared.

To replay a manifest row, prefix its file with `test/engram/`. Run
`build/engram check FILE`. For each row other than `OK`, also run
`build/engram eval FILE sentinel`. Each such file includes a valid
definition of sentinel. Require empty stdout and the prefix
`engram: CODE:` on stderr for each expected diagnostic. Require the
status in the table. Treat a signal, a timeout or a cap as a test
failure. A trap with exit 0 also fails.

Examples of checked observations follow. Use
`build/engram eval test/engram/FILE NAME [ARGS...]`.

| File | Name and arguments | Expected result |
|---|---|---|
| weights.lang | `projected` | `(true, 1/2)` |
| weights.lang | `legalZero` | `(true, 0/1)` |
| weights.lang | `excluded` | `(false, 0/1)` |
| paths.lang | `switched` | `true` |
| families.lang | `after 1` | `3/4` |
| bounds.lang | `increment 18446744073709551614` | `18446744073709551615` |
| bounds.lang | `increment 18446744073709551615` | `ARG_RANGE`, exit 2 |

The suite also compares the complete 4095-node result, refuses the
next doubled tree and checks that proof bodies cannot hide traps.
It exercises reindexing, wrong endpoints, incompatible faces,
noninvertible maps, truncated evidence and directed order.
No test here proves the whole language sound.

### Independent kit arithmetic probe

The [S1 input](../probe/host.lang) is unchanged. Repeating
[the probe](../probe/CAPABILITY.md#4-nat-and-the-safety-counterexample)
gave `ok` at check. The Wasm build and validation succeeded. For
`increment 18446744073709551615` both the evaluator and the Wasm
harness printed `trap` and exited 0. Only the evaluator reported
`EVAL_OVERFLOW` on stderr. For 18446744073709551614 both printed
18446744073709551615 and exited 0 with empty stderr.

### Separate host gate

`make check` passed with the same counts as S1, including 813
differential cases with zero mismatches. Review and domain
regressions passed. This target runs the original kit checks.
No model server, loader or decoder test ran for S2.

## S1, 2026-12-18

[PIN](../PIN) identifies the tools and seed. The host sources, domain
and kit tests are unchanged. Two different checks matter here.

### Kit gate

`make check` passed with exit 0. It checks C syntax with Clang and
runs the TinyCC-built kit through `test/gate.sh`, `test/review.sh`
and `build/fronttool`.

| Check | Result |
|---|---|
| Examples | 10 checked, 0 failed |
| Refusals | 9 parse and 19 check |
| Evaluations | 32 checked |
| IR and Wasm | 10 lowered, 13 modules valid |
| Differential cases | 813, 0 mismatches |
| Gate failures | 0 |
| Review and domain regressions | Both passed |

This is the kit result. It does not establish safety of the guest
language or test the future decoder.

### Independent probes

[Reproduction steps and observations](../probe/CAPABILITY.md) cover
each of the following. They are separate from `make check`.

- The new guest inputs checked. The evaluator and Wasm agreed on
  scalar observations. Both printed `trap` for the increment at the
  largest Nat and exited 0. This is evidence of a gap for S2.
- The host checked and built generated programs with 100 and 1000
  definitions. Their last entries on 7 returned 107 and 1007.
- TinyCC built the standalone GGUF fixture writer. Clang checked it
  with C99, `-Wall`, `-Wextra` and `-Werror`. The seven variants
  matched all 108928 base tensor bytes.
- The stock GGUF reader listed all eight files. Five model loads
  produced the expected greedy token `b`. Each of the other three
  exited 1 with the specific 13 versus 12 tensor mismatch. This is
  a compatibility failure. A generic error would not count as that
  observation.
- The largest U8 array tested was 64 MiB. No maximum was determined.
  Ollama, the planned sampler and the policy for a stock export
  remain unverified.

The D9 oracle value in [SPEC](../SPEC.md) section 6.3 is a future
test. The one-token loader fixture does not exercise D9.

### Scope and hygiene

The design stays byte-identical to the seed. Its 27564 bytes have
SHA-256 `8b61ef2c93d64c8f85c96dd34c015d2372c1661721bb091f5265715c0c7b4991`.
The digest here is a file integrity check. Definition identity uses
the separate design choice in [PLAN](PLAN.md) section 1.
Check the staged diff with `git diff --cached --check` and inspect
the changed files for non-ASCII text and local paths.
`.gitattributes` turns the whitespace check off for the design file,
which is kept byte for byte. Keep generated models, binaries and
private run logs out of the repository.

## S0, 2026-12-18

The seed gate passed with the same counts. The design consists of
the 421-byte kit header, one newline and 27142 bytes of design text.
The seed contained no Engram compiler tests.
