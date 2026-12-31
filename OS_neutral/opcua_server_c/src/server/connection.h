/*
 * What the state machines ask of its surroundings; main.c has it, and so has the test.
 * Every client has its own instance of the machine; id is the inst_id of that instance.
 */
#ifndef CONNECTION_H
#define CONNECTION_H

#include <stdbool.h>
#include <stdint.h>

#include "coding.h"

void sendReply(uint8_t id, const BUFFER_T *reply);
void closeConnection(uint8_t id);

/* opc.tcp://host:port, as this client reaches the server: with our name if the client uses it, else
 * with the address it is connected to. */
void noteClientUrl(const uint8_t *url, uint32_t n);     /* the one in its request; whatever it is */
const char *serverUrl(void);
void randomBytes(uint8_t *bytes, uint32_t n);   /* that nobody can guess */
uint32_t newChannelId(void);    /* never 0, and another one after a restart */
uint32_t clockMs(void);         /* milliseconds, never set back; begins again at 0 after 49 days */
bool isOver(uint32_t time);     /* has clockMs() reached this time? */
uint64_t utcTime(void);         /* a DateTime: steps of 100 ns since 1601-01-01 */

/* Decrypts with the private key of the server. false: it was not encrypted for this key. */
bool decryptSecret(const uint8_t *bytes, uint32_t n, SECRET_T *out);

#endif
