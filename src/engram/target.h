#ifndef ENGRAM_TARGET_H
#define ENGRAM_TARGET_H

#include "decode.h"

/* A member is usable only with an independent receipt. The sidecar
   additionally requires every byte of the pinned base. */
typedef struct {
    PackageKind kind;
    const GGUF *base;
    Index *index;
    Memory *memory;
    Predictor *predict;
    Decode request;
    Oracle *result;
} Target;

Slice encode_target(const Target *t, Slice decode);
GGUF *base_view(const GGUF *pack, size_t extra);
Slice compile_target(const GGUF *base, const char *db, PackageKind kind,
                     int argc, char **argv);
Target *replay_target(const GGUF *pack, PackageKind kind, const GGUF *base,
                      Hash receipt, int unshared);
void replay_inputs(Target *t, const GGUF *pack);
void target_command(const char *db, PackageKind kind, int argc, char **argv);
Target *open_target(PackageKind kind, const GGUF *base, const char *path,
                    Hash receipt, int unshared);

#endif
