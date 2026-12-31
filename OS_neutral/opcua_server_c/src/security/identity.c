/* The fields of the certificate are those of OPC 10000-6, 6.2.2. */
#include <stdio.h>
#include <string.h>

#include "psa/crypto.h"
#include "mbedtls/oid.h"
#include "mbedtls/pk.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/x509_crt.h"

#include "certificate.h"
#include "device.h"
#include "identity.h"
#include "platform.h"

#define KEY_BITS 2048U
#define DAY 86400
#define VALID_DAYS (5 * 365)
#define YEAR_2026 1767225600    /* an earlier date means that the clock was never set */
#define PATH_MAX_ 512U

static bool pathOf(char *path, const char *folder, const char *name) {
    int n = snprintf(path, PATH_MAX_, "%s%s", folder, name);
    return n > 0 && (uint32_t)n < PATH_MAX_;
}

static bool exists(const char *folder, const char *name) {
    char path[PATH_MAX_];
    return !pathOf(path, folder, name) || osExists(path);
}

bool hasIdentity(const char *folder) {
    return exists(folder, CERTIFICATE_FILE) || exists(folder, KEY_FILE);
}

/* ------------------------------------------------------------ the files */

static bool makeFolder(const char *folder, const char *name) {
    char path[PATH_MAX_];
    return pathOf(path, folder, name) && osMakeFolder(path);
}

static bool writeNew(const char *folder, const char *name, const uint8_t *bytes, size_t n, bool secret) {
    char path[PATH_MAX_];
    return pathOf(path, folder, name) && osWriteNew(path, bytes, n, secret);
}

static const char *writeBoth(const char *folder, const uint8_t *der, size_t derSize, const char *pem) {
    char key[PATH_MAX_];
    if (!makeFolder(folder, "") || !makeFolder(folder, "/own") || !makeFolder(folder, "/own/private")
            || !pathOf(key, folder, KEY_FILE)
            || !writeNew(folder, KEY_FILE, (const uint8_t *)pem, strlen(pem), true)) {
        return "the private key cannot be written";
    }
    if (!writeNew(folder, CERTIFICATE_FILE, der, derSize, false)) {
        osDelete(key);          /* our own, written just now */
        return "the certificate cannot be written";
    }
    return NULL;
}

/* ------------------------------------------------------------ the certificate */

static bool putDate(char text[15], time_t t) {
    struct tm utc;
    return osUtcFields(t, &utc) && strftime(text, 15U, "%Y%m%d%H%M%S", &utc) == 14U;
}

static mbedtls_x509_san_list nameOf(int type, const void *bytes, size_t n, mbedtls_x509_san_list *next) {
    mbedtls_x509_san_list name;
    memset(&name, 0, sizeof name);
    name.node.type = type;
    name.node.san.unstructured_name.p = (unsigned char *)(uintptr_t)bytes;
    name.node.san.unstructured_name.len = n;
    name.next = next;
    return name;
}

static mbedtls_asn1_sequence usageOf(const char *oid, size_t n, mbedtls_asn1_sequence *next) {
    mbedtls_asn1_sequence usage;
    memset(&usage, 0, sizeof usage);
    usage.buf.tag = MBEDTLS_ASN1_OID;
    usage.buf.p = (unsigned char *)(uintptr_t)oid;
    usage.buf.len = n;
    usage.next = next;
    return usage;
}

/* The size of the certificate, which the library puts at the end of der; 0 if it failed. */
static size_t sign(mbedtls_x509write_cert *c, mbedtls_pk_context *key, const char *host, time_t now, uint8_t *der, size_t size) {
    static const uint8_t here[4] = { 127U, 0U, 0U, 1U };
    char uri[URI_MAX + 1U], from[15], to[15];
    uint8_t serial[16];
    int n = snprintf(uri, sizeof uri, "urn:%s:" APPLICATION_ID, host);
    if (n < 0 || (size_t)n >= sizeof uri || !putDate(from, now - DAY)      /* the clock of a client may be slow */
            || !putDate(to, now + (time_t)VALID_DAYS * DAY)
            || psa_generate_random(serial, sizeof serial) != PSA_SUCCESS) {
        return 0U;
    }
    serial[0] = (uint8_t)((serial[0] & 0x7FU) | 0x40U);         /* positive, and always of this length */
    mbedtls_x509_san_list ip = nameOf(MBEDTLS_X509_SAN_IP_ADDRESS, here, sizeof here, NULL);
    mbedtls_x509_san_list dns = nameOf(MBEDTLS_X509_SAN_DNS_NAME, host, strlen(host), &ip);
    size_t shortened = strcspn(host, ".");                      /* MyHost as well as MyHost.local: part 4, 5.5 */
    mbedtls_x509_san_list first = nameOf(MBEDTLS_X509_SAN_DNS_NAME, host, shortened, &dns);
    mbedtls_x509_san_list names = nameOf(MBEDTLS_X509_SAN_UNIFORM_RESOURCE_IDENTIFIER, uri, (size_t)n,
            shortened > 0U && host[shortened] == '.' ? &first : &dns);
    mbedtls_asn1_sequence client = usageOf(MBEDTLS_OID_CLIENT_AUTH, MBEDTLS_OID_SIZE(MBEDTLS_OID_CLIENT_AUTH), NULL);
    mbedtls_asn1_sequence usages = usageOf(MBEDTLS_OID_SERVER_AUTH, MBEDTLS_OID_SIZE(MBEDTLS_OID_SERVER_AUTH), &client);
    const char *owner = "O=" ORGANIZATION ",CN=" APPLICATION_NAME;

    mbedtls_x509write_crt_set_md_alg(c, MBEDTLS_MD_SHA256);
    mbedtls_x509write_crt_set_subject_key(c, key);
    mbedtls_x509write_crt_set_issuer_key(c, key);               /* signed by itself */
    if (mbedtls_x509write_crt_set_serial_raw(c, serial, sizeof serial) != 0
            || mbedtls_x509write_crt_set_validity(c, from, to) != 0
            || mbedtls_x509write_crt_set_subject_name(c, owner) != 0
            || mbedtls_x509write_crt_set_issuer_name(c, owner) != 0
            || mbedtls_x509write_crt_set_basic_constraints(c, 0, -1) != 0
            || mbedtls_x509write_crt_set_key_usage(c, MBEDTLS_X509_KU_DIGITAL_SIGNATURE | MBEDTLS_X509_KU_NON_REPUDIATION
                    | MBEDTLS_X509_KU_KEY_ENCIPHERMENT | MBEDTLS_X509_KU_DATA_ENCIPHERMENT | MBEDTLS_X509_KU_KEY_CERT_SIGN) != 0
            || mbedtls_x509write_crt_set_ext_key_usage(c, &usages) != 0
            || mbedtls_x509write_crt_set_subject_alternative_name(c, &names) != 0
            || mbedtls_x509write_crt_set_subject_key_identifier(c) != 0
            || mbedtls_x509write_crt_set_authority_key_identifier(c) != 0) {
        return 0U;
    }
    int written = mbedtls_x509write_crt_der(c, der, size);
    return written > 0 ? (size_t)written : 0U;
}

static bool newKey(mbedtls_svc_key_id_t *id) {
    psa_key_attributes_t wanted = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&wanted, PSA_KEY_TYPE_RSA_KEY_PAIR);
    psa_set_key_bits(&wanted, KEY_BITS);
    psa_set_key_usage_flags(&wanted, PSA_KEY_USAGE_SIGN_HASH | PSA_KEY_USAGE_EXPORT);
    psa_set_key_algorithm(&wanted, PSA_ALG_RSA_PKCS1V15_SIGN(PSA_ALG_SHA_256));
    return psa_generate_key(&wanted, id) == PSA_SUCCESS;
}

const char *makeIdentity(const char *folder, const char *host, time_t now) {
    uint8_t der[CERTIFICATE_MAX];
    char pem[4096];
    mbedtls_svc_key_id_t id = MBEDTLS_SVC_KEY_ID_INIT;
    mbedtls_pk_context key;
    mbedtls_x509write_cert certificate;
    const char *mistake = NULL;

    if (hasIdentity(folder)) {
        return "there is a certificate or a key already";
    }
    if (now < YEAR_2026) {
        return "the clock of this computer is not set";
    }
    if (psa_crypto_init() != PSA_SUCCESS) {
        return "no cryptography, or no random numbers";
    }
    mbedtls_pk_init(&key);
    mbedtls_x509write_crt_init(&certificate);
    if (!newKey(&id) || mbedtls_pk_copy_from_psa(id, &key) != 0
            || mbedtls_pk_write_key_pem(&key, (unsigned char *)pem, sizeof pem) != 0) {
        mistake = "no key could be made";
    } else {
        size_t n = sign(&certificate, &key, host, now, der, sizeof der);
        mistake = n == 0U ? "the certificate could not be signed" : writeBoth(folder, der + sizeof der - n, n, pem);
    }
    mbedtls_platform_zeroize(pem, sizeof pem);
    mbedtls_x509write_crt_free(&certificate);
    mbedtls_pk_free(&key);
    psa_destroy_key(id);
    return mistake;
}
