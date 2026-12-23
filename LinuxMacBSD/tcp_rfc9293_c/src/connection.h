/*
 * One TCP connection, as an application uses it: the user calls of RFC 9293 section 3.9.1,
 * much like a socket API, and a poll function that keeps the connection going.
 *
 * Written by hand. connection.c turns every call into events for the generated state
 * machine.
 */
#ifndef CONNECTION_H
#define CONNECTION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Once, before any other call. */
void connInit(void);

/* The user calls */
void connOpenPassive(uint16_t localPort);                    /* wait for a connection */
bool connOpenActive(uint16_t localPort, const char *remoteIp, uint16_t remotePort);
bool connSend(const char *data, size_t len);                 /* false: not in this state */
size_t connReceive(char *buffer, size_t size);               /* what has arrived; no waiting */
bool connClose(void);                                        /* no more data from us; false: not now */
void connAbort(void);                                        /* end at once; a RST where one is due */

/* What the application may ask */
bool connEstablished(void);         /* the handshake is done, nobody has closed yet */
bool connPeerHasClosed(void);       /* the peer's FIN is here, ours is not out (CLOSE-WAIT) */
bool connClosed(void);              /* no connection (CLOSED) */

/* Waits up to timeoutMs for a segment and processes it, then hands the expired timers to
   the machine. The application calls it in its loop. */
void connPoll(int timeoutMs);

#endif
