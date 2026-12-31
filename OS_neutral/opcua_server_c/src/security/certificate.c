#include "certificate.h"

#include <stdio.h>
#include <string.h>

#include "device.h"


static uint8_t certificate[CERTIFICATE_MAX];
static uint32_t certificateSize;        /* 0: there is none */
static char uri[URI_MAX + 1U];
static bool encryptionRequired;

/* ------------------------------------------------------------ DER: tag, length, content */

enum { OBJECT_ID = 0x06, OCTETS = 0x04, SEQUENCE = 0x30, EXTENSIONS = 0xA3, URI_NAME = 0x86 };

typedef struct {
    const uint8_t *at;
    uint32_t left;
} DER_T;

/* Takes the next element; false at the end, or if it is damaged. */
static bool next(DER_T *in, uint8_t *tag, DER_T *content) {
    uint32_t head = 2U, length;
    if (in->left < head) {
        return false;
    }
    *tag = in->at[0];
    length = in->at[1];
    if (length > 0x80U) {               /* the length has bytes of its own, here at most two */
        uint32_t bytes = length - 0x80U;
        if (bytes > 2U || in->left < head + bytes) {
            return false;
        }
        length = bytes == 1U ? in->at[2] : (uint32_t)in->at[2] << 8 | in->at[3];
        head += bytes;
    } else if (length == 0x80U) {
        return false;                   /* an open end is not DER */
    }
    if (length > in->left - head) {
        return false;
    }
    *content = (DER_T){ in->at + head, length };
    in->at += head + length;
    in->left -= head + length;
    return true;
}

/* The next element with this tag; those before it are left out. */
static bool find(DER_T *in, uint8_t wanted, DER_T *content) {
    uint8_t tag;
    while (next(in, &tag, content)) {
        if (tag == wanted) {
            return true;
        }
    }
    return false;
}

/* The other names of the owner: the extension subjectAltName, 2.5.29.17. */
static bool findNames(DER_T in, DER_T *names) {
    static const uint8_t wanted[] = { 0x55U, 0x1DU, 0x11U };
    DER_T whole, signed_, wrapped, list, extension, id, value;
    if (!find(&in, SEQUENCE, &whole) || in.left != 0U || !find(&whole, SEQUENCE, &signed_)
            || !find(&signed_, EXTENSIONS, &wrapped) || !find(&wrapped, SEQUENCE, &list)) {
        return false;
    }
    while (find(&list, SEQUENCE, &extension)) {
        if (find(&extension, OBJECT_ID, &id) && id.left == sizeof wanted && memcmp(id.at, wanted, sizeof wanted) == 0) {
            return find(&extension, OCTETS, &value) && find(&value, SEQUENCE, names);
        }
    }
    return false;
}

static bool isUri(const DER_T *text) {
    for (uint32_t i = 0U; i < text->left; i++) {
        if (text->at[i] <= 0x20U || text->at[i] >= 0x7FU) {
            return false;
        }
    }
    return text->left > 0U && text->left <= URI_MAX;
}

/* ------------------------------------------------------------ the certificate */

const char *uriOf(const uint8_t *der, uint32_t n, char *text) {
    DER_T names, found, another;
    if (n > CERTIFICATE_MAX) {
        return "is too long";
    }
    if (!findNames((DER_T){ der, n }, &names)) {
        return "is not a certificate in DER with a subjectAltName";
    }
    if (!find(&names, URI_NAME, &found) || !isUri(&found)) {
        return "names no application URI";
    }
    if (find(&names, URI_NAME, &another)) {
        return "names more than one URI";
    }
    memcpy(text, found.at, found.left);
    text[found.left] = '\0';
    return NULL;
}

uint32_t firstCertificate(const uint8_t *der, uint32_t n) {
    DER_T in = { der, n }, content;
    uint8_t tag;
    return next(&in, &tag, &content) && tag == SEQUENCE ? n - in.left : 0U;
}

const uint8_t *ownCertificate(uint32_t *n) {
    *n = certificateSize;
    return certificate;
}

void requireEncryption(void) {
    encryptionRequired = true;
}

bool isEncryptionRequired(void) {
    return encryptionRequired;
}

const char *useCertificate(const uint8_t *der, uint32_t n) {
    char text[URI_MAX + 1U] = "";
    const char *mistake = uriOf(der, n, text);
    if (mistake == NULL) {
        memcpy(uri, text, sizeof uri);
        memcpy(certificate, der, n);
        certificateSize = n;
    }
    return mistake;
}

const char *readCertificate(const char *file) {
    uint8_t der[CERTIFICATE_MAX + 1U];
    FILE *f = fopen(file, "rb");
    if (f == NULL) {
        return "cannot be opened";
    }
    size_t n = fread(der, 1U, sizeof der, f);
    bool failed = ferror(f) != 0;
    fclose(f);
    return failed ? "cannot be read" : useCertificate(der, (uint32_t)n);
}

bool hasCertificate(void) {
    return certificateSize != 0U;
}

const char *applicationUri(void) {
    return hasCertificate() ? uri : APPLICATION_URI;
}

void putCertificate(BUFFER_T *b) {
    if (hasCertificate()) {
        putU32(b, certificateSize);
        putBytes(b, certificate, certificateSize);
    } else {
        putNullString(b);
    }
}
