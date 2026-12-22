# Engram tools for agents

Run `make build` at the project root. Use `build/guest/langc` here.
That name points to the same TinyCC guest as `build/engram`.
Both accept all the old guest commands. For a short command name,
put the absolute `build/guest` directory first on the client's PATH.
The separate `build/langc` is the [Wasm kit](host/README.md).
Its check cannot establish the [Engram judgment](KERNEL.md).

## Canonical source

```
build/guest/langc fmt FILE
build/guest/langc fmt --check FILE
```

Check the whole file before printing. Print one declaration per line
as `def NAME : TYPE := TERM` with a final LF. Use the [definition
grammar](STORE.md#definition-identity-version-1) for fields. Keep each
actual name, including locals and every use of a global. Preserve
binder scope, application grouping, type and body slots, proof terms,
dimensions and execution order. Print naturals in decimal without
leading zeros. Omit comments and redundant parentheses. Never edit
the input. Review comments before adopting this rendering.

A second print gives identical bytes. Rechecking preserves the
declaration sequence and content keys. Two names for equal content
still have distinct links. A [file revision](GGUF.md#h-identity-and-layout)
also covers source bytes and display positions. After a byte change,
rebuild the package and any current proof. Do not substitute a
content key for a revision.

Success is exit 0. With `--check`, exact equality gives no output.
Different bytes give exit 1 and FMT_DIFF. A rejected source also
gives exit 1. An invalid request or I/O error gives exit 2. An
exhausted check or a rendering over 1 MiB gives exit 3. Diagnostics
go to stderr. No partial format is returned on a failed judgment.

## Check report

```
build/guest/langc check --json FILE
```

Expect one UTF-8 JSON object and LF on stdout. There is no normal
stderr output. The text command `check FILE` keeps its own output.
A complete check of `def law : Path Bool true true := refl` gives

```json
{"schema":"engram-check-v1","ok":true,"status":"accepted","counts":{"parsed":1,"typed":1,"laws_discharged":1},"diagnostics":[]}
```

| Exit | status | Meaning |
|---|---|---|
| 0 | accepted | Every definition passed. Only this case has ok true. |
| 1 | refused | Source error or unsupported fragment. |
| 2 | error | Usage or input fault. |
| 3 | inconclusive | The checker did not finish. |

A failure has one diagnostic. Use its stable `code`, definition
`def`, `file`, one-based `line` and byte `col`, `message` and repair
`hint`. Unknown names and paths are null. Positions start at 1,1.
LF advances the line. Tab and CR take one column each. Inline input
has no file. Treat a signal, timeout, missing line, write error or
status mismatch as a failed exchange.

Counts are completed declarations in this invocation.

- Lex the entire input first. A byte or token fault gives zero
  parsed definitions. Increment parsed at the end of each complete
  declaration. A later syntax error retains that prefix.
- Begin checking only after parsing succeeds. Increment typed after
  the signature, body, bounds, evidence and entry checks all finish.
  A type alias counts as a definition. The failing declaration and
  all subsequent ones stay out of typed.
- Count one discharged law per completed definition whose checked
  result is a path, including PathP and paths in the universe.
  Follow aliases and leading function binders. Every result fiber
  must be a path. Count the whole quantified claim once. Neither a
  type definition, a path used as an input, a pair of proofs nor an
  Exec budget contributes a law. Use one outer Path on the product
  for related observations. Names and occurrences of refl do not count.

A cutoff preserves completed counts. It establishes no new proof.
The report never treats an earlier valid prefix as a successful file.

For a single framed source check or a synthetic price quote, see
[local discovery](DISCOVERY.md). That fixture has its own command.
MCP calls never request payment.

## Local MCP

Run `build/guest/langc mcp` as a subprocess. The server speaks
[MCP 2025-11-25](https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle)
over [stdio](https://modelcontextprotocol.io/specification/2025-11-25/basic/transports).
Send one UTF-8 JSON-RPC 2.0 object per LF. Escape newlines in strings.
Use distinct string or integer request IDs. No batches. Read a full
line per request. Notifications have no reply. Close stdin to stop.
There is no network listener, login, file argument or database.

1. Send `initialize` with protocolVersion, capabilities and clientInfo
   (name and version). Check the returned version and tools capability.
2. Send `notifications/initialized` without an ID.
3. Use `ping`, `tools/list` and `tools/call`. The two tools fit one page.
   Each call needs exactly one argument, a string named `source`.
   Supply a complete self-contained program.

```json
{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"example","version":"1"}}}
{"jsonrpc":"2.0","method":"notifications/initialized"}
{"jsonrpc":"2.0","id":2,"method":"tools/list","params":{}}
{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"check","arguments":{"source":"def x : Nat := 2"}}}
{"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"fmt","arguments":{"source":"def x:Nat:=002"}}}
```

Read the single text item in each [tool result](https://modelcontextprotocol.io/specification/2025-11-25/server/tools).
For `check` it holds the check report and LF. For `fmt` it holds
canonical source. For either tool a failed judgment gives isError
true and the check report. Valid calls start with fresh state.
Tool execution never changes a file. A JSON-RPC error means the
request itself failed. Expect -32700 for invalid JSON, -32600 for an
invalid request, -32601 for an unknown method, -32602 for bad
parameters or an unknown tool and -32002 before initialization.

Limit each frame to 8 MiB before LF. Discard an oversized frame through
LF. An incomplete final frame gets no execution. Limit JSON to 4096
values including keys and 32 levels below the root. Reject duplicate keys
and invalid Unicode. Frame size, JSON value, depth and syntax errors give
-32700. A duplicate key or non-structured `params` value gives -32600.
Limit decoded `source` to 1 MiB. An oversized `source` returns a tool
result with `isError` true and an `engram-check-v1` report with code
`IO_SIZE`. A `fmt` rendering over 1 MiB returns `isError` true with
`INCONCLUSIVE`. There is no implicit retry.

For a wire example see [the input](../test/engram/mcp.in) and
[the replies](../test/engram/mcp.expected). The input includes
malformed requests. Only complete responses appear in the output.
