#ifndef ENGRAM_HTTP_H
#define ENGRAM_HTTP_H

#include "bundle.h"

#define REQUEST_HEAD 4096u
#define REQUEST_BODY 8192u
#define MODEL_NAME 160u
#define PROMPT_NAME 1536u
#define REPLY_BYTES (1024u * 1024u)

typedef struct {
    char model[MODEL_NAME];
    char prompt[PROMPT_NAME];
    int model_overflow;
    int prompt_overflow;
} Generate;

void local_stream(const char *path, FILE **input, FILE **output);
void read_generate(FILE *input, int framed, Generate *request);
size_t format_http_head(char *buf, size_t cap, int status, size_t size);
void write_http(FILE *stream, int status, Slice json);

#endif
