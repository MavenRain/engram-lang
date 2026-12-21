#include "report.h"
#ifndef ENGRAM_SAMPLER
#include "kernel.h"
#include "rpc_json.h"
#include <stdio.h>

#define FRAME_LIMIT (8u * 1024u * 1024u)
#define INPUT_SCHEMA \
    "\"inputSchema\":{\"type\":\"object\",\"properties\":{\"source\":{\"type\":\"string\"}}," \
    "\"required\":[\"source\"],\"additionalProperties\":false}"

static const char welcome[] =
    "{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{\"tools\":{\"listChanged\":false}},"
    "\"serverInfo\":{\"name\":\"engram\",\"version\":\"1\"}}";
static const char tools[] =
    "{\"tools\":[{\"name\":\"check\",\"description\":"
    "\"Check one complete Engram source and report completed laws.\"," INPUT_SCHEMA "},"
    "{\"name\":\"fmt\",\"description\":"
    "\"Check one complete Engram source and return canonical text.\"," INPUT_SCHEMA "}]}";

typedef enum { NEW_CLIENT, NEGOTIATED, READY } Session;

static sqlite3_str *response(const RpcValue *id)
{
    sqlite3_str *out = sqlite3_str_new(NULL);
    sqlite3_str_appendall(out, "{\"jsonrpc\":\"2.0\",\"id\":");
    if (!id) sqlite3_str_appendall(out, "null");
    else if (id->kind == '"') json_bytes(out, id->data, id->length);
    else sqlite3_str_append(out, id->data, (int)id->length);
    return out;
}

static void send_line(sqlite3_str *out)
{
    char *line;
    sqlite3_str_appendall(out, "}\n");
    line = sqlite3_str_finish(out);
    if (!line) unknown("cannot allocate MCP response");
    fputs(line, stdout);
    sqlite3_free(line);
    if (fflush(stdout) || ferror(stdout))
        problem("IO", "cannot write MCP response");
}

static void rpc_error(const RpcValue *id, int code)
{
    sqlite3_str *out = response(id);
    const char *message;
    switch (code) {
    case -32700: message = "Parse error"; break;
    case -32600: message = "Invalid Request"; break;
    case -32601: message = "Method not found"; break;
    case -32602: message = "Invalid params"; break;
    default: message = "Server not initialized"; break;
    }
    sqlite3_str_appendf(out, ",\"error\":{\"code\":%d,\"message\":\"%s\"}", code, message);
    send_line(out);
}

static void result(const RpcValue *id, const char *object)
{
    sqlite3_str *out = response(id);
    sqlite3_str_appendall(out, ",\"result\":");
    sqlite3_str_appendall(out, object);
    send_line(out);
}

static int has(const RpcValue *v, const char *name, char kind)
{
    const RpcValue *field = rpc_field(v, name);
    return field && field->kind == kind;
}

static int client_info(const RpcValue *params)
{
    const RpcValue *info = rpc_field(params, "clientInfo");
    return has(params, "protocolVersion", '"') && has(params, "capabilities", '{') &&
           has(info, "name", '"') && has(info, "version", '"');
}

static void call(const RpcValue *id, const RpcValue *params)
{
    const RpcValue *name = rpc_field(params, "name");
    const RpcValue *args = rpc_field(params, "arguments");
    const RpcValue *source = rpc_field(args, "source");
    int fmt = rpc_is(name, "fmt");
    CheckReport report;
    const char *formatted = NULL;
    char *line = NULL;
    sqlite3_str *out;
    if ((!fmt && !rpc_is(name, "check")) ||
        !source || source->kind != '"' || args->length != 1) {
        rpc_error(id, -32602);
        return;
    }

    inspect_source(&report, NULL, source->data, source->length, fmt ? &formatted : NULL);
    if (report.status || !fmt) {
        line = check_json(&report);
        if (!line) unknown("cannot allocate tool report");
    }
    out = response(id);
    sqlite3_str_appendall(out, ",\"result\":{\"content\":[{\"type\":\"text\",\"text\":");
    json_string(out, line ? line : formatted);
    sqlite3_free(line);
    sqlite3_str_appendf(out, "}],\"isError\":%s}", report.status ? "true" : "false");
    send_line(out);
}

static void dispatch(Session *phase, const RpcValue *request)
{
    const RpcValue *id = rpc_field(request, "id");
    const RpcValue *method = rpc_field(request, "method");
    const RpcValue *params = rpc_field(request, "params");
    int bad = params && params->kind != '{';
    if (!rpc_is(rpc_field(request, "jsonrpc"), "2.0") ||
        !method || method->kind != '"' || rpc_field(request, "error") ||
        rpc_field(request, "result") || (id && id->kind != '"' && id->kind != 'i') ||
        (params && params->kind != '{' && params->kind != '[')) {
        rpc_error(NULL, -32600);
        return;
    }
    if (!id) {
        if (*phase == NEGOTIATED && !bad && rpc_is(method, "notifications/initialized"))
            *phase = READY;
        return;
    }
    if (rpc_is(method, "ping")) {
        if (bad) rpc_error(id, -32602);
        else result(id, "{}");
    } else if (rpc_is(method, "initialize")) {
        if (*phase != NEW_CLIENT) rpc_error(id, -32600);
        else if (!client_info(params)) rpc_error(id, -32602);
        else {
            result(id, welcome);
            *phase = NEGOTIATED;
        }
    } else if (*phase != READY) {
        rpc_error(id, -32002);
    } else if (rpc_is(method, "tools/list")) {
        if (bad || rpc_field(params, "cursor")) rpc_error(id, -32602);
        else result(id, tools);
    } else if (rpc_is(method, "tools/call")) {
        call(id, params);
    } else {
        rpc_error(id, -32601);
    }
}

void serve_mcp(void)
{
    static char frame[FRAME_LIMIT];
    Session phase = NEW_CLIENT;
    size_t n = 0;
    int c, large = 0;
    while ((c = getchar()) != EOF) {
        if (c == '\n') {
            const RpcValue *request = NULL;
            int code = large ? -32700 : rpc_parse(frame, n, &request);
            if (code) rpc_error(NULL, code);
            else dispatch(&phase, request);
            n = 0;
            large = 0;
        } else if (n < FRAME_LIMIT) {
            frame[n++] = (char)c;
        } else {
            large = 1;
        }
    }
    if (ferror(stdin)) problem("IO", "cannot read MCP frame");
}
#endif
