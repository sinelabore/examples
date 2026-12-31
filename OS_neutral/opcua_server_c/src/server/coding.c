#include "coding.h"

#include <string.h>

#include "certificate.h"
#include "connection.h"
#include "device.h"
#include "userhandling.h"
#include "ids.h"

#define URL_MAX 4096U

/* ------------------------------------------------------------ reading */

/* The next n bytes, or NULL if there are not so many. */
static const uint8_t *take(BUFFER_T *b, uint32_t n) {
    const uint8_t *p = b->bytes + b->at;
    if (b->bad || n > b->size - b->at) {
        b->bad = true;
        return NULL;
    }
    b->at += n;
    return p;
}

uint8_t getU8(BUFFER_T *b) {
    const uint8_t *p = take(b, 1U);
    return p != NULL ? p[0] : 0U;
}

uint16_t getU16(BUFFER_T *b) {
    const uint8_t *p = take(b, 2U);
    return p != NULL ? (uint16_t)(p[0] | (p[1] << 8)) : 0U;
}

uint32_t getU32(BUFFER_T *b) {
    const uint8_t *p = take(b, 4U);
    return p != NULL ? (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24 : 0U;
}

uint64_t getU64(BUFFER_T *b) {
    uint64_t low = getU32(b);
    return low | (uint64_t)getU32(b) << 32;
}

/* A wrong number of elements ends with the message. */
uint32_t getCount(BUFFER_T *b) {
    uint32_t n = getU32(b);
    return n != UINT32_MAX ? n : 0U;
}

/* A string: its bytes and their number; a null string has none. */
const uint8_t *getString(BUFFER_T *b, uint32_t *length) {
    uint32_t n = getU32(b);
    if (n == UINT32_MAX) {
        n = 0U;
    }
    const uint8_t *p = take(b, n);      /* other negative lengths are too long for every buffer */
    *length = p != NULL ? n : 0U;
    return p;
}

void skipString(BUFFER_T *b) {
    uint32_t length;
    (void)getString(b, &length);
}

bool isType(const BUFFER_T *b, const char *type) {
    return memcmp(b->bytes, type, 3U) == 0;
}

bool isKnownType(const BUFFER_T *b) {
    uint8_t chunk = b->bytes[3];
    if (isType(b, "MSG")) {
        return chunk == 'F' || chunk == 'C' || chunk == 'A';
    }
    return chunk == 'F' && (isType(b, "HEL") || isType(b, "OPN") || isType(b, "CLO"));
}

bool getEndpointUrl(BUFFER_T *b) {
    static const char scheme[] = "opc.tcp://";
    uint32_t length;
    const uint8_t *url = getString(b, &length);
    return url != NULL && length < URL_MAX && length > sizeof scheme - 1U
            && memcmp(url, scheme, sizeof scheme - 1U) == 0;
}

void takeClientUrl(BUFFER_T *b) {
    uint32_t length;
    const uint8_t *url = getString(b, &length);
    noteClientUrl(url, url != NULL ? length : 0U);
}

static bool isSame(const uint8_t *bytes, uint32_t n, const char *text) {
    return bytes != NULL && n == strlen(text) && memcmp(bytes, text, n) == 0;
}

void getSecurityHeader(BUFFER_T *b, SECURITY_HEADER_T *h) {
    uint32_t n;
    const uint8_t *uri = getString(b, &n);
    h->policy = isSame(uri, n, SECURITY_POLICY_NONE) ? POLICY_NONE : isSame(uri, n, SECURITY_POLICY_ENCRYPTED) ? POLICY_ENCRYPTED : POLICY_OTHER;
    h->certificate = getString(b, &h->certificateLength);
    h->thumb = getString(b, &h->thumbLength);
}

/* A NodeId (5.2.2.9). */
NODE_ID_T getNodeId(BUFFER_T *b) {
    NODE_ID_T n = { 0U, 0U, true };
    switch (getU8(b)) {
    case 0U:                    /* two bytes */
        n.id = getU8(b);
        break;
    case 1U:                    /* four bytes */
        n.space = getU8(b);
        n.id = getU16(b);
        break;
    case 2U:                    /* number */
        n.space = getU16(b);
        n.id = getU32(b);
        break;
    case 3U:                    /* string, byte string */
    case 5U:
        n.space = getU16(b);
        n.number = false;
        skipString(b);
        break;
    case 4U:                    /* GUID */
        n.space = getU16(b);
        n.number = false;
        (void)take(b, 16U);
        break;
    default:
        b->bad = true;
        break;
    }
    return n;
}

/* The same with two bits in the first byte: the namespace as text, the number of a server. */
void skipExpandedNodeId(BUFFER_T *b) {
    uint32_t start = b->at;
    uint8_t form = getU8(b);
    if (b->bad) {
        return;
    }
    b->at = start;
    b->bytes[start] = form & 0x3FU;     /* as a NodeId */
    (void)getNodeId(b);
    b->bytes[start] = form;             /* a Write is read twice */
    if ((form & 0x80U) != 0U) {
        skipString(b);
    }
    if ((form & 0x40U) != 0U) {
        (void)getU32(b);
    }
}

/* Only a number in namespace 0 names a type of the specification. */
uint32_t getTypeId(BUFFER_T *b) {
    NODE_ID_T n = getNodeId(b);
    return n.number && n.space == 0U && !b->bad ? n.id : 0U;
}

/* An ExtensionObject (5.2.2.15): its type, a number in namespace 0 or else 0. Skips the body. */
uint32_t getExtensionObject(BUFFER_T *b) {
    uint32_t type = getTypeId(b);
    uint8_t body = getU8(b);
    if (body == 1U || body == 2U) {
        skipString(b);
    } else if (body != 0U) {
        b->bad = true;
    }
    return type;
}

uint32_t getRequestHeader(BUFFER_T *b, uint32_t *token, uint32_t *patience) {
    uint32_t handle;
    *token = getTypeId(b);      /* the authentication token */
    (void)take(b, 8U);          /* the client's time */
    handle = getU32(b);
    (void)getU32(b);            /* diagnostics wanted: there are none */
    skipString(b);              /* audit entry */
    *patience = getU32(b);
    (void)getExtensionObject(b);        /* the additional header */
    return handle;
}

double getDouble(BUFFER_T *b) {
    uint64_t bits = getU64(b);
    double value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

uint32_t getDuration(BUFFER_T *b) {
    double ms = getDouble(b);
    if (!(ms > 0.0)) {          /* also what is not a number */
        return 0U;
    }
    return ms < 4294967295.0 ? (uint32_t)ms : UINT32_MAX;
}

void skipBytes(BUFFER_T *b, uint32_t n) {
    (void)take(b, n);
}

void skipNodeIds(BUFFER_T *b, uint32_t n) {
    for (; n > 0U && !b->bad; n--) {
        (void)getNodeId(b);
    }
}

void skipStrings(BUFFER_T *b) {
    for (uint32_t n = getCount(b); n > 0U && !b->bad; n--) {
        skipString(b);
    }
}

void skipCertificates(BUFFER_T *b) {
    for (uint32_t n = getCount(b); n > 0U && !b->bad; n--) {
        skipString(b);          /* data and signature */
        skipString(b);
    }
}

void skipText(BUFFER_T *b) {
    uint8_t parts = getU8(b);   /* which of language and text are there? */
    if ((parts & 1U) != 0U) {
        skipString(b);
    }
    if ((parts & 2U) != 0U) {
        skipString(b);
    }
}

void skipApplicationDescription(BUFFER_T *b) {
    skipString(b);              /* application URI, product URI */
    skipString(b);
    skipText(b);                /* the name */
    (void)getU32(b);            /* client or server */
    skipString(b);              /* gateway, discovery profile, discovery URLs */
    skipString(b);
    skipStrings(b);
}

static bool isListed(BUFFER_T *b, const char *text) {
    uint32_t n = getCount(b);
    bool ours = n == 0U;
    for (; n > 0U && !b->bad; n--) {
        uint32_t length;
        const uint8_t *uri = getString(b, &length);
        if (uri != NULL && length == strlen(text) && memcmp(uri, text, length) == 0) {
            ours = true;
        }
    }
    return ours;
}

bool getProfileUris(BUFFER_T *b) {
    return isListed(b, TRANSPORT_PROFILE);
}

bool getServerUris(BUFFER_T *b) {
    return isListed(b, applicationUri());
}

/* A string that is never NULL: in a user token this would mean anonymous. */
static const uint8_t *getSecret(BUFFER_T *b, uint32_t *length) {
    static const uint8_t none[1] = { 0U };
    const uint8_t *p = getString(b, length);
    return p != NULL ? p : none;
}

void getClient(BUFFER_T *b, CLIENT_T *c) {
    uint32_t start = b->at;
    c->uri = getString(b, &c->uriLength);
    b->at = b->bad ? b->at : start;
    skipApplicationDescription(b);
    skipString(b);              /* server URI: no longer used */
    takeClientUrl(b);
    skipString(b);              /* name of the session */
    c->nonce = getString(b, &c->nonceLength);
    c->certificate = getString(b, &c->certificateLength);
}

void getSignature(BUFFER_T *b, SIGNATURE_T *s) {
    s->algorithm = getSecret(b, &s->algorithmLength);
    s->bytes = getSecret(b, &s->length);
}

void getUserToken(BUFFER_T *b, USER_TOKEN_T *t) {
    uint32_t start = b->at, n;
    uint32_t type = getTypeId(b);
    uint32_t idEnd = b->at;
    uint8_t body = getU8(b);
    if (type == USER_NAME_TOKEN && body == 1U) {
        uint32_t size = getU32(b), first = b->at;
        skipString(b);          /* the name of the way to log in: there is only one with a user */
        t->name = getSecret(b, &t->nameLength);
        t->secret = getSecret(b, &t->secretLength);
        const uint8_t *algorithm = getSecret(b, &n);
        b->bad = b->bad || b->at - first != size;
        t->kind = isSame(algorithm, n, PASSWORD_ALGORITHM) ? TOKEN_USER : TOKEN_UNREADABLE;
        return;
    }
    b->at = b->bad ? b->at : start;
    (void)getExtensionObject(b);
    /* no token at all is a null NodeId in two bytes, and no body */
    bool none = type == 0U && idEnd - start == 2U && body == 0U;
    t->kind = none || type == ANONYMOUS_TOKEN ? TOKEN_ANONYMOUS : TOKEN_OTHER;
}

void forgetSecret(SECRET_T *s) {
    volatile uint8_t *p = s->bytes;     /* volatile: the compiler must not leave it out */
    for (uint32_t i = 0U; i < SECRET_MAX; i++) {
        p[i] = 0U;
    }
    s->length = 0U;
}

bool takePassword(SECRET_T *s, const NONCE_T *nonce) {
    const uint8_t *b = s->bytes;
    uint32_t n = s->length < 4U ? 0U : (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
    bool ok = n >= NONCE_SIZE && n <= NONCE_SIZE + PASSWORD_MAX && n <= s->length - 4U;
    uint32_t password = ok ? n - NONCE_SIZE : 0U;
    ok = ok && memcmp(b + 4U + password, nonce->bytes, NONCE_SIZE) == 0;
    for (uint32_t i = 4U + n; ok && i < s->length; i++) {
        ok = b[i] == 0U;
    }
    if (!ok) {
        forgetSecret(s);
        return false;
    }
    memmove(s->bytes, s->bytes + 4U, password);
    s->length = password;
    return true;
}

bool getView(BUFFER_T *b) {
    NODE_ID_T n = getNodeId(b);
    (void)take(b, 12U);         /* its time and version */
    return n.number && n.space == 0U && n.id == 0U;
}

bool getRange(BUFFER_T *b) {
    uint32_t length;
    (void)getString(b, &length);
    return length > 0U;
}

void skipQualifiedName(BUFFER_T *b) {
    (void)getU16(b);
    skipString(b);
}

uint32_t getPoint(BUFFER_T *b) {
    uint32_t length;
    const uint8_t *p = getString(b, &length);
    return p != NULL && length == 4U ? (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24 : 0U;
}

/* ------------------------------------------------------------ writing */

void putBytes(BUFFER_T *b, const void *bytes, uint32_t n) {
    if (n <= BUFFER_SIZE - b->count) {
        memcpy(b->bytes + b->count, bytes, n);
        b->count += n;
    } else {
        b->bad = true;
    }
}

void putU8(BUFFER_T *b, uint8_t value) {
    putBytes(b, &value, 1U);
}

void putU32(BUFFER_T *b, uint32_t value) {
    uint8_t p[4] = { (uint8_t)value, (uint8_t)(value >> 8), (uint8_t)(value >> 16), (uint8_t)(value >> 24) };
    putBytes(b, p, 4U);
}

void putU16(BUFFER_T *b, uint16_t value) {
    uint8_t p[2] = { (uint8_t)value, (uint8_t)(value >> 8) };
    putBytes(b, p, 2U);
}

void putU64(BUFFER_T *b, uint64_t value) {
    putU32(b, (uint32_t)value);
    putU32(b, (uint32_t)(value >> 32));
}

void putDouble(BUFFER_T *b, double value) {
    uint64_t bits;
    memcpy(&bits, &value, sizeof bits);
    putU64(b, bits);
}

void setU32(BUFFER_T *b, uint32_t at, uint32_t value) {
    uint32_t end = b->count;
    b->count = at;
    putU32(b, value);
    b->count = end;
}

void insertU32(BUFFER_T *b, uint32_t at, uint32_t value) {
    uint32_t end = b->count;
    putU32(b, 0U);              /* the room for it */
    if (b->count == end + 4U) {
        memmove(b->bytes + at + 4U, b->bytes + at, end - at);
        setU32(b, at, value);
    }
}

void beginMessage(BUFFER_T *b, const char *type) {
    b->bad = false;
    b->count = 0U;
    putBytes(b, type, 3U);
    putU8(b, 'F');
    putU32(b, 0U);
}

void endMessage(BUFFER_T *b) {
    setU32(b, 4U, b->count);
}

void putString(BUFFER_T *b, const char *text) {
    uint32_t length = (uint32_t)strlen(text);
    putU32(b, length);
    putBytes(b, text, length);
}

void putNullString(BUFFER_T *b) {
    putU32(b, UINT32_MAX);
}

void putText(BUFFER_T *b, const char *text) {
    putU8(b, 2U);               /* only the text is there */
    putString(b, text);
}

uint32_t beginStructure(BUFFER_T *b, uint32_t encoding) {
    uint32_t start;
    putTypeId(b, encoding);
    putU8(b, 1U);               /* a binary body */
    start = b->count;
    putU32(b, 0U);
    return start;
}

void endStructure(BUFFER_T *b, uint32_t start) {
    if (!b->bad) {
        setU32(b, start, b->count - start - 4U);
    }
}

void putTypeId(BUFFER_T *b, uint32_t id) {
    putU8(b, 1U);               /* the four byte form: namespace 0 and 16 bits */
    putU8(b, 0U);
    putU8(b, (uint8_t)id);
    putU8(b, (uint8_t)(id >> 8));
}

void putNodeId(BUFFER_T *b, uint16_t space, uint32_t id) {
    if (space < 256U && id < 65536U) {
        putU8(b, 1U);           /* the short form: four bytes */
        putU8(b, (uint8_t)space);
        putU16(b, (uint16_t)id);
    } else {
        putU8(b, 2U);
        putU16(b, space);
        putU32(b, id);
    }
}

void putDuration(BUFFER_T *b, uint32_t ms) {
    putDouble(b, ms);
}

void newNonce(NONCE_T *n) {
    randomBytes(n->bytes, NONCE_SIZE);
}

void putNonce(BUFFER_T *b, const NONCE_T *n) {
    putU32(b, NONCE_SIZE);
    putBytes(b, n->bytes, NONCE_SIZE);
}

void copyNodeIds(BUFFER_T *from, BUFFER_T *to, uint32_t n) {
    for (; n > 0U && !from->bad; n--) {
        uint32_t start = from->at;
        (void)getNodeId(from);
        putBytes(to, from->bytes + start, from->at - start);
    }
}

void putServer(BUFFER_T *b) {
    putString(b, applicationUri());
    putString(b, PRODUCT_URI);
    putText(b, APPLICATION_NAME);
    putU32(b, 0U);                      /* it is a server */
    putNullString(b);                   /* no gateway, no discovery profile */
    putNullString(b);
    putU32(b, 1U);
    putString(b, serverUrl());
}

/* A UserTokenPolicy. */
static void putWayIn(BUFFER_T *b, const char *name, uint32_t type, const char *policy) {
    putString(b, name);
    putU32(b, type);
    putNullString(b);                   /* no issued token, no issuer */
    putNullString(b);
    putString(b, policy);
}

void putEndpoints(BUFFER_T *b, bool withCertificate) {
    putU32(b, 1U);
    putString(b, serverUrl());
    putServer(b);
    if (withCertificate) {
        putCertificate(b);
    } else {
        putNullString(b);
    }
    putU32(b, isEncryptionRequired() ? 3U : 1U);        /* the mode: SignAndEncrypt or None */
    putString(b, isEncryptionRequired() ? SECURITY_POLICY_ENCRYPTED : SECURITY_POLICY_NONE);
    bool anonymous = findUser(NULL, 0U, NULL, 0U) != NOBODY;
    putU32(b, anonymous ? 2U : 1U);     /* the ways to log in */
    putWayIn(b, "username", 1U, SECURITY_POLICY_ENCRYPTED);
    if (anonymous) {
        putWayIn(b, "anonymous", 0U, SECURITY_POLICY_NONE);
    }
    putString(b, TRANSPORT_PROFILE);
    putU8(b, isEncryptionRequired() ? 1U : 0U);         /* the security level: 0 is none */
}

void putNow(BUFFER_T *b) {
    putU64(b, utcTime());
}

void putResponseHeader(BUFFER_T *b, uint32_t handle, uint32_t result) {
    putNow(b);
    putU32(b, handle);
    putU32(b, result);
    putU8(b, 0U);               /* no diagnostics */
    putNullString(b);           /* no string table: an array has its length like a string */
    putU8(b, 0U);               /* no additional header: a null NodeId in two bytes, no body */
    putU8(b, 0U);
    putU8(b, 0U);
}

uint32_t nextSequence(uint32_t *last) {
    *last = *last >= 4294966271U ? 1U : *last + 1U;
    return *last;
}
