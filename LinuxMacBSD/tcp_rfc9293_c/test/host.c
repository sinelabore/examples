/*
 * The other end in the self-test; see host.h.
 *
 * Written by hand.
 */
#include "host.h"
#include "tun.h"

#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define LIMIT_SECONDS 10            /* a socket gives up after this, so a failed test ends */

static pthread_t thread;
static bool running;
static int listener = -1;
static uint16_t serverPort;
static char received[512];

static void fail(const char *what) {
    snprintf(received, sizeof received, "(%s failed: %s)", what, strerror(errno));
}

static struct sockaddr_in socketAddress(const char *ip, uint16_t port) {
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    inet_pton(AF_INET, ip, &a.sin_addr);
    return a;
}

static void limitWaiting(int s) {
    struct timeval limit = { LIMIT_SECONDS, 0 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof limit);
}

/* Reads until the other end's FIN. */
static bool readToEnd(int s) {
    size_t got = 0;
    ssize_t n = 0;
    while (got < sizeof received - 1 && (n = read(s, received + got, sizeof received - 1 - got)) > 0) {
        got += (size_t)n;
    }
    received[got] = '\0';
    return n == 0;
}

static void *connectAndTalk(void *unused) {
    (void)unused;
    usleep(200 * 1000);                         /* the state machine listens first */
    struct sockaddr_in server = socketAddress(OUR_IP, serverPort);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    limitWaiting(s);
    if (connect(s, (struct sockaddr *)&server, sizeof server) != 0) {
        fail("connect");
    } else if (write(s, HOST_LINE, strlen(HOST_LINE)) < 0) {
        fail("write");
    } else {
        shutdown(s, SHUT_WR);                   /* the host's FIN: no more data from here */
        if (!readToEnd(s)) {
            fail("read");
        }
    }
    close(s);
    return NULL;
}

static void *acceptAndAnswer(void *unused) {
    (void)unused;
    fd_set readable;
    struct timeval limit = { LIMIT_SECONDS, 0 };
    FD_ZERO(&readable);
    FD_SET(listener, &readable);
    int s = select(listener + 1, &readable, NULL, NULL, &limit) == 1 ? accept(listener, NULL, NULL) : -1;
    close(listener);
    if (s < 0) {
        fail("accept");
        return NULL;
    }
    limitWaiting(s);
    if (!readToEnd(s)) {
        fail("read");
    } else {
        char answer[sizeof received];
        size_t n = strlen(received);
        for (size_t i = 0; i <= n; i++) {
            answer[i] = (char)toupper((unsigned char)received[i]);
        }
        if (write(s, answer, n) < 0) {
            fail("write");
        }
    }
    close(s);
    return NULL;
}

void hostConnect(uint16_t port) {
    received[0] = '\0';
    serverPort = port;
    running = pthread_create(&thread, NULL, connectAndTalk, NULL) == 0;
}

void hostListen(uint16_t port) {
    struct sockaddr_in address = socketAddress(HOST_IP, port);
    int one = 1;
    received[0] = '\0';
    listener = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (bind(listener, (struct sockaddr *)&address, sizeof address) != 0 || listen(listener, 1) != 0) {
        fail("listen");
        close(listener);
        return;
    }
    running = pthread_create(&thread, NULL, acceptAndAnswer, NULL) == 0;
}

const char *hostFinish(void) {
    if (running) {
        pthread_join(thread, NULL);
        running = false;
    }
    return received;
}
