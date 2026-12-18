# Validation

Date: 2026-12-18. TinyCC: tcc version 0.9.28rc 2026-09-04 mob@0fb54300
(AArch64 Darwin). Host executable: `build/langc` from the tcc-wasm kit of
lang-template.

`make check` passes at slice S0 with exit 0. It builds `build/langc` and
`build/fronttool` with TinyCC, runs the clang syntax check, and runs
`test/gate.sh`, `test/review.sh` and `build/fronttool`.

The gate reported: 10 examples checked with 0 failed, 9 parse refusals, 19
check refusals, 32 evals, 10 examples lowered to IR, 13 valid Wasm modules,
813 differential cases with 0 mismatches, and 0 gate failures. The review
regressions and the domain regressions passed.

The S0 slice adds no code. It adds the design, the plan and the status
files. The S0 checks are:

- `design/DESIGN.md` is the kit header (421 bytes), one newline and the
  design text (27142 bytes). Its size is 27564 bytes.
- No tracked file contains a local home path.
- The files that S0 wrote, other than the design, are ASCII.
- `git diff --cached --check` reports nothing. `.gitattributes` turns the
  whitespace check off for the design, which is kept byte for byte.

No engram-lang test exists yet.
