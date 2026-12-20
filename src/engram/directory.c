#define _DARWIN_C_SOURCE 1
#define _GNU_SOURCE 1
#include "bundle.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    const char *name;
    unsigned limit;
    int executable;
} Member;

static const Member ollama[] = {
    {"model.gguf", GG_FILE_LIMIT, 0},
    {"Modelfile", 1024, 0},
    {"engram-proxy", GG_FILE_LIMIT, 1}
};

static const Member stock[] = {
    {"model.gguf", GG_FILE_LIMIT, 0},
    {"suffix.gbnf", GRAMMAR_LIMIT, 0},
    {"prompt.tmpl", CONTEXT, 0},
    {"prompt.txt", CONTEXT, 0},
    {"README.md", 1024, 0}
};

static const Member *members(BundleKind kind, unsigned *count)
{
    if (kind == OLLAMA_BUNDLE) {
        *count = sizeof ollama / sizeof ollama[0];
        return ollama;
    }
    *count = sizeof stock / sizeof stock[0];
    return stock;
}

static void part(Sha3 *h, const void *data, size_t size)
{
    hash_word(h, (uint32_t)size);
    sha3_append(h, data, size);
}

Hash directory_hash(const Directory *dir)
{
    unsigned i, count;
    const Member *list = members(dir->kind, &count);
    const char *role = dir->kind == OLLAMA_BUNDLE ? "engram.ollama.1" : "engram.stock.1";
    Sha3 h = {{0}, 0};
    part(&h, role, strlen(role));
    hash_word(&h, count);
    for (i = 0; i < count; ++i) {
        Slice data = dir->member[i];
        if (!data.size || data.size > list[i].limit)
            problem("BUNDLE_SIZE", "invalid size for '%s'", list[i].name);
        part(&h, list[i].name, strlen(list[i].name));
        part(&h, data.data, data.size);
    }
    return sha3_finish(&h);
}

#define PATH_CAP 4096
static char temporary[PATH_CAP];
static const Member *created;
static unsigned written;

static int join(char *out, const char *path, const char *name)
{
    int n = snprintf(out, PATH_CAP, "%s/%s", path, name);
    return n > 0 && n < PATH_CAP;
}

static void cleanup(void)
{
    char path[PATH_CAP];
    if (!created) return;
    while (written) {
        const char *name = created[--written].name;
        if (join(path, temporary, name)) (void)unlink(path);
    }
    (void)rmdir(temporary);
}

static void write_member(const Member *member, Slice data)
{
    char path[PATH_CAP];
    int fd, failed;
    size_t done = 0;
    if (!join(path, temporary, member->name))
        problem("BUNDLE_IO", "member path too long");
    fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) problem("BUNDLE_IO", "cannot create '%s'", member->name);
    ++written;
    while (done < data.size) {
        ssize_t n = write(fd, data.data + done, data.size - done);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        done += (size_t)n;
    }
    failed = done != data.size || fchmod(fd, member->executable ? 0700 : 0600) ||
        fsync(fd);
    if (close(fd) || failed)
        problem("BUNDLE_IO", "cannot finish '%s'", member->name);
}

const char *private_directory(const char *path, const Directory *dir)
{
    unsigned i, count;
    const Member *list = members(dir->kind, &count);
    int n;
    file_name = path;
    n = snprintf(temporary, sizeof temporary, "%s.engram-XXXXXX", path);
    if (!*path || path[strlen(path)-1] == '/' || n < 0 || n >= PATH_CAP ||
        atexit(cleanup) || !mkdtemp(temporary))
        problem("BUNDLE_IO", "cannot create private directory");
    created = list;
    for (i = 0; i < count; ++i) write_member(list + i, dir->member[i]);
    return temporary;
}

/* No check-then-rename fallback. A concurrent creator must win. */
void publish_directory(const char *path)
{
    int failed;
    file_name = path;
#if defined(__APPLE__)
    failed = renamex_np(temporary, path, RENAME_EXCL);
#elif defined(__linux__) && defined(RENAME_NOREPLACE)
    failed = renameat2(AT_FDCWD, temporary, AT_FDCWD, path, RENAME_NOREPLACE);
#else
    errno = ENOTSUP;
    failed = 1;
#endif
    if (failed) {
        int e = errno;
        problem(e == EEXIST || e == ENOTEMPTY ? "BUNDLE_EXISTS" : "BUNDLE_IO",
                "cannot publish new directory: %s", strerror(e));
    }
    created = NULL;
}

static DIR *open_checked(const char *path, const Member *list, unsigned count)
{
    DIR *folder;
    struct dirent *entry;
    int dfd;
    unsigned i, seen = 0;
    size_t n = strlen(path);
    if (!n || n >= PATH_CAP || (path[n - 1] == '/' && n > 1))
        problem("BUNDLE_IO", "expected a directory");
    dfd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK);
    if (dfd < 0) problem("BUNDLE_IO", "expected a directory");
    folder = fdopendir(dfd);
    if (!folder) {
        (void)close(dfd);
        problem("BUNDLE_IO", "cannot open directory");
    }
    errno = 0;
    while ((entry = readdir(folder)) != NULL) {
        if (is(entry->d_name, ".") || is(entry->d_name, "..")) continue;
        for (i = 0; i < count; ++i)
            if (is(entry->d_name, list[i].name)) break;
        if (i == count || (seen & (1u << i))) {
            (void)closedir(folder);
            problem("BUNDLE_MEMBER", "unexpected directory entry");
        }
        seen |= 1u << i;
        errno = 0;
    }
    if (errno) {
        (void)closedir(folder);
        problem("BUNDLE_IO", "cannot read directory");
    }
    if (seen != (1u << count) - 1) {
        (void)closedir(folder);
        problem("BUNDLE_MEMBER", "missing directory entry");
    }
    return folder;
}

Directory checked_directory(const char *path, BundleKind kind, Hash receipt)
{
    Directory dir = {0};
    unsigned i, count;
    const Member *list = members(kind, &count);
    DIR *folder;
    int dfd;
    file_name = path;
    def_name = NULL;
    location = NULL;
    dir.kind = kind;
    folder = open_checked(path, list, count);
    dfd = dirfd(folder);
    if (dfd < 0) {
        (void)closedir(folder);
        problem("BUNDLE_IO", "cannot inspect directory");
    }
    for (i = 0; i < count; ++i) {
        struct stat st;
        int fd = openat(dfd, list[i].name, O_RDONLY | O_NONBLOCK | O_NOFOLLOW);
        if (fd < 0 || fstat(fd, &st) || !S_ISREG(st.st_mode) ||
            (list[i].executable && (!(st.st_mode & S_IXUSR) ||
                                    (st.st_mode & (S_ISUID | S_ISGID))))) {
            if (fd >= 0) (void)close(fd);
            (void)closedir(folder);
            problem("BUNDLE_MEMBER", "wrong file kind for '%s'", list[i].name);
        }
        if (st.st_size < 0 || (uint64_t)st.st_size > list[i].limit) {
            (void)close(fd);
            (void)closedir(folder);
            problem("GGUF_SIZE", "file exceeds %zu bytes", (size_t)list[i].limit);
        }
        dir.member[i] = read_fd_limited(fd, list[i].limit);
    }
    if (closedir(folder)) problem("BUNDLE_IO", "cannot close directory");
    if (!hash_same(receipt, directory_hash(&dir)))
        problem("BUNDLE_RECEIPT", "directory differs from the checked request");
    return dir;
}
