/*
 * The cryptography of the policy Basic256Sha256, done by Mbed TLS (lib/mbedtls): RSA with OAEP and
 * PKCS #1 1.5, SHA-256, AES-256 in CBC mode. Only this file, crypto.c and identity.c know the library.
 */
#ifndef CRYPTO_H
#define CRYPTO_H

#include <stdbool.h>
#include <stdint.h>

#define RSA_MAX 512U            /* bytes of the longest key, 4096 bits */
#define OAEP_OVERHEAD 42U       /* bytes of a block that carry nothing */
#define SHA1_SIZE 20U
#define SHA256_SIZE 32U
#define AES_BLOCK 16U

typedef struct { uint32_t decrypt, sign, size; } PRIVATE_KEY_T;         /* size: bytes of a block; 0: no key */
typedef struct { uint32_t encrypt, verify, size; } PUBLIC_KEY_T;
typedef struct { uint8_t bytes[SHA256_SIZE]; } PRINT_T;                 /* identifies a certificate */

/* The key in the file, which must belong to the certificate. NULL, or why it cannot be used. */
const char *readPrivateKey(const char *keyFile, const char *certificateFile, PRIVATE_KEY_T *k);
const char *useKey(const char *folder);         /* that of the server, in the folder of identity.h */
const PRIVATE_KEY_T *ownKey(void);

/* The key in a certificate. A status code: BadCertificateInvalid, BadCertificateTimeInvalid if it is not
 * valid today, or Good. */
uint32_t readPublicKey(const uint8_t *der, uint32_t n, PUBLIC_KEY_T *k);
void forgetPublicKey(PUBLIC_KEY_T *k);

/* What a certificate says about its owner, without control characters; "" if it does not say it. */
#define SUBJECT_SIZE 65U
void readSubject(const uint8_t *der, uint32_t n, char name[SUBJECT_SIZE], char organization[SUBJECT_SIZE]);
/* SHA-1 of it, as people compare it. false: it could not be calculated. */
#define FINGERPRINT_SIZE (2U * SHA1_SIZE + 1U)
bool fingerprintOf(const uint8_t *der, uint32_t n, char text[FINGERPRINT_SIZE]);

/* In place. Decrypting gives the bytes there are then, 0 if it failed; encrypting takes whole blocks
 * of k->size - OAEP_OVERHEAD bytes and makes k->size of each. */
uint32_t decryptBlocks(const PRIVATE_KEY_T *k, uint8_t *bytes, uint32_t n);
bool encryptBlocks(const PUBLIC_KEY_T *k, uint8_t *bytes, uint32_t n);

/* The signature of a, followed by b: k->size bytes. */
bool signBytes(const PRIVATE_KEY_T *k, const void *a, uint32_t na, const void *b, uint32_t nb, uint8_t *signature);
bool isSigned(const PUBLIC_KEY_T *k, const void *a, uint32_t na, const void *b, uint32_t nb, const uint8_t *signature, uint32_t n);

bool sha1Of(const void *bytes, uint32_t n, uint8_t out[SHA1_SIZE]);
bool sha256Of(const void *bytes, uint32_t n, uint8_t out[SHA256_SIZE]);
bool hmacOf(const uint8_t key[SHA256_SIZE], const void *bytes, uint32_t n, uint8_t out[SHA256_SIZE]);
bool isHmac(const uint8_t key[SHA256_SIZE], const void *bytes, uint32_t n, const uint8_t mac[SHA256_SIZE]);
bool encryptAes(const uint8_t key[32], const uint8_t iv[AES_BLOCK], uint8_t *bytes, uint32_t n);        /* in place, whole blocks */
bool decryptAes(const uint8_t key[32], const uint8_t iv[AES_BLOCK], uint8_t *bytes, uint32_t n);

#endif
