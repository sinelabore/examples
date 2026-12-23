/*
 * The application; see app.h.
 *
 * Written by hand.
 */
#include "app.h"
#include "connection.h"
#include "tun.h"

#include <ctype.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static volatile sig_atomic_t interrupted;

void appInterrupt(void) {
    interrupted = 1;
}

void appCapitals(char *text, size_t len) {
    for (size_t i = 0; i < len; i++) {
        text[i] = (char)toupper((unsigned char)text[i]);
    }
}

/* Appends data to a log of what the application received. */
static void logData(char *log, size_t size, const char *data, size_t len) {
    if (log == NULL || size == 0U || (data == NULL && len > 0U)) {
        return;
    }
    size_t used = 0U;
    while (used < size && log[used] != '\0') {
        used++;
    }
    if (used == size) {
        log[size - 1U] = '\0';
        return;
    }
    size_t n = len < size - 1 - used ? len : size - 1 - used;
    memcpy(log + used, data, n);
    log[used + n] = '\0';
}

/* Whether to give up: Ctrl-C, or the time is up (a limit of 0 means none). */
static bool givingUp(time_t end) {
    if (interrupted || (end != 0 && time(NULL) > end)) {
        printf("app: %s - abort\n", interrupted ? "interrupted" : "out of time");
        connAbort();
        return true;
    }
    return false;
}

int appServer(char *log, size_t logSize, int limitSeconds) {
    time_t end = limitSeconds > 0 ? time(NULL) + limitSeconds : 0;
    bool closing = false;

    printf("server: listening on %s:%u\n", OUR_IP, SERVER_PORT);
    connOpenPassive(SERVER_PORT);
    while (!connClosed()) {
        if (givingUp(end)) {
            return 1;
        }
        connPoll(10);

        char data[512];
        size_t n;
        while ((n = connReceive(data, sizeof data)) > 0U) {
            logData(log, logSize, data, n);
            printf("app: received %zu bytes, sends them back in capitals\n", n);
            appCapitals(data, n);
            if (!connSend(data, n)) {
                printf("app: SEND refused\n");
            }
        }
        if (connPeerHasClosed() && !closing) {
            closing = true;
            printf("app: the other end has closed; closes too\n");
            connClose();
        }
    }
    return 0;
}

int appClient(char *log, size_t logSize, int limitSeconds) {
    static unsigned connections;    /* a new local port for each, also within one second */
    time_t end = limitSeconds > 0 ? time(NULL) + limitSeconds : 0;
    uint16_t localPort = (uint16_t)(49152U + ((unsigned)time(NULL) + connections++) % 16384U);
    bool sent = false;

    printf("client: connecting to %s:%u\n", HOST_IP, HOST_PORT);
    if (!connOpenActive(localPort, HOST_IP, HOST_PORT)) {
        printf("app: invalid remote address\n");
        return 1;
    }
    while (!connClosed()) {
        if (givingUp(end)) {
            return 1;
        }
        connPoll(10);

        if (!sent && connEstablished()) {
            sent = true;
            printf("app: sends a line and closes its side\n");
            if (!connSend(CLIENT_LINE, strlen(CLIENT_LINE))) {
                printf("app: SEND refused\n");
            }
            connClose();
        }
        char data[512];
        size_t n = connReceive(data, sizeof data);
        if (n > 0) {
            logData(log, logSize, data, n);
            printf("app: received %zu bytes: %.*s", n, (int)n, data);
        }
    }
    if (!sent) {
        printf("app: no connection\n");
    }
    return sent ? 0 : 1;
}
