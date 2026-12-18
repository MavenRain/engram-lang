# Validation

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
