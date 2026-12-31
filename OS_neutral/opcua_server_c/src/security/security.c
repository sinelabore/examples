#include "security.h"

#include <string.h>

#include "certificate.h"
#include "clienthandling.h"
#include "connection.h"
#include "ids.h"
#include "trust.h"

#define SEQUENCE_HEADER 8U
#define SYMMETRIC_AT 16U        /* what is encrypted begins behind the size, the channel and the token */

void endSecurity(SECURITY_T *s) {
    forgetPublicKey(&s->client);
    volatile uint8_t *p = (volatile uint8_t *)s;        /* volatile: the compiler must not leave it out */
    for (uint32_t i = 0U; i < sizeof *s; i++) {
        p[i] = 0U;
    }
}

/* ------------------------------------------------------------ padding */

/* n bytes behind start are followed by a signature and must fill whole blocks. wide: the size of the
 * padding takes two bytes. */
static void putPadding(BUFFER_T *b, uint32_t start, uint32_t block, uint32_t signature, bool wide) {
    uint32_t rest = (b->count - start + 1U + (wide ? 1U : 0U) + signature) % block;
    uint32_t n = rest == 0U ? 0U : block - rest;
    for (uint32_t i = 0U; i <= n; i++) {        /* one more: its size */
        putU8(b, (uint8_t)n);
    }
    if (wide) {
        putU8(b, (uint8_t)(n >> 8));
    }
}

/* Takes it off: end is behind it, what is left goes into b->size. */
static bool takePadding(BUFFER_T *b, uint32_t end, bool wide) {
    uint32_t least = b->at + SEQUENCE_HEADER + 1U + (wide ? 1U : 0U);
    if (end < least) {
        return false;
    }
    uint32_t high = wide ? b->bytes[--end] : 0U;
    uint8_t low = b->bytes[end - 1U];
    uint32_t n = (high << 8 | low) + 1U;
    if (end - b->at < SEQUENCE_HEADER + n) {
        return false;
    }
    for (uint32_t i = end - n; i < end; i++) {
        if (b->bytes[i] != low) {
            return false;
        }
    }
    b->size = end - n;
    return true;
}

/* ------------------------------------------------------------ OpenSecureChannel */

bool openAsymmetric(BUFFER_T *b, const PRIVATE_KEY_T *to, const PUBLIC_KEY_T *from) {
    uint32_t n = decryptBlocks(to, b->bytes + b->at, b->size - b->at);
    if (n <= from->size) {
        return false;
    }
    uint32_t signature = b->at + n - from->size;
    return isSigned(from, b->bytes, signature, NULL, 0U, b->bytes + signature, from->size)
            && takePadding(b, signature, to->size > 256U);
}

void sealAsymmetric(BUFFER_T *b, const PRIVATE_KEY_T *from, const PUBLIC_KEY_T *to) {
    uint32_t end = b->count;
    b->size = b->count;
    b->at = 12U;                /* behind the channel: policy, certificate, thumbprint */
    skipString(b);
    skipString(b);
    skipString(b);
    uint32_t start = b->at, plain = to->size - OAEP_OVERHEAD;
    bool ok = !b->bad && to->size != 0U && from->size != 0U && end < BUFFER_SIZE;
    if (ok) {
        putPadding(b, start, plain, from->size, to->size > 256U);
        uint32_t size = start + (b->count - start + from->size) / plain * to->size;
        ok = !b->bad && size <= BUFFER_SIZE;
        if (ok) {
            setU32(b, 4U, size);                /* the signature covers it */
            ok = signBytes(from, b->bytes, b->count, NULL, 0U, b->bytes + b->count)
                    && encryptBlocks(to, b->bytes + start, b->count - start + from->size);
            b->count = size;
        }
    }
    if (!ok) {
        b->count = 0U;
    }
}

bool isSamePrint(const PRINT_T *a, const PRINT_T *b) {
    return memcmp(a->bytes, b->bytes, SHA256_SIZE) == 0;
}

bool isOurThumbprint(const SECURITY_HEADER_T *h) {
    uint8_t ours[SHA1_SIZE];
    uint32_t n;
    const uint8_t *der = ownCertificate(&n);
    return h->thumbLength == SHA1_SIZE && sha1Of(der, n, ours) && memcmp(ours, h->thumb, SHA1_SIZE) == 0;
}

bool isSameClient(const SECURITY_T *s, const uint8_t *certificate, uint32_t n) {
    PRINT_T print;
    return sha256Of(certificate, firstCertificate(certificate, n), print.bytes) && isSamePrint(&print, &s->print);
}

static void logClient(SECURITY_EVENT_T event, const SECURITY_HEADER_T *h) {
    char uri[URI_MAX + 1U] = "";
    (void)uriOf(h->certificate, firstCertificate(h->certificate, h->certificateLength), uri);
    onSecurityEvent(&(SECURITY_RECORD_T){ .event = event, .name = (const uint8_t *)uri, .nameLength = (uint32_t)strlen(uri) });
}

/* Somebody unknown, but with a valid certificate: the device decides. */
static bool isAccepted(const char *uri, const uint8_t *certificate, uint32_t n) {
    char name[SUBJECT_SIZE], organization[SUBJECT_SIZE], fingerprint[FINGERPRINT_SIZE];
    readSubject(certificate, n, name, organization);
    if (fingerprintOf(certificate, n, fingerprint) && acceptClient(&(CLIENT_INFO_T){ .uri = uri, .name = name, .organization = organization,
            .fingerprint = fingerprint, .certificate = certificate, .certificateLength = n })) {
        return true;
    }
    refuseUnknown(uri, certificate, n);
    return false;
}

uint32_t admitClient(SECURITY_T *s, const SECURITY_HEADER_T *h) {
    char uri[URI_MAX + 1U];
    uint32_t n = firstCertificate(h->certificate, h->certificateLength);        /* those of the CAs may follow */
    if (n == 0U || uriOf(h->certificate, n, uri) != NULL) {
        return BadSecurityChecksFailed;         /* not the certificate of an application */
    }
    bool known = isTrusted(h->certificate, n);
    forgetPublicKey(&s->client);
    uint32_t status = readPublicKey(h->certificate, n, &s->client);
    if (status == Good && !(sha256Of(h->certificate, n, s->print.bytes) && sha1Of(h->certificate, n, s->thumb))) {
        status = BadSecurityChecksFailed;
    }
    if (!known && (status != Good || !isAccepted(uri, h->certificate, n))) {
        status = BadSecurityChecksFailed;       /* an unknown client is not told more, the log is */
    }
    s->stranger = !known;
    return status;
}

void startSecurity(SECURITY_T *s, const SECURITY_HEADER_T *h) {
    if (!s->on && s->stranger) {
        logClient(CLIENT_ACCEPTED, h);
    }
    s->on = true;
}

bool getOpenNonce(BUFFER_T *b, SECURITY_T *s) {
    uint32_t n;
    const uint8_t *nonce = getString(b, &n);
    if (nonce == NULL || n != NONCE_SIZE) {
        return false;
    }
    memcpy(s->clientNonce.bytes, nonce, NONCE_SIZE);
    return true;
}

/* P_SHA256 (6.7.6): signing key, encrypting key and initialization vector are the first 80 bytes. */
void deriveKeys(const NONCE_T *secret, const NONCE_T *seed, KEYS_T *k) {
    uint8_t in[SHA256_SIZE + NONCE_SIZE], out[3U * SHA256_SIZE], a[SHA256_SIZE];
    bool ok = hmacOf(secret->bytes, seed->bytes, NONCE_SIZE, a);
    for (uint32_t i = 0U; ok && i < 3U; i++) {
        memcpy(in, a, SHA256_SIZE);
        memcpy(in + SHA256_SIZE, seed->bytes, NONCE_SIZE);
        ok = hmacOf(secret->bytes, in, sizeof in, out + i * SHA256_SIZE) && hmacOf(secret->bytes, in, SHA256_SIZE, a);
    }
    if (!ok) {                  /* never keys that somebody knows */
        randomBytes(out, sizeof out);
    }
    memcpy(k->sign, out, 32U);
    memcpy(k->encrypt, out + 32U, 32U);
    memcpy(k->iv, out + 64U, AES_BLOCK);
}

void renewKeys(SECURITY_T *s) {
    s->previousReceive = s->receive;
    s->previousSend = s->send;
    newNonce(&s->serverNonce);
    deriveKeys(&s->serverNonce, &s->clientNonce, &s->receive);
    deriveKeys(&s->clientNonce, &s->serverNonce, &s->send);
}

void putSecurityHeader(BUFFER_T *b, const SECURITY_T *s) {
    if (s->on) {
        putString(b, SECURITY_POLICY_ENCRYPTED);
        putCertificate(b);
        putU32(b, SHA1_SIZE);
        putBytes(b, s->thumb, SHA1_SIZE);
    } else {
        putString(b, SECURITY_POLICY_NONE);
        putNullString(b);
        putNullString(b);
    }
}

/* ------------------------------------------------------------ every other message */

bool openSymmetric(BUFFER_T *b, const KEYS_T *k) {
    if (b->at != SYMMETRIC_AT || b->size <= SYMMETRIC_AT + SHA256_SIZE
            || !decryptAes(k->encrypt, k->iv, b->bytes + SYMMETRIC_AT, b->size - SYMMETRIC_AT)) {
        return false;
    }
    uint32_t signature = b->size - SHA256_SIZE;
    return isHmac(k->sign, b->bytes, signature, b->bytes + signature) && takePadding(b, signature, false);
}

void sealSymmetric(BUFFER_T *b, const KEYS_T *k) {
    putPadding(b, SYMMETRIC_AT, AES_BLOCK, SHA256_SIZE, false);
    bool ok = !b->bad && b->count <= BUFFER_SIZE - SHA256_SIZE;
    if (ok) {
        setU32(b, 4U, b->count + SHA256_SIZE);
        ok = hmacOf(k->sign, b->bytes, b->count, b->bytes + b->count);
        b->count += SHA256_SIZE;
        ok = ok && encryptAes(k->encrypt, k->iv, b->bytes + SYMMETRIC_AT, b->count - SYMMETRIC_AT);
    }
    if (!ok) {
        b->count = 0U;
    }
}

/* ------------------------------------------------------------ the session */

bool isUriOfClient(const CLIENT_T *c) {
    char uri[URI_MAX + 1U];
    return uriOf(c->certificate, firstCertificate(c->certificate, c->certificateLength), uri) == NULL
            && strlen(uri) == c->uriLength && memcmp(uri, c->uri, c->uriLength) == 0;
}

void putProof(BUFFER_T *b, const SECURITY_T *s, const CLIENT_T *c) {
    uint8_t signature[RSA_MAX];
    const PRIVATE_KEY_T *k = ownKey();
    if (!s->on) {
        putNullString(b);
        putNullString(b);
        return;
    }
    if (!signBytes(k, c->certificate, c->certificateLength, c->nonce, c->nonceLength, signature)) {
        b->bad = true;
        return;
    }
    putString(b, SIGNATURE_ALGORITHM);
    putU32(b, k->size);
    putBytes(b, signature, k->size);
}

bool isProof(const SECURITY_T *s, const SIGNATURE_T *signature, const NONCE_T *nonce) {
    uint32_t n;
    const uint8_t *der = ownCertificate(&n);
    return signature->algorithmLength == strlen(SIGNATURE_ALGORITHM)
            && memcmp(signature->algorithm, SIGNATURE_ALGORITHM, signature->algorithmLength) == 0
            && isSigned(&s->client, der, n, nonce->bytes, NONCE_SIZE, signature->bytes, signature->length);
}

/* ------------------------------------------------------------ the security log */

uint32_t refuseClient(const SECURITY_HEADER_T *h, uint32_t status) {
    logClient(CLIENT_REFUSED, h);
    return status;
}

uint32_t refuseMessage(void) {
    onSecurityEvent(&(SECURITY_RECORD_T){ .event = MESSAGE_REFUSED });
    return BadSecurityChecksFailed;
}
