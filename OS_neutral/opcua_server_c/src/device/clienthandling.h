/*
 * Which clients may open an encrypted connection, besides those whose certificate is in the folder
 * trusted. To adapt the server, replace clienthandling.c; nothing else.
 */
#ifndef CLIENTHANDLING_H
#define CLIENTHANDLING_H

#include <stdbool.h>
#include <stdint.h>

/* All texts end with a 0 and are good until the function returns. */
typedef struct {
    const char *uri;            /* the application URI; only printable ASCII */
    const char *name;           /* the common name, UTF-8 as the client wrote it, cut after 64 bytes; "" if there is none */
    const char *organization;   /* the same */
    const char *fingerprint;    /* SHA-1 of the certificate, 40 hex digits; the client shows the same */
    const uint8_t *certificate; /* all of it, DER */
    uint32_t certificateLength;
} CLIENT_INFO_T;

/* Called when a client that is not in the folder trusted opens or renews an encrypted connection. Its
 * certificate can be read, is valid today and has a key the server can use. true lets the client in;
 * its user still has to log in. false refuses it, and its certificate goes to the folder rejected.
 *
 * - The name, the organization and the URI prove nothing: most clients sign their certificate
 *   themselves and can write anything into it. Show them, but decide by the fingerprint.
 * - It must not wait, for example for a key to be pressed. Return false and show the client; once
 *   somebody has allowed it, remember the fingerprint and return true the next time.
 * - Whether the client has the private key is checked after it: somebody else can cause the call with
 *   a copy of the certificate, but does not get in. */
bool acceptClient(const CLIENT_INFO_T *client);

#endif
