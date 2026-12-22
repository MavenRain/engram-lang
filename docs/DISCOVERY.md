# Local discovery and check fixture

Use [the project manifest](../discovery.json) to find the guest,
[the skill](../SKILL.md), [llms.txt](../llms.txt) and the
[OpenAPI description](../openapi.json). Resolve paths in the project manifest from the
repository root. A source check needs no model. Run `make build`
or `make build/guest/langc`. The kit has its own compiler.

## Choose a client

| Need | Local command |
| --- | --- |
| Check a file and get a repair hint | `build/guest/langc check --json FILE` |
| Check or format inline source from an agent | `build/guest/langc mcp` |
| Test a proposed price and a framed response | `build/guest/langc check-http` |
| Count synthetic outcomes without storing source | `build/guest/langc check-http --measure` |

The [MCP configuration](../examples/discovery/mcp.json) starts a
local process. Use a client that accepts this configuration and runs
from the repository root. Otherwise set the command to the absolute
path of the built guest in your private configuration. Keep the
argument `mcp`. Check the [handshake and tools](TOOLS.md#local-mcp)
before sending an example. The tools are `check` and `fmt`. Both
remain free. An MCP call never triggers the HTTP fixture.

There is no registry entry or public endpoint. The configuration
does not install software. A [registry submission](https://modelcontextprotocol.io/registry/quickstart)
would need an approved identity and a real distribution or remote
service. The project manifest is local metadata.

## One request

Use a fresh directory for the temporary request. Run these commands
from the repository root with a new file name for REQUEST. The first
writes one complete synthetic request. The second quotes the price.
The third simulates a payment and runs the ordinary guest checker.

```
build/guest/langc check-http --example > REQUEST
build/guest/langc check-http < REQUEST
build/guest/langc check-http --simulate-payment < REQUEST
```

The request has 149 bytes. Its [JSON body](../test/engram/http/accepted.json)
ends in LF and has 53 bytes. The complete quote has 311 bytes. Its
HTTP status is 402. The body is

```json
{"error":"payment_required","mode":"synthetic","payable":false,"price":{"currency":"USD","amount":"0.01","unit":"completed_check"}}
```

Only the process option selects simulation. It accepts no money and
never verifies a payment. A request cannot select the option. The
price is a proposal in USD. This is a local HTTP fixture. It has no
listener, account, payment destination, facilitator or settlement
protocol. There is no [x402](https://docs.x402.org/core-concepts/http-402)
challenge to sign. Do not send credentials, private code or models.

The simulated response has 296 bytes. Its status is 200. The body is

```json
{"schema":"engram-check-v1","ok":true,"status":"accepted","counts":{"parsed":1,"typed":1,"laws_discharged":1},"diagnostics":[]}
```

Read the body even on HTTP 200. Only `accepted` gives a successful
source judgment. The [refusal](../test/engram/http/refused.json)
also returns 200. It reports PATH_END and one earlier discharged
law. The [cutoff](../test/engram/http/cutoff.json) returns 503 and
INCONCLUSIVE. It gives no judgment. Both examples have four parsed
declarations and two typed ones.

## Wire contract

The process reads exactly one HTTP/1.1 frame from stdin. Close the
input after its last byte. It writes one complete response to stdout.
The reserved `engram.invalid` address in the [OpenAPI 3.1.1](https://spec.openapis.org/oas/v3.1.1.html)
file prevents the example from naming an actual deployment. Use the
local framing below. Do not connect to a host.

- Begin with `POST /v1/check HTTP/1.1`. Use CRLF line endings and a
  final empty line. The 4096-byte header limit includes that line.
- Require Host `localhost`, Content-Type `application/json` and
  Content-Length in bytes. Use positive decimal without leading
  zeros. The only optional fields are Connection `close` and
  Accept `application/json`. Names and literal values ignore ASCII
  case. Spaces and tabs may surround each value. Reject repeats,
  unknown fields, transfer codings and extra frames.
- Use UTF-8 JSON with exactly one string property named `source`.
  No file references or options are accepted. Check decoded keys
  for duplicates. Limit the body to 8388608 bytes and the decoded
  string to 1048576 bytes. JSON whitespace outside strings is valid.
  A newline inside a string needs an escape.
- Validate the frame and object before quoting. A malformed length
  gives 400. A well-formed length above the cap gives 413 even if
  the advertised bytes are missing. Check exact EOF for every
  in-range body. A valid source string may still fail the guest.
- The simulated process checks the whole program with a fresh world.
  It does no evaluation, file lookup, store transaction or model
  operation on behalf of the request. The [report](TOOLS.md) sets
  `file` to null for inline input. Diagnostics may quote input text.
  Treat the entire response as private.

Responses use application/json with a final LF. Content-Length counts
the body bytes. They set Connection to close, Cache-Control to no-store
and X-Engram-Mode to synthetic. X-Engram-Event gives the label below.
Check the process exit, both streams and the entire frame. Handled
requests leave stderr empty.

| HTTP | Event | Exit | Simulated cents | Body |
| --- | --- | ---: | ---: | --- |
| 402 | quote | 0 | 0 | Proposed price only |
| 200 | accepted | 0 | 1 | Complete accepted report |
| 200 | refused | 0 | 1 | Complete refusal report |
| 503 | inconclusive | 3 | 0 | Report at a resource limit |
| 400 | invalid | 2 | 0 | `{"error":"invalid_request"}` |
| 413 | too-large | 2 | 0 | `{"error":"too_large"}` |

An invocation or transport error can produce only a diagnostic.
Discard incomplete output. A signal, timeout or broken write gives
no result to count. The [guest law](../test/engram/charge.lang)
checks the finite price rule for the four validated request outcomes.
It says nothing about real payments.

## Count synthetic outcomes

After checking a complete response, copy only its event label to the
event stream. The [sample](../test/engram/http/events.txt) contains
one of each label. Use one exact lowercase label per LF-terminated
line. CR, blank lines, unknown labels, partial lines and more than
65536 records fail with MEASURE_INPUT, exit 2 and empty stdout.
Empty input gives an empty window. No database or log is opened.

```
build/guest/langc check-http --measure < test/engram/http/events.txt
```

Compare the [complete result](../test/engram/http/measurement.json).
Six requests include two completed checks worth two simulated cents.
One quote followed by a completed retry counts as two requests and
one completion. Repeated labels count separately. The counter cannot
authenticate, deduplicate or attribute traffic. Record no source,
diagnostic, identifier, address or payment data in this stream.

Actual agent requests and actual payment cents are null. No live
measurement was taken. A future service would need a defined window,
a way to distinguish agent traffic, unique completed transactions,
confirmed settlements and refunds. Compare those to operating costs
and successful checks before proposing a campaign. Synthetic counts
cannot justify a revenue or demand estimate.

## Human sponsorship

[Funding metadata](../funding.json) points to the existing
[human sponsorship link](../README.md#funding). A human must decide
whether to sponsor. No payment follows from reading these files.
The [GitHub template](../examples/discovery/FUNDING.yml.in) is
inactive. Its placeholder represents the existing URL. It is outside
the [GitHub funding configuration](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/displaying-a-sponsor-button-in-your-repository).
The [donation example](../examples/discovery/ai-donate.json) has
no destination. No site, funding change, campaign or publication is
part of the fixture.
