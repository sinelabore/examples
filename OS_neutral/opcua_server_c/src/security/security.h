/*
 * The encrypted channel: OPC 10000-6, 6.7, with the policy Basic256Sha256 and the mode SignAndEncrypt.
 * The functions with keys as parameters serve both sides, so the test uses them as the client.
 */
#ifndef SECURITY_H
#define SECURITY_H

#include "coding.h"
#include "crypto.h"
#include "securitylog.h"

#define SEAL_SIZE 48U           /* the most a message grows: size of the padding, padding, signature */

typedef struct { uint8_t sign[SHA256_SIZE], encrypt[32], iv[AES_BLOCK]; } KEYS_T;       /* for one direction */

/* The security of one connection. */
typedef struct {
    bool on;                    /* encrypted; false also until the first OpenSecureChannel is accepted */
    PUBLIC_KEY_T client;
    PRINT_T print;              /* of the client's certificate; zeros: none */
    uint8_t thumb[SHA1_SIZE];   /* the same, as the messages name it */
    NONCE_T clientNonce, serverNonce;
    KEYS_T receive, send;       /* of the token */
    KEYS_T previousReceive, previousSend;       /* of the token before */
    bool stranger;              /* not in the folder trusted, but accepted by clienthandling.c */
} SECURITY_T;

/* From Hello to the end of the connection */
void endSecurity(SECURITY_T *s);                                        /* forgets everything */

/* OpenSecureChannel */
bool isOurThumbprint(const SECURITY_HEADER_T *h);
bool isSameClient(const SECURITY_T *s, const uint8_t *certificate, uint32_t n);
uint32_t admitClient(SECURITY_T *s, const SECURITY_HEADER_T *h);        /* trusted or accepted, and valid today? takes its key */
void startSecurity(SECURITY_T *s, const SECURITY_HEADER_T *h);          /* its signature was right */
bool getOpenNonce(BUFFER_T *b, SECURITY_T *s);                          /* false: not 32 bytes */
void renewKeys(SECURITY_T *s);                                          /* a new nonce, and keys from both; keeps the old ones */
void putSecurityHeader(BUFFER_T *b, const SECURITY_T *s);
/* From b->at to the end; false: not for this key, or not signed by that one. */
bool openAsymmetric(BUFFER_T *b, const PRIVATE_KEY_T *to, const PUBLIC_KEY_T *from);
/* Pads, signs and encrypts a finished message, all but its headers. If that fails nothing is left. */
void sealAsymmetric(BUFFER_T *b, const PRIVATE_KEY_T *from, const PUBLIC_KEY_T *to);

/* Every other message: the same with the keys of the token */
bool openSymmetric(BUFFER_T *b, const KEYS_T *k);
void sealSymmetric(BUFFER_T *b, const KEYS_T *k);
void deriveKeys(const NONCE_T *secret, const NONCE_T *seed, KEYS_T *k);

/* The session */
bool isUriOfClient(const CLIENT_T *c);                                  /* is the URI the one in the certificate? */
void putProof(BUFFER_T *b, const SECURITY_T *s, const CLIENT_T *c);     /* our signature; null without encryption */
bool isProof(const SECURITY_T *s, const SIGNATURE_T *signature, const NONCE_T *nonce);
bool isSamePrint(const PRINT_T *a, const PRINT_T *b);

/* For the security log; they give back the status to answer with. */
uint32_t refuseClient(const SECURITY_HEADER_T *h, uint32_t status);
uint32_t refuseMessage(void);

#endif
