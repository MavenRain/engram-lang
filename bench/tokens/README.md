# Source tokens for three finite tasks

The unit is one library function with its local types, helpers and
imports. The full sample adds four observations in the same language.
There is no I/O in a function. See [inputs.sha256](inputs.sha256)
and [counts.tsv](counts.tsv) for the input, slice and token ID pins.

## Match the behavior first

- Distance returns the absolute gap of two unsigned 64-bit integers.
  For (0,0), (2,7), (7,2) and (MAX,0), expect 0, 5, 5 and MAX.
- Budget takes a limit and an amount spent, both unsigned 64-bit.
  Return whether the spend fits and the remaining amount. Overspend
  is an error value with zero left. For (2,3), (3,3), (9,4) and
  (MAX,0), expect (false,0), (true,0), (true,5) and (true,MAX).
- Vote adds two optional votes of one half. Return permission and
  exact reduced mass. For FF, FT, TF and TT expect (false,0/1),
  (true,1/2), (true,1/2) and (true,1/1). F and T are Booleans.

MAX is 18446744073709551615. All functions are total on those domains.
No other input or error behavior is in scope. There is no division
by a user denominator, text parser or exception path. No sample may
discard the tag. Rust's Mass contains a numerator and denominator.
Python uses Fraction. Engram's E keeps both the permission and Q.

## Measurements

Each cell is implementation / full sample, including the last LF.
The first table uses o200k_base.

| Task | Engram | Python | Rust |
|---|---:|---:|---:|
| Distance | 45 / 129 | 20 / 80 | 23 / 91 |
| Budget | 49 / 148 | 56 / 140 | 52 / 144 |
| Vote | 62 / 148 | 36 / 104 | 75 / 159 |
| Sum | 156 / 425 | 112 / 324 | 150 / 394 |

The same bytes with cl100k_base give

| Task | Engram | Python | Rust |
|---|---:|---:|---:|
| Distance | 45 / 129 | 20 / 80 | 23 / 91 |
| Budget | 49 / 148 | 56 / 140 | 52 / 144 |
| Vote | 62 / 148 | 36 / 104 | 74 / 158 |
| Sum | 156 / 425 | 112 / 324 | 149 / 393 |

These totals add separate encodings. Python is shortest in this
sample as a whole. For the budget case, Python and Rust wrap the two
input roles in distinct `Budget` and `Used` types, while Engram has no
nominal newtype former and takes two interchangeable `Nat` arguments
(naming only the result alias). That input-wrapper difference accounts
for Engram's lower budget implementation count (49 vs 56 Python and 52
Rust). Python `NewType` is also unchecked by `doctest` alone, whereas
Rust rejects swapped inputs at compile time. The Rust and Engram
versions use saturating subtraction. The vote uses a built-in Engram
weight. These choices affect the totals.
Each Engram claim compares one product of four observations.
Rust and Python check the same
values at run time. Only the vote cases exhaust the input space.
Engram also checks bounds for all inputs. Python annotations assume
the stated domain. Compilation, library code, tools, instructions,
chat framing, retries, generated reports and proof search are outside
these counts. Three hand-written examples cannot predict agent cost,
model accuracy, speed or token use for a whole project.

## Reproduce

Use the project root. Start with unused output paths. These commands
need the guest, Python 3.13 and rustc. The recorded versions were
CPython 3.13.2 and rustc 1.96.0-nightly (cf7da0b72). No hosted model
or API key is involved.

```
shasum -a 256 -c bench/tokens/inputs.sha256
build/guest/langc check --json bench/tokens/distance.lang
build/guest/langc check --json bench/tokens/budget.lang
build/guest/langc check --json bench/tokens/vote.lang
python3.13 -I -B -m doctest -v bench/tokens/distance.doctest bench/tokens/budget.doctest bench/tokens/vote.doctest
rustc --edition=2021 -D warnings --test bench/tokens/distance.rs -o build/distance
build/distance --exact examples
rustc --edition=2021 -D warnings --test bench/tokens/budget.rs -o build/budget
build/budget --exact examples
rustc --edition=2021 -D warnings --test bench/tokens/vote.rs -o build/vote
build/vote --exact examples
```

Require exit 0, one discharged path per Engram file, every Python
example passed and one Rust test passed per binary. Use an isolated
environment with [the pinned versions](requirements.txt). The counter is
[ttok 1.0](https://pypi.org/project/ttok/1.0/) with
[tiktoken 0.12.0](https://pypi.org/project/tiktoken/0.12.0/).
Cache the two public rank files. Check their SHA-256 against
[the encoding definitions](https://github.com/openai/tiktoken/blob/0.12.0/tiktoken_ext/openai_public.py).

| ttok model | Encoding | Rank file SHA-256 |
|---|---|---|
| gpt-4o | o200k_base | `446a9538cb6c348e3516120d7c08b09f57c36495e2acfffe59a5bf8b0cfb1a2d` |
| gpt-3.5-turbo | cl100k_base | `223921b76ee99bde995b7ff738513eef100fb51d18c93597a113bcffe865b2a7` |

Encode each file on its own. For example, these give 129 and 129.

```
ttok -m gpt-4o -i bench/tokens/distance.lang
ttok -m gpt-3.5-turbo -i bench/tokens/distance.lang
```

Use ASCII and LF. Keep whitespace, type annotations and imports.
Use the source as written, before any formatting.

1. For the full Python sample strip exactly the four leading bytes
   `>>> ` or `... ` at each prompt. Keep the blank line. For the raw
   Python control keep the prompts. Both encodings then give 86, 149
   and 111 for distance, budget and vote. Other full samples are
   identical to the checked files.
2. For the implementation alone take the full sample through the
   LF immediately before the blank line that precedes `def examples`,
   the first `assert ` or `#[test]`. This is the core row.
3. Supply those bytes on stdin to the same counter without `-i`.
   Match the byte count, SHA-256 and token count in counts.tsv.
   Repeat with `--encode` and match the ID digest. Hash decimal
   IDs separated by single spaces and ending in one LF. Decoding
   those IDs with `--decode` adds one CLI newline. Remove just that
   added LF and compare the entire sample.
