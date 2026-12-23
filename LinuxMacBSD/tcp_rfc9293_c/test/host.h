/*
 * The other end in the self-test: the host's own TCP, through ordinary sockets. It runs in
 * a thread of its own while the state machine runs in the main thread; the two share
 * nothing but the link between them.
 *
 * Written by hand.
 */
#ifndef HOST_H
#define HOST_H

#include <stdint.h>

#define HOST_LINE "hello from the host\n"

/* Connects to the state machine at OUR_IP:port, sends HOST_LINE, closes its sending side
   and reads the answer to the end. */
void hostConnect(uint16_t port);

/* Listens at HOST_IP:port, takes the state machine's connection, reads to the end,
   answers with what it read in capitals, and closes. */
void hostListen(uint16_t port);

/* Waits until the host's side is done. Returns what it received, or why it failed. */
const char *hostFinish(void);

#endif
