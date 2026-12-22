---
name: engram-lang
description: Write, check and format finite Engram programs, diagnose failed paths, and inspect exact completion laws for generated GGUF fixtures.
---

# Engram

Start at the repository root. Run `make build` for all tools, or
`make build/guest/langc` for the checker alone. Use the guest for these
examples. The separate `build/langc` checks the Wasm kit language.

Use a self-contained file. Declare each dependency first. A declaration
has the form `def name : type := term`. State expected behavior as a
`Path` below the definitions it names. Check the entire file. Keep a
counterexample while repairing the implementation. Use an outer
`Path (Prod A B)` to test related results with the same inputs.

## 1. Separate permission from mass

Read [weights.lang](test/engram/weights.lang). Its `zeroLaw` distinguishes
a permitted action of mass zero from a forbidden action.

```
build/guest/langc check test/engram/weights.lang
build/guest/langc eval test/engram/weights.lang projected
```

Expect `ok` and `(true, 1/2)`. Keep the permission bit when comparing
two weights.

## 2. Locate a failed claim

```
build/guest/langc check --json test/engram/reject/partial-law.lang
build/guest/langc check --json test/engram/progress.lang
```

The first command should exit 1. Read `diagnostics[0]`. In
[partial-law.lang](test/engram/reject/partial-law.lang), `finalLaw`
asserts that every Boolean equals false. Try true. Expect `PATH_END`
and counts of 4 parsed, 2 typed and 1 discharged. The later claim
has no verdict. In [progress.lang](test/engram/progress.lang), `cases`
proves the Boolean identity for both inputs. Expect exit 0 and
counts of 12, 12 and 5. Exit 2 means a request or I/O error. Exit 3
leaves the check inconclusive.

## 3. Format without capturing a name

```
build/guest/langc fmt test/engram/format.lang
build/guest/langc fmt --check test/engram/format.expected
build/guest/langc eval test/engram/format.expected seen
```

Compare the first output with [the fixed point](test/engram/format.expected).
The local `r0` shadows a global. The path `moved` transports false
to true. Expect a silent check and `((1, 0), (false, true))`.
The printer omits comments. Review the output before adopting it.
Rebuild frozen packages after a source byte change.

## 4. Read an exact completion law

```
build/guest/langc check --json test/engram/d9.lang
build/guest/langc eval test/engram/d9.lang answer
```

In [d9.lang](test/engram/d9.lang), compare `agreement`, `certificate`
and `maskIsDifferent`. The total and the three name probabilities
are `((true, 2/5), (1/4, (3/4, 0/1)))`. A local mask misses the
probabilities of the remaining arguments and the end action.

For inline requests, start `build/guest/langc mcp` over stdio. Use
the [session and error contract](docs/TOOLS.md#local-mcp). Send only
the source. For a generated model, follow the [decoder guide](docs/DECODE.md).
Check the [target contracts](docs/TARGETS.md) before interpreting
a sample. A stock grammar alone cannot certify a program.

Use [local discovery](docs/DISCOVERY.md) for the stdio client and
the synthetic HTTP example. A completed refusal is still a failure
of the program. Never send money, credentials or user models.
