#ifndef ENGRAM_REPORT_H
#define ENGRAM_REPORT_H

#include <stddef.h>
#include <sqlite3.h>

/* Only a top-level source request owns progress. Stored worlds and
   speculative completions do not contribute to these counters. */
typedef struct {
    int parsed, typed, laws;
    int status;
    const char *code, *file, *name;
    unsigned line, column;
    char message[512];
} CheckReport;

extern CheckReport *progress;
char *check_json(const CheckReport *report);
void json_string(sqlite3_str *out, const char *s);
void json_bytes(sqlite3_str *out, const char *s, size_t n);
size_t utf8_width(const unsigned char *s, size_t n);
void inspect_source(CheckReport *report, const char *file,
                    const char *source, size_t n, const char **formatted);
void serve_mcp(void);
int check_http(int argc, char **argv);

#endif
