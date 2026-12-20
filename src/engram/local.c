#define _DARWIN_C_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include "http.h"
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

static const char *bound;

static void cleanup(void)
{
    if (bound) (void)unlink(bound);
}

/* A private local transport for one HTTP exchange. Bind only a fresh
   name, never TCP. Remove the socket before reading the request. */
void local_stream(const char *path, FILE **input, FILE **output)
{
    struct sockaddr_un address = {0};
    struct pollfd wait;
    struct timespec start, now;
    int server, client, ready;
    mode_t previous;
    size_t length = strlen(path);
    if (!length || length >= sizeof address.sun_path || atexit(cleanup))
        problem("HTTP_SOCKET", "expected a short local socket path");
    address.sun_family = AF_UNIX;
    memcpy(address.sun_path, path, length + 1);
    server = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server < 0) problem("HTTP_SOCKET", "cannot create local socket");
    previous = umask(0077);
    if (bind(server, (const struct sockaddr *)&address, sizeof address))
        problem("HTTP_SOCKET", "cannot bind a new private socket");
    bound = path;
    (void)umask(previous);
    if (listen(server, 1)) problem("HTTP_SOCKET", "cannot listen");
    if (clock_gettime(CLOCK_MONOTONIC, &start))
        problem("HTTP_SOCKET", "cannot read monotonic clock");
    for (;;) {
        int left;
        int64_t elapsed;
        if (clock_gettime(CLOCK_MONOTONIC, &now))
            problem("HTTP_SOCKET", "cannot read monotonic clock");
        if (now.tv_sec - start.tv_sec > 31) {
            ready = 0;
            break;
        }
        elapsed = (int64_t)(now.tv_sec - start.tv_sec) * 1000 +
                  (int64_t)(now.tv_nsec - start.tv_nsec) / 1000000;
        if (elapsed >= 30000) {
            ready = 0;
            break;
        }
        left = elapsed > 0 ? (int)(30000 - elapsed) : 30000;
        wait = (struct pollfd){server, POLLIN, 0};
        ready = poll(&wait, 1, left);
        if (ready < 0 && errno == EINTR) continue;
        break;
    }
    if (ready != 1 || !(wait.revents & POLLIN))
        unknown("no local client within 30 seconds");
    do {
        client = accept(server, NULL, NULL);
    } while (client < 0 && errno == EINTR);
    if (client < 0 || close(server) || unlink(path))
        problem("HTTP_SOCKET", "cannot accept and close the listener");
    bound = NULL;
    *input = fdopen(client, "rb");
    *output = fdopen(dup(client), "wb");
    if (!*input || !*output || signal(SIGPIPE, SIG_IGN) == SIG_ERR)
        problem("HTTP_SOCKET", "cannot open local client streams");
}
