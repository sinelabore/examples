/* macOS and Linux. */
#include "platform.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>            /* strncasecmp() */
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/random.h>         /* getentropy() */
#include <sys/socket.h>
#include <sys/stat.h>

#define WAIT_MAX 16U            /* sockets in one osWait() */

static volatile sig_atomic_t stop;

static void onSignal(int number) {
    (void)number;
    stop = 1;
}

bool osStart(void) {
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = onSignal;
    return sigaction(SIGINT, &action, NULL) == 0 && sigaction(SIGTERM, &action, NULL) == 0
            && signal(SIGPIPE, SIG_IGN) != SIG_ERR;
}

bool osStopped(void) {
    return stop != 0;
}

uint32_t osTicks(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)((uint64_t)t.tv_sec * 1000U + (uint64_t)t.tv_nsec / 1000000U);
}

uint64_t osUtcTime(void) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return ((uint64_t)t.tv_sec + 11644473600U) * 10000000U + (uint64_t)t.tv_nsec / 100U;
}

bool osUtcFields(time_t t, struct tm *utc) {
    return gmtime_r(&t, utc) != NULL;
}

bool osRandom(uint8_t *bytes, uint32_t n) {
    return getentropy(bytes, n) == 0;
}

bool osHostName(char *name, size_t size) {
    bool ok = gethostname(name, size) == 0;
    name[size - 1U] = '\0';
    return ok && name[0] != '\0';
}

bool osSameText(const char *a, const char *b, size_t n) {
    return strncasecmp(a, b, n) == 0;
}

/* ------------------------------------------------------------ files */

bool osExists(const char *path) {
    struct stat s;
    return lstat(path, &s) == 0 || errno != ENOENT;
}

bool osMakeFolder(const char *path) {
    return mkdir(path, 0700) == 0 || errno == EEXIST;
}

bool osWriteNew(const char *path, const uint8_t *bytes, size_t n, bool secret) {
    int f = open(path, O_WRONLY | O_CREAT | O_EXCL, secret ? 0600 : 0644);
    if (f < 0) {
        return false;
    }
    bool ok = write(f, bytes, n) == (ssize_t)n && fsync(f) == 0;
    ok = close(f) == 0 && ok;
    if (!ok) {
        unlink(path);
    }
    return ok;
}

void osDelete(const char *path) {
    unlink(path);
}

void osPrintMove(const char *file, const char *folder) {
    printf("mv \"%s\" \"%s/\"\n", file, folder);
}

bool osListFolder(const char *path, bool (*visit)(const char *name, void *context), void *context) {
    DIR *d = opendir(path);
    if (d == NULL) {
        return false;
    }
    for (struct dirent *e = readdir(d); e != NULL && visit(e->d_name, context); e = readdir(d)) {
    }
    closedir(d);
    return true;
}

/* ------------------------------------------------------------ sockets */

bool osReadAddress(const char *text, uint32_t *address) {
    struct in_addr a;
    if (inet_pton(AF_INET, text, &a) != 1) {
        return false;
    }
    *address = ntohl(a.s_addr);
    return true;
}

void osPrintAddress(uint32_t address, char text[ADDRESS_SIZE]) {
    struct in_addr a = { .s_addr = htonl(address) };
    text[0] = '\0';
    inet_ntop(AF_INET, &a, text, ADDRESS_SIZE);
}

static bool setNonBlocking(int s) {
    int flags = fcntl(s, F_GETFL);
    return flags >= 0 && fcntl(s, F_SETFL, flags | O_NONBLOCK) >= 0;
}

SOCKET_T osListen(uint32_t address, uint16_t port) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    struct sockaddr_in here;
    memset(&here, 0, sizeof here);
    here.sin_family = AF_INET;
    here.sin_port = htons(port);
    here.sin_addr.s_addr = htonl(address);
    if (s < 0 || setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) < 0
            || bind(s, (struct sockaddr *)&here, sizeof here) < 0 || listen(s, 4) < 0
            || !setNonBlocking(s)) {
        perror("cannot listen");
        if (s >= 0) {
            close(s);
        }
        return NO_SOCKET;
    }
    return s;
}

SOCKET_T osAccept(SOCKET_T listener) {
    int s = accept((int)listener, NULL, NULL);
    if (s >= 0 && !setNonBlocking(s)) {
        close(s);
        s = -1;
    }
    return s >= 0 ? s : NO_SOCKET;
}

bool osOwnAddress(SOCKET_T s, uint32_t *address) {
    struct sockaddr_in here;
    socklen_t size = sizeof here;
    if (getsockname((int)s, (struct sockaddr *)&here, &size) != 0) {
        return false;
    }
    *address = ntohl(here.sin_addr.s_addr);
    return true;
}

void osWait(const SOCKET_T *sockets, bool *ready, size_t n, int milliseconds) {
    struct pollfd p[WAIT_MAX];
    size_t used = n < WAIT_MAX ? n : WAIT_MAX;
    for (size_t i = 0U; i < used; i++) {
        p[i] = (struct pollfd){ .fd = (int)sockets[i], .events = POLLIN };      /* poll() skips a negative one */
    }
    int count = poll(p, (nfds_t)used, milliseconds);
    for (size_t i = 0U; i < n; i++) {
        ready[i] = count > 0 && i < used && p[i].revents != 0;
    }
}

int osReceive(SOCKET_T s, uint8_t *bytes, size_t n) {
    ssize_t count = recv((int)s, bytes, n, 0);
    if (count >= 0) {
        return (int)count;
    }
    return errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK ? NOTHING_YET : 0;
}

int osSend(SOCKET_T s, const uint8_t *bytes, size_t n) {
    ssize_t count;
    do {
        count = send((int)s, bytes, n, 0);
    } while (count < 0 && errno == EINTR);
    return count > 0 ? (int)count : 0;
}

void osShutdown(SOCKET_T s, bool reading) {
    shutdown((int)s, reading ? SHUT_RDWR : SHUT_WR);
}

void osClose(SOCKET_T s) {
    close((int)s);
}
