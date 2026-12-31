/*
 * The certificate of this server, made by identity.c at the first start. Clients get it with the
 * endpoint; the server signs and encrypts nothing with it as long as the only policy is None.
 */
#ifndef CERTIFICATE_H
#define CERTIFICATE_H

#include <stdbool.h>
#include <stdint.h>

#include "coding.h"
#include "device.h"

#define CERTIFICATE_MAX 3000U   /* it has to fit into a reply */
#define URI_MAX 200U
#define APPLICATION_URI "urn:localhost:" APPLICATION_ID        /* as long as there is no certificate */

/* Takes the certificate, in DER, and from it the application URI: both must be the same (part 6,
 * 6.2.2). NULL, or why it cannot be used; then nothing has changed. */
const char *useCertificate(const uint8_t *der, uint32_t n);
const char *readCertificate(const char *file);  /* the same from a file */

/* The application URI in any certificate, uri has URI_MAX + 1 bytes. NULL, or what is wrong with it. */
const char *uriOf(const uint8_t *der, uint32_t n, char *uri);
/* The bytes of the first one, if others follow; 0: there is none. */
uint32_t firstCertificate(const uint8_t *der, uint32_t n);
const uint8_t *ownCertificate(uint32_t *n);

/* The choice made at the start: sessions only on encrypted connections. */
void requireEncryption(void);
bool isEncryptionRequired(void);

bool hasCertificate(void);
const char *applicationUri(void);       /* without a certificate APPLICATION_URI */
void putCertificate(BUFFER_T *b);       /* a null string without one */

#endif
