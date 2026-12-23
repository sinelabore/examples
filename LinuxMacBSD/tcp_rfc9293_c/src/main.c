/*
 * The command line: starts the application (app.h) on the virtual interface.
 *
 *   sudo ./tcpdemo server   The state machine listens on 10.200.0.2:7000 and answers
 *                           whatever arrives in capitals. Talk to it:  nc 10.200.0.2 7000
 *   sudo ./tcpdemo client   The state machine connects to 10.200.0.1:7001, sends a line,
 *                           closes its side and prints the answer. Start  nc -l 7001  first.
 *
 * Root is needed for the virtual interface (tun.h). Ctrl-C aborts the connection: the other
 * end gets a RST. The self-test is a program of its own, test/selftest.c.
 *
 * Written by hand.
 */
#include "app.h"
#include "connection.h"
#include "tun.h"

#include <signal.h>
#include <stdio.h>
#include <string.h>

static void onInterrupt(int signal) {
    (void)signal;
    appInterrupt();
}

int main(int argc, char **argv) {
    const char *mode = argc == 2 ? argv[1] : "";
    char log[512] = "";
    int result;

    if (strcmp(mode, "server") != 0 && strcmp(mode, "client") != 0) {
        printf("usage: sudo %s server | client\n", argv[0]);
        return 2;
    }
    if (!tunOpen()) {
        return 2;
    }
    printf("%s is up: the host is %s, the state machine %s\n\n", tunName(), HOST_IP, OUR_IP);
    signal(SIGINT, onInterrupt);
    connInit();                     /* creates the state machine; it lives in connection.c */

    if (strcmp(mode, "server") == 0) {
        printf("talk to it from a second terminal:  nc %s %u\n", OUR_IP, SERVER_PORT);
        result = appServer(log, sizeof log, 0);
    } else {
        printf("the host must listen first, in a second terminal:  nc -l %u\n", HOST_PORT);
        result = appClient(log, sizeof log, 0);
    }
    tunClose();
    return result;
}
