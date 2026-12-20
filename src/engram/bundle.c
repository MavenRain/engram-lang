#define _DARWIN_C_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include "bundle.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* This tag checks the format. The author supplies a trusted build.
   The directory receipt binds that exact executable on every replay. */
static void proxy_protocol(Slice program)
{
    static const char tag[] = PROXY_PROTOCOL;
    const unsigned char *p = program.data;
    size_t n = program.size;
    static const char end[] = ".runtime";
    size_t width = sizeof tag - 1 + sizeof end;
    while (n >= width) {
        const unsigned char *next = memchr(p, tag[0], n - width + 1);
        if (!next) break;
        if (!memcmp(next, tag, sizeof tag - 1) &&
            !memcmp(next + sizeof tag - 1, end, sizeof end)) return;
        n -= (size_t)(next - p) + 1;
        p = next + 1;
    }
    problem("BUNDLE_PROXY", "expected the Engram proxy executable");
}

static Slice modelfile(Hash digest)
{
    char *text = allocate(1025, 1);
    int n = snprintf(text, 1025,
        "# Exact decoding requires the bundled engram-proxy.\n"
        "# Native SHA3-512 %s\n"
        "FROM ./model.gguf\n"
        "TEMPLATE \"\"\"{{ .Prompt }}\"\"\"\n"
        "PARAMETER num_ctx 256\n", show_hash(digest));
    if (n <= 0 || n > 1024) unknown("invalid Modelfile length");
    return (Slice){(const unsigned char *)text, (size_t)n};
}

static Directory compile_ollama(const GGUF *base, const char *db, const char *proxy,
                                int argc, char **argv)
{
    Directory dir = {0};
    struct stat st;
    const char *saved = file_name;
    int fd;
    file_name = proxy;
    def_name = NULL;
    location = NULL;
    fd = open(proxy, O_RDONLY | O_NONBLOCK | O_NOFOLLOW);
    if (fd < 0 || fstat(fd, &st) || !S_ISREG(st.st_mode) ||
        !(st.st_mode & S_IXUSR) || (st.st_mode & (S_ISUID | S_ISGID))) {
        if (fd >= 0) (void)close(fd);
        problem("BUNDLE_PROXY", "expected an executable regular file");
    }
    dir.kind = OLLAMA_BUNDLE;
    dir.member[2] = read_fd_limited(fd, GG_FILE_LIMIT);
    proxy_protocol(dir.member[2]);
    file_name = saved;
    dir.member[0] = compile_target(base, db, WITH_NATIVE, argc, argv);
    dir.member[1] = modelfile(digest_bytes(dir.member[0]));
    return dir;
}

Target *open_ollama(const GGUF *base, const Directory *dir, int unshared)
{
    Hash receipt = digest_bytes(dir->member[0]);
    proxy_protocol(dir->member[2]);
    if (!same_bytes(modelfile(receipt), dir->member[1]))
        problem("BUNDLE_MODELFILE", "expected the generated Modelfile");
    return replay_target(parse_gguf(dir->member[0], WITH_NATIVE), WITH_NATIVE,
                         base, receipt, unshared);
}

void bundle_command(const char *db, BundleKind kind, int argc, char **argv)
{
    int at = db ? 3 : 4;
    int writing = argc && is(argv[0], "write");
    const char *path, *check, *proxy = NULL;
    GGUF *base;
    size_t mark;
    Directory dir;
    Hash receipt;
    if (!writing && (!argc || !is(argv[0], "verify")))
        problem("USAGE", "expected write or verify");
    if (kind == OLLAMA_BUNDLE) {
        if (argc < at + 7)
            problem("USAGE", "expected PROXY BASE [FILE] PROJECT DIR NAME HISTORY B K N/D [MORE]");
        proxy = argv[1];
        /* The shared native compiler uses argv[1] onwards. */
        --argc;
        ++argv;
    } else if (argc != at + 4) {
        problem("USAGE", "expected BASE [FILE] PROJECT DIR NAME HISTORY B");
    }
    path = argv[at];
    prepare_fills();
    base = read_gguf(argv[1], BASE_ONLY);
    mark = arena_mark();
    if (kind == OLLAMA_BUNDLE)
        dir = compile_ollama(base, db, proxy, argc, argv);
    else
        dir = compile_stock(base, db, argv);
    receipt = directory_hash(&dir);
    check = writing ? private_directory(path, &dir) : path;
    /* Keep only the expected base and the receipt. Rebuild the world
       and check every member from the bytes we are about to publish. */
    release_since(mark);
    dir = checked_directory(check, kind, receipt);
    if (kind == OLLAMA_BUNDLE) (void)open_ollama(base, &dir, 0);
    else (void)open_stock(base, &dir);
    if (writing) {
        const char *hex = show_hash(receipt);
        publish_directory(path);
        puts(hex);
    } else puts("ok");
}
