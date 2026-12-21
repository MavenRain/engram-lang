# Native and sidecar GGUF

The S8 writer freezes one checked request. The reader can run without
the original source, database, memory files or authoring directory.
It needs a trusted receipt. The native member contains the model.
The sidecar needs an unchanged base file as well. Both use the same
[whole-word law](DECODE.md) and the same C sampler.

## Commands

Use the generated F32 base in the [README](../README.md#commands).
Build the guest with `make build/engram`. Build the adapter with
`make build/engram-sampler` and the llama and ggml development files
from [PIN](../PIN). Both builds include the reference decoder.
The adapter uses llama.h. The guest and the kit remain separate.

```
build/engram gguf native write BASE FILE ID NEW NAME HISTORY B K N/D [MORE...]
build/engram gguf native verify BASE FILE ID PACK NAME HISTORY B K N/D [MORE...]
build/engram gguf sidecar write BASE FILE ID NEW NAME HISTORY B K N/D [MORE...]
build/engram gguf sidecar verify BASE FILE ID PACK NAME HISTORY B K N/D [MORE...]
build/engram-sampler check BASE [DIGEST]
build/engram-sampler native PACK RECEIPT OP [ARGS...]
build/engram-sampler sidecar BASE PACK RECEIPT OP [ARGS...]
```

Use `--db DB` before `gguf` and omit FILE for a store. See the
[decoder commands](DECODE.md#commands) for ID, NAME, HISTORY, B, K,
N/D and MORE. The primary project always has an index and memory.
Use `none` for a law with no selected bag. Otherwise use the primary
bag and up to three extra S6 inputs. Each input must verify even at
K = 0. Keep the supplied order and duplicates in the portable inputs.
The union counts each project and occurrence only once. Conflicting
revisions fail. Selection happens after checking eligibility over
the union. Preserve every tie. There is no approximate search.

- `write` needs a new file name. It prints the receipt and a newline.
  `verify` checks an existing member against all the authoring inputs.
  It prints `ok`. Both perform the independent reopen below.
- `check` loads just the checked base through the library. Give the
  optional SHA3-512 DIGEST to pin the private stream to known bytes.
- OP `step` prints the S7 report. `audit` rebuilds each prompt without
  prefix sharing. Both check the bounded word oracle.
- `sample BITS` and `replay BITS` print the report and, on a positive
  law, one complete trace. Replay uses the unshared oracle. Use
  `-` for an empty tape. Otherwise give up to 4096 binary digits.
  Only `sample` accepts `random`.
- `rows`, `list`, `facts BINDING`, `value BINDING` and
  `eval BINDING [ARGS...]` observe the original checked world.
  The sampled body never updates the authoring store.

For example, give `chosen` one further token and two neighbors.

```
build/engram gguf native write build/base.gguf test/gguf/hole.lang aa build/one.gguf chosen txt: 1 2 3/1
build/engram gguf sidecar write build/base.gguf test/gguf/hole.lang aa build/extra.gguf chosen txt: 1 2 3/1
build/engram-sampler native build/one.gguf NATIVE_RECEIPT sample 1
build/engram-sampler sidecar build/base.gguf build/extra.gguf SIDECAR_RECEIPT replay 1
```

Replace each receipt with its own writer output. The two members
differ. The two traces agree. ID 260 emits byte 61 in hex. End follows
with probability one. The word has probability 4018398/4025731.
ID 100 gives the same byte. The text has probability one.

## Trust and publication

A receipt is SHA3-512 of every member byte. Supply 128 lowercase hex
digits from a trusted build record. A digest from an untrusted sender
does not authenticate a request. Use `verify` with the expected base,
project, source or database snapshot and decoder inputs to establish
the current binding. Direct use checks the pinned snapshot. It cannot
detect a later edit to an absent store. The receipt commits to the
checked store history digest. A portable snapshot rechecks its live
objects, pins, links, types and obligations. It contains no transaction
log from which to prove the history independently.

Trust the authoring inputs, compiler and consumer builds, pinned
arithmetic environment, library, hash binding and local filesystem
assumptions in [GGUF](GGUF.md). Keep inputs stable during a command.
A file snapshot includes the source bytes. Store snapshots include
checked declarations and names. Treat the package accordingly.

The writer validates the model and tokenizer, checks the world and
computes the exact decoder fields. It writes a private file, flushes
it and closes it. It releases the compilation arena and reopens the
private file with the expected receipt. Only after a full replay can
a hard link publish it at an unused name. Existing files, including
the base, cannot be replaced. Ordinary failures clean up the private
name. A kill or power loss may leave a private file. A failure after
the link can leave the complete file published. Check both streams
and exit status. A missing receipt is no evidence of success.

## Wire format

Use little-endian GGUF v3. Keep the [index](GGUF.md), [memory](MEMORY.md)
and [decoder](DECODE.md#wire-format) fields in that order. There are
11, 19 and 28 fields respectively. Follow them by these nine fields
under `engram.target.` in order.

| Suffix | Type | Exact contents |
|---|---|---|
| `schema` | U32 | 1 |
| `kind` | String | `native` or `sidecar` |
| `compiler` | String | `engram.finite.s8.portable.1` |
| `choice` | String | `cdf-v1,end-first,ascending-ids,fair-bits,limit=4096` |
| `world` | Array U8 | Primary snapshot |
| `bag.1`, `bag.2`, `bag.3` | Array U8 each | Secondary snapshots or empty arrays |
| `request` | Array U8 | SHA3-512 of the 28 complete decoder fields in wire order |

Each inner byte string has a U32 byte count followed by its bytes.
A snapshot starts with a U32 kind. For 0 use the exact file as a byte
string. For 1 use the 64 bytes of the verified store source digest.
The primary uses the index object and symbol tables. A secondary
store follows its digest with two byte strings for those tables.
A secondary record starts with the project ID as a byte string, then
the snapshot. End that record with four byte strings for the tensor
name or `none`, the goals, the rows and the scan. Use consecutive
slots without gaps. The primary record needs no extra strings.

Native starts with the unchanged base metadata. It keeps all twelve
model descriptors and their data in the original order. The sidecar
has exactly the 67 extension fields and zero model tensors. It binds
the entire original base via `engram.index.base`. It uses alignment 32.
Native inherits the base alignment. In each case append the I32
tensors in slot order. Use `engram.memory.keys` for the primary and
suffixes `.1`, `.2` and `.3` for the other slots. Each shape is
(32, present). Omit every empty table. Use the next aligned offset
after each tensor. Require zero padding through the final aligned
end and exact EOF. Never strip the keys from a published member.

## Reopen and load

1. Bound and parse the file. Check names, tags, counts, ranks, shape,
   order, alignment, ranges, disjoint extents and padding. Check the
   receipt. For a sidecar also parse the supplied base.
2. For native reconstruct the base. Restore the original counts and
   copy only the original metadata and descriptor spans. Recompute
   zero padding at the original alignment. Copy all data through the
   aligned end of tensor twelve. Each offset is relative to the data
   start. The base parser checks the result again. Both the reopened
   writer and `verify` compare every reconstructed byte to the base.
   At direct use the trusted digest binds that same byte string.
3. Check base and tokenizer identities. Run the project C forward
   evaluator, including for fixtures. Rebuild each world. Resolve and
   check every dependency and live slot. Reproduce program, revision,
   scopes and memory. Read the actual key data and compare every
   coordinate, norm, observation, label and occurrence. Restore the
   primary last so that membership sees its checked callers.
4. Read the owner, actual history IDs, budget, selection, k and prior.
   Check the request digest even if two settings give the same law.
   Check the complete member by canonical encoding. Independently
   recompute and compare the entire S7 decoder span. This includes
   the goal and context, compiler, policies, committed predictor
   inputs and outputs, and every answer. Reject old layouts, missing
   members, stale inputs and unexpected bytes before returning a law.
5. The adapter writes the checked base bytes to a private temporary
   stream. It checks every byte, the digest and EOF. It rewinds the
   file for `llama_model_load_from_file_ptr`. Use the CPU, zero GPU
   layers and tensor checks. Require the fixture dimensions, parameter
   count, byte size and vocabulary. Compare token texts, scores, kinds,
   end behavior and each text ID's single decoded byte through the API.
   Free the model and close the stream. No named base copy is needed.

The pinned stock loader rejects the combined tensor directory.
The adapter uses llama.cpp for model loading and sampler dispatch.
The authoritative forecast is the project's [C evaluator](MEMORY.md).
Keep its exact observation point and token IDs. No library float
logit substitutes for the committed forecast.

## Exact choices and replay

Keep the three [D7 cases](DECODE.md#the-finite-word-sum). On
`no legal completion` or `legal but unsupported` return that report
without a draw. For `certified` retain every legal action in Live,
even at zero. Require sum q = 1 and Z*q = m on Live. The incoming
derivative keeps the prefix factor rho. Conditioning at a forced
prefix uses its fresh residual, even when rho is zero.

At each positive vertex lay out half-open intervals of widths q.
Put end first and then text IDs in increasing order. A zero-width
interval wins no draw. Compare the same fresh binary fraction against
successive cumulative endpoints. Produce binary digits of each
rational by long division. A terminating boundary goes right on
equality. The last endpoint 1 always covers the remaining draws.
Use only the longest prefix inspected at that vertex. The next
vertex starts at the next unused bit.

Under independent fair bits, each deciding prefix of length n has
probability 2 to the power -n. The disjoint deciding prefixes cover
each interval up to a null set. The unused tail is independent.
Thus each branch has probability q. Multiplication along the path,
including explicit end, gives the normalized word weight. Sum only
then across words with the same rendered bytes. The runtime reads
at most 4096 bits. Exhaustion before a decision is inconclusive.
A supplied tape is deterministic. No exact distribution claim is
made for a finite random source or for trials filtered by success.

The terminal `llama_sampler_i` receives a permutation of all 264 IDs.
It returns a candidate index and accepts the corresponding ID.
Check the pending action, budget and progress. Clone and reset the
sampler. Reverse the candidate order and require the same trace.
Check each probability and the complete product. Check admission
again on the entire body, including the forced prefix and all uses.
Only then print the consumed bits, actions, final IDs, body in hex,
emitted word weight and rendered group weight. The weights and
groups refer to the suffix after the supplied history.

## Bounds and scope

Use the [kernel](KERNEL.md), [GGUF](GGUF.md), [memory](MEMORY.md)
and [decoder](DECODE.md#limits-and-failure) limits. Each member is at
most 16 MiB. Each inner table is at most 8 MiB. Allow at most four
input bags, 256 positions including BOS, two remaining text actions,
68383 vertices and one final end. Use exact checked rational limbs.
Any resource cutoff during membership aborts the entire query.
A refusal, signal, timeout or missing output gives no D7 answer.

See [validation](VALIDATION.md) for the measured CPU fixture.
The [Ollama bundle](BUNDLES.md) embeds the native member unchanged.
Use a directory receipt for that role. A bare native receipt still
works with the native command on that member. The separate stock
export omits the memory, the exact law and every key tensor.
Use [execution proofs](PROOFS.md) for an independent statement,
the complete report and the arithmetic proof. Listed fixtures
include the C pass. Other model results remain conditional on
committed observations bound to the base.
