/*
 * The application: what a user of TCP writes, here against connection.h instead of the
 * socket API. An echo server and a client; main.c runs one of them, the self-test in test/
 * both.
 *
 * Written by hand.
 */
#ifndef APP_H
#define APP_H

#include <stddef.h>

#define SERVER_PORT 7000U           /* the state machine listens here */
#define HOST_PORT 7001U             /* the client connects to the host here */
#define CLIENT_LINE "hello from the state machine\n"

/* The echo server, at OUR_IP:SERVER_PORT: answers every piece of data in capitals, and
   closes when the other end has closed. What it received is appended to log. Gives up
   after limitSeconds, 0 for never. Returns 0 if the connection ended in CLOSED. */
int appServer(char *log, size_t logSize, int limitSeconds);

/* The client: connects to HOST_IP:HOST_PORT, sends CLIENT_LINE, closes its side at once,
   and prints the answer, which can still come - TCP closes each direction on its own.
   Returns 0 if it got a connection. */
int appClient(char *log, size_t logSize, int limitSeconds);

/* Ctrl-C: the running connection is aborted, the other end gets a RST. Safe in a signal
   handler. */
void appInterrupt(void);

/* The text in capitals, in place: what the server answers. */
void appCapitals(char *text, size_t len);

#endif
