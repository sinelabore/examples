/*
 * The clients that may always open an encrypted connection: those whose certificate is in the folder
 * trusted. One that is refused is put into the folder rejected; to trust it, move the file from there.
 */
#ifndef TRUST_H
#define TRUST_H

#include <stdbool.h>
#include <stdint.h>

/* Uses, and makes if they are missing, the folders trusted and rejected in this one. false: they cannot
 * be made. */
bool useTrustList(const char *folder);

/* Looks at the files each time, so a change counts from the next connection or renewal on. */
bool isTrusted(const uint8_t *certificate, uint32_t n);

/* Puts an unknown one, with this URI, into the folder rejected and says so. */
void refuseUnknown(const char *uri, const uint8_t *certificate, uint32_t n);

#endif
