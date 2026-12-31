#include "crypto.h"

#include <stdio.h>
#include <string.h>

#include "psa/crypto.h"
#include "mbedtls/oid.h"
#include "mbedtls/pk.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/x509_crt.h"

#include "identity.h"
#include "ids.h"

#define RSA_ENCRYPTION PSA_ALG_RSA_OAEP(PSA_ALG_SHA_1)
#define RSA_SIGNATURE PSA_ALG_RSA_PKCS1V15_SIGN(PSA_ALG_SHA_256)
#define BITS_MIN 2048U
#define PLAIN_MAX 8192U         /* a message */

static PRIVATE_KEY_T own;

/* ------------------------------------------------------------ the keys */

/* A key of the library has one purpose, so each one is taken over twice. */
static bool take(const mbedtls_pk_context *k, psa_key_usage_t usage, psa_algorithm_t algorithm, uint32_t *id, uint32_t *size) {
    psa_key_attributes_t wanted = PSA_KEY_ATTRIBUTES_INIT;
    mbedtls_svc_key_id_t made;
    if (mbedtls_pk_get_psa_attributes(k, usage, &wanted) != 0
            || !PSA_KEY_TYPE_IS_RSA(psa_get_key_type(&wanted))
            || psa_get_key_bits(&wanted) < BITS_MIN || psa_get_key_bits(&wanted) > RSA_MAX * 8U || psa_get_key_bits(&wanted) % 8U != 0U) {
        return false;
    }
    *size = (uint32_t)psa_get_key_bits(&wanted) / 8U;
    psa_set_key_algorithm(&wanted, algorithm);
    if (mbedtls_pk_import_into_psa(k, &wanted, &made) != 0) {
        return false;
    }
    *id = (uint32_t)made;
    return true;
}

static const char *takePrivate(const mbedtls_pk_context *key, const mbedtls_pk_context *public_, PRIVATE_KEY_T *k) {
    uint32_t size = 0U;
    if (!take(key, PSA_KEY_USAGE_DECRYPT, RSA_ENCRYPTION, &k->decrypt, &size)) {
        return "is not an RSA key of 2048 to 4096 bits";
    }
    if (mbedtls_pk_check_pair(public_, key) != 0 || !take(key, PSA_KEY_USAGE_SIGN_HASH, RSA_SIGNATURE, &k->sign, &size)) {
        psa_destroy_key(k->decrypt);
        return "does not belong to the certificate";
    }
    k->size = size;
    return NULL;
}

const char *readPrivateKey(const char *keyFile, const char *certificateFile, PRIVATE_KEY_T *k) {
    mbedtls_pk_context key;
    mbedtls_x509_crt c;
    const char *mistake;
    k->size = 0U;
    if (psa_crypto_init() != PSA_SUCCESS) {
        return "cannot be used: no cryptography, or no random numbers";
    }
    mbedtls_pk_init(&key);
    mbedtls_x509_crt_init(&c);
    if (mbedtls_pk_parse_keyfile(&key, keyFile, NULL) != 0) {
        mistake = "is missing or cannot be read";
    } else if (mbedtls_x509_crt_parse_file(&c, certificateFile) != 0) {
        mistake = "has no certificate that can be read";
    } else {
        mistake = takePrivate(&key, &c.pk, k);
    }
    mbedtls_x509_crt_free(&c);
    mbedtls_pk_free(&key);
    return mistake;
}

const char *useKey(const char *folder) {
    char key[512], certificate[512];
    int a = snprintf(key, sizeof key, "%s" KEY_FILE, folder), b = snprintf(certificate, sizeof certificate, "%s" CERTIFICATE_FILE, folder);
    if (a < 0 || (size_t)a >= sizeof key || b < 0 || (size_t)b >= sizeof certificate) {
        return "has a name that is too long";
    }
    if (own.size != 0U) {
        psa_destroy_key(own.decrypt);
        psa_destroy_key(own.sign);
    }
    return readPrivateKey(key, certificate, &own);
}

const PRIVATE_KEY_T *ownKey(void) {
    return &own;
}

uint32_t readPublicKey(const uint8_t *der, uint32_t n, PUBLIC_KEY_T *k) {
    mbedtls_x509_crt c;
    uint32_t status = Good;
    k->size = 0U;
    mbedtls_x509_crt_init(&c);
    if (psa_crypto_init() != PSA_SUCCESS || mbedtls_x509_crt_parse_der(&c, der, n) != 0) {
        status = BadCertificateInvalid;
    } else if (mbedtls_x509_time_is_past(&c.valid_to) || mbedtls_x509_time_is_future(&c.valid_from)) {
        status = BadCertificateTimeInvalid;
    } else {
        uint32_t size = 0U;
        if (!take(&c.pk, PSA_KEY_USAGE_ENCRYPT, RSA_ENCRYPTION, &k->encrypt, &size)) {
            status = BadCertificateInvalid;
        } else if (!take(&c.pk, PSA_KEY_USAGE_VERIFY_HASH, RSA_SIGNATURE, &k->verify, &size)) {
            psa_destroy_key(k->encrypt);
            status = BadCertificateInvalid;
        } else {
            k->size = size;
        }
    }
    mbedtls_x509_crt_free(&c);
    return status;
}

static void copyField(const mbedtls_x509_name *names, const char *oid, size_t length, char out[SUBJECT_SIZE]) {
    out[0] = '\0';
    for (const mbedtls_x509_name *x = names; x != NULL; x = x->next) {
        if (x->oid.len == length && memcmp(x->oid.p, oid, length) == 0) {
            size_t n = x->val.len < SUBJECT_SIZE - 1U ? x->val.len : SUBJECT_SIZE - 1U;
            for (size_t i = 0U; i < n; i++) {
                out[i] = x->val.p[i] < 0x20U || x->val.p[i] == 0x7FU ? '?' : (char)x->val.p[i];
            }
            out[n] = '\0';
            return;
        }
    }
}

void readSubject(const uint8_t *der, uint32_t n, char name[SUBJECT_SIZE], char organization[SUBJECT_SIZE]) {
    mbedtls_x509_crt c;
    name[0] = '\0';
    organization[0] = '\0';
    mbedtls_x509_crt_init(&c);
    if (mbedtls_x509_crt_parse_der(&c, der, n) == 0) {
        copyField(&c.subject, MBEDTLS_OID_AT_CN, MBEDTLS_OID_SIZE(MBEDTLS_OID_AT_CN), name);
        copyField(&c.subject, MBEDTLS_OID_AT_ORGANIZATION, MBEDTLS_OID_SIZE(MBEDTLS_OID_AT_ORGANIZATION), organization);
    }
    mbedtls_x509_crt_free(&c);
}

bool fingerprintOf(const uint8_t *der, uint32_t n, char text[FINGERPRINT_SIZE]) {
    uint8_t bytes[SHA1_SIZE];
    text[0] = '\0';
    if (!sha1Of(der, n, bytes)) {
        return false;
    }
    for (uint32_t i = 0U; i < SHA1_SIZE; i++) {
        (void)snprintf(text + 2U * i, 3U, "%02x", (unsigned)bytes[i]);
    }
    return true;
}

void forgetPublicKey(PUBLIC_KEY_T *k) {
    if (k->size != 0U) {
        psa_destroy_key(k->encrypt);
        psa_destroy_key(k->verify);
        k->size = 0U;
    }
}

/* ------------------------------------------------------------ RSA */

uint32_t decryptBlocks(const PRIVATE_KEY_T *k, uint8_t *bytes, uint32_t n) {
    uint8_t plain[RSA_MAX];
    uint32_t count = 0U;
    if (k->size == 0U || n == 0U || n % k->size != 0U) {
        return 0U;
    }
    for (uint32_t at = 0U; at < n; at += k->size) {
        size_t length = 0U;
        if (psa_asymmetric_decrypt(k->decrypt, RSA_ENCRYPTION, bytes + at, k->size, NULL, 0U, plain, sizeof plain, &length) != PSA_SUCCESS) {
            count = 0U;
            break;
        }
        memcpy(bytes + count, plain, length);   /* always behind what is still to be read */
        count += (uint32_t)length;
    }
    mbedtls_platform_zeroize(plain, sizeof plain);
    return count;
}

bool encryptBlocks(const PUBLIC_KEY_T *k, uint8_t *bytes, uint32_t n) {
    static uint8_t plain[PLAIN_MAX];
    if (k->size == 0U || n > PLAIN_MAX || n % (k->size - OAEP_OVERHEAD) != 0U) {
        return false;
    }
    bool ok = true;
    uint32_t step = k->size - OAEP_OVERHEAD;
    memcpy(plain, bytes, n);
    for (uint32_t at = 0U, to = 0U; ok && at < n; at += step, to += k->size) {
        size_t length = 0U;
        ok = psa_asymmetric_encrypt(k->encrypt, RSA_ENCRYPTION, plain + at, step, NULL, 0U, bytes + to, k->size, &length) == PSA_SUCCESS
                && length == k->size;
    }
    mbedtls_platform_zeroize(plain, n);
    return ok;
}

/* ------------------------------------------------------------ hashes and signatures */

static bool hashOf(psa_algorithm_t algorithm, const void *a, uint32_t na, const void *b, uint32_t nb, uint8_t *out, size_t size) {
    psa_hash_operation_t h = PSA_HASH_OPERATION_INIT;
    size_t length = 0U;
    bool ok = psa_hash_setup(&h, algorithm) == PSA_SUCCESS && psa_hash_update(&h, a, na) == PSA_SUCCESS
            && (nb == 0U || psa_hash_update(&h, b, nb) == PSA_SUCCESS) && psa_hash_finish(&h, out, size, &length) == PSA_SUCCESS;
    psa_hash_abort(&h);
    return ok && length == size;
}

bool sha1Of(const void *bytes, uint32_t n, uint8_t out[SHA1_SIZE]) {
    return psa_crypto_init() == PSA_SUCCESS && hashOf(PSA_ALG_SHA_1, bytes, n, NULL, 0U, out, SHA1_SIZE);
}

bool sha256Of(const void *bytes, uint32_t n, uint8_t out[SHA256_SIZE]) {
    return psa_crypto_init() == PSA_SUCCESS && hashOf(PSA_ALG_SHA_256, bytes, n, NULL, 0U, out, SHA256_SIZE);
}

bool signBytes(const PRIVATE_KEY_T *k, const void *a, uint32_t na, const void *b, uint32_t nb, uint8_t *signature) {
    uint8_t hash[SHA256_SIZE];
    size_t length = 0U;
    return k->size != 0U && hashOf(PSA_ALG_SHA_256, a, na, b, nb, hash, sizeof hash)
            && psa_sign_hash(k->sign, RSA_SIGNATURE, hash, sizeof hash, signature, k->size, &length) == PSA_SUCCESS && length == k->size;
}

bool isSigned(const PUBLIC_KEY_T *k, const void *a, uint32_t na, const void *b, uint32_t nb, const uint8_t *signature, uint32_t n) {
    uint8_t hash[SHA256_SIZE];
    return k->size != 0U && n == k->size && hashOf(PSA_ALG_SHA_256, a, na, b, nb, hash, sizeof hash)
            && psa_verify_hash(k->verify, RSA_SIGNATURE, hash, sizeof hash, signature, n) == PSA_SUCCESS;
}

/* ------------------------------------------------------------ with a secret both sides know */

static bool useSecret(const uint8_t *key, psa_key_type_t type, psa_key_usage_t usage, psa_algorithm_t algorithm, mbedtls_svc_key_id_t *id) {
    psa_key_attributes_t wanted = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&wanted, type);
    psa_set_key_usage_flags(&wanted, usage);
    psa_set_key_algorithm(&wanted, algorithm);
    return psa_import_key(&wanted, key, 32U, id) == PSA_SUCCESS;
}

bool hmacOf(const uint8_t key[SHA256_SIZE], const void *bytes, uint32_t n, uint8_t out[SHA256_SIZE]) {
    mbedtls_svc_key_id_t id;
    size_t length = 0U;
    if (!useSecret(key, PSA_KEY_TYPE_HMAC, PSA_KEY_USAGE_SIGN_MESSAGE, PSA_ALG_HMAC(PSA_ALG_SHA_256), &id)) {
        return false;
    }
    bool ok = psa_mac_compute(id, PSA_ALG_HMAC(PSA_ALG_SHA_256), bytes, n, out, SHA256_SIZE, &length) == PSA_SUCCESS;
    psa_destroy_key(id);
    return ok;
}

bool isHmac(const uint8_t key[SHA256_SIZE], const void *bytes, uint32_t n, const uint8_t mac[SHA256_SIZE]) {
    mbedtls_svc_key_id_t id;
    if (!useSecret(key, PSA_KEY_TYPE_HMAC, PSA_KEY_USAGE_VERIFY_MESSAGE, PSA_ALG_HMAC(PSA_ALG_SHA_256), &id)) {
        return false;
    }
    bool ok = psa_mac_verify(id, PSA_ALG_HMAC(PSA_ALG_SHA_256), bytes, n, mac, SHA256_SIZE) == PSA_SUCCESS;
    psa_destroy_key(id);
    return ok;
}

static bool aes(bool encrypting, const uint8_t *key, const uint8_t *iv, uint8_t *bytes, uint32_t n) {
    psa_cipher_operation_t c = PSA_CIPHER_OPERATION_INIT;
    mbedtls_svc_key_id_t id;
    size_t length = 0U, rest = 0U;
    uint8_t end[AES_BLOCK];
    if (n % AES_BLOCK != 0U || !useSecret(key, PSA_KEY_TYPE_AES, encrypting ? PSA_KEY_USAGE_ENCRYPT : PSA_KEY_USAGE_DECRYPT, PSA_ALG_CBC_NO_PADDING, &id)) {
        return false;
    }
    bool ok = (encrypting ? psa_cipher_encrypt_setup(&c, id, PSA_ALG_CBC_NO_PADDING) : psa_cipher_decrypt_setup(&c, id, PSA_ALG_CBC_NO_PADDING)) == PSA_SUCCESS
            && psa_cipher_set_iv(&c, iv, AES_BLOCK) == PSA_SUCCESS && psa_cipher_update(&c, bytes, n, bytes, n, &length) == PSA_SUCCESS
            && psa_cipher_finish(&c, end, sizeof end, &rest) == PSA_SUCCESS && length == n && rest == 0U;
    psa_cipher_abort(&c);
    psa_destroy_key(id);
    return ok;
}

bool encryptAes(const uint8_t key[32], const uint8_t iv[AES_BLOCK], uint8_t *bytes, uint32_t n) {
    return aes(true, key, iv, bytes, n);
}

bool decryptAes(const uint8_t key[32], const uint8_t iv[AES_BLOCK], uint8_t *bytes, uint32_t n) {
    return aes(false, key, iv, bytes, n);
}
