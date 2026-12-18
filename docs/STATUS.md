# engram-lang status

engram-lang is at slice S0, the seed. The build implements the sample
language of the tcc-wasm host kit only. It does not implement any part of
engram-lang.

## Implemented

- The tcc-wasm host kit from lang-template, with its sample language and
  its gate (`make check`).
- The design text in `design/DESIGN.md`.
- The plan in `docs/PLAN.md`: requirements, default readings, slices and
  the questions for S1.

## Remaining

- All of engram-lang: slices S1 to S12 in `docs/PLAN.md` section 10.
- `SPEC.md` and `probe/CAPABILITY.md` are templates. S1 fills them.

## Known gaps

- No GGUF file is read or written.
- The kit sample is not measured against the safety requirement of
  engram-lang.
- No execution proof exists.
- No MCP server, endpoint, registry entry, price or payment exists.
