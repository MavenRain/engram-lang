#ifndef ENGRAM_RPC_JSON_H
#define ENGRAM_RPC_JSON_H

#include <stddef.h>

/* A whole frame in preorder. next skips the value and its children.
   Strings point into the decoded frame and may contain NUL. */
typedef struct RpcValue RpcValue;
struct RpcValue {
    char kind;
    const char *data;
    size_t length;
    const RpcValue *next;
};

int rpc_parse(char *frame, size_t n, const RpcValue **result);
int rpc_is(const RpcValue *v, const char *text);
const RpcValue *rpc_field(const RpcValue *v, const char *name);

#endif
