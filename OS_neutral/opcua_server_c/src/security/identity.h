/*
 * Makes the certificate of this server and its private key, once: at the first start. The
 * cryptography is that of Mbed TLS (lib/mbedtls).
 */
#ifndef IDENTITY_H
#define IDENTITY_H

#include <stdbool.h>
#include <time.h>

#define CERTIFICATE_FILE "/own/certificate.der"         /* in the folder; what clients get */
#define KEY_FILE "/own/private/key.pem"                 /* only for this server, never pass it on */

/* There is one, or a part of one: then nothing may be made. */
bool hasIdentity(const char *folder);

/* Makes both files, for the computer of this name, valid from now on for five years. NULL, or why it
 * did not work; then neither file is there. Existing files are never replaced. */
const char *makeIdentity(const char *folder, const char *host, time_t now);

#endif
