#ifndef ENGRAM_BUNDLE_H
#define ENGRAM_BUNDLE_H

#include "target.h"

typedef enum { OLLAMA_BUNDLE, STOCK_EXPORT } BundleKind;

#define PROXY_PROTOCOL "engram.ollama.http.generate.1"
#define STOCK_LAW "stock-upper-bound"
#define GRAMMAR_LIMIT 65536u
#define DIRECTORY_MEMBERS 5u

/* The role fixes the complete set of names and their order on the wire. */
typedef struct {
    BundleKind kind;
    Slice member[DIRECTORY_MEMBERS];
} Directory;

typedef struct {
    const GGUF *base;
    Index *index;
    Predictor *predict;
    const char *project;
    Goal *goal;
    Tokens history;
    unsigned budget;
    Slice grammar, prompt, pattern;
} Stock;

Hash directory_hash(const Directory *dir);
const char *private_directory(const char *path, const Directory *dir);
Directory checked_directory(const char *path, BundleKind kind, Hash receipt);
void publish_directory(const char *path);
void bundle_command(const char *db, BundleKind kind, int argc, char **argv);
Target *open_ollama(const GGUF *base, const Directory *dir, int unshared);
Directory compile_ollama(const GGUF *base, const char *db, const char *proxy,
                         int argc, char **argv);
Directory compile_stock(const GGUF *base, const char *db, char **argv);
Stock *open_stock(const GGUF *base, const Directory *dir);
void stock_language(Stock *s);
void stock_accept(const Stock *s, const char *suffix);

#endif
