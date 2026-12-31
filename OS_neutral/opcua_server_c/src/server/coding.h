/*
 * OPC UA binary encoding (OPC 10000-6, 5.2): the values of the messages.
 * Numbers have their low byte first; a string is its length (Int32, -1: null) and its bytes.
 */
#ifndef CODING_H
#define CODING_H

#include <stdbool.h>
#include <stdint.h>

#define BUFFER_SIZE 8192U       /* one chunk; 8192 is the least a server without ECC must take */
#define SECURITY_POLICY_NONE "http://opcfoundation.org/UA/SecurityPolicy#None"
/* How a password is encrypted, and a whole connection: RSA with OAEP, the padding with SHA-1. */
#define SECURITY_POLICY_ENCRYPTED "http://opcfoundation.org/UA/SecurityPolicy#Basic256Sha256"
#define SIGNATURE_ALGORITHM "http://www.w3.org/2001/04/xmldsig-more#rsa-sha256"
#define PASSWORD_ALGORITHM "http://www.w3.org/2001/04/xmlenc#rsa-oaep"
#define TRANSPORT_PROFILE "http://opcfoundation.org/UA-Profile/Transport/uatcp-uasc-uabinary"

typedef struct {
    uint8_t bytes[BUFFER_SIZE];
    uint32_t count;             /* bytes received so far, or written so far */
    uint32_t size;              /* reading: the bytes of the message */
    uint32_t at;                /* reading: the next byte */
    bool bad;                   /* reading: the message ended too early or makes no sense; writing:
                                 * something did not fit */
} BUFFER_T;

typedef struct {
    uint16_t space;
    uint32_t id;
    bool number;                /* false: a string, GUID or byte string, which no node here has */
} NODE_ID_T;

/* How an OpenSecureChannel is secured. All pointers into a message are good until the next one. */
typedef enum { POLICY_NONE, POLICY_ENCRYPTED, POLICY_OTHER } POLICY_T;
typedef struct {
    POLICY_T policy;
    const uint8_t *certificate; /* of the sender; perhaps followed by those of its CAs */
    uint32_t certificateLength;
    const uint8_t *thumb;       /* of the receiver's certificate */
    uint32_t thumbLength;
} SECURITY_HEADER_T;

/* The client that creates a session. */
typedef struct {
    const uint8_t *uri;
    uint32_t uriLength;
    const uint8_t *nonce;
    uint32_t nonceLength;
    const uint8_t *certificate;
    uint32_t certificateLength;
} CLIENT_T;

typedef struct {
    const uint8_t *algorithm;
    uint32_t algorithmLength;
    const uint8_t *bytes;
    uint32_t length;
} SIGNATURE_T;

/* Who wants to use a session. */
typedef enum { TOKEN_OTHER, TOKEN_ANONYMOUS, TOKEN_USER, TOKEN_UNREADABLE } TOKEN_KIND_T;
typedef struct {
    TOKEN_KIND_T kind;          /* TOKEN_UNREADABLE: a user, but the password is in clear text or
                                 * encrypted in another way */
    const uint8_t *name;        /* these stay in the message; NULL if anonymous */
    uint32_t nameLength;
    const uint8_t *secret;      /* the encrypted password */
    uint32_t secretLength;
} USER_TOKEN_T;

/* A random number for the client, which it sends back with its password: so what somebody else has
 * recorded cannot be used again. */
#define NONCE_SIZE 32U
typedef struct { uint8_t bytes[NONCE_SIZE]; } NONCE_T;

/* What was encrypted: its length, the password, the nonce, perhaps zeros (part 4, 7.40.2.2). */
#define SECRET_MAX 512U         /* a block of the longest key, 4096 bits */
#define PASSWORD_MAX 64U        /* bytes; more is not allowed in this format */
typedef struct {
    uint8_t bytes[SECRET_MAX];
    uint32_t length;
} SECRET_T;
/* Leaves only the password. false, and nothing is left: another format, or not this nonce. */
bool takePassword(SECRET_T *s, const NONCE_T *nonce);
void forgetSecret(SECRET_T *s);

/* Reading. After a failure bad is set, and every further value is 0. */
bool isKnownType(const BUFFER_T *b);            /* the first four bytes: HELF, OPNF, CLOF, MSG and F, C or A */
bool isType(const BUFFER_T *b, const char *type);
uint8_t getU8(BUFFER_T *b);
uint16_t getU16(BUFFER_T *b);
uint32_t getU32(BUFFER_T *b);
uint64_t getU64(BUFFER_T *b);
double getDouble(BUFFER_T *b);
NODE_ID_T getNodeId(BUFFER_T *b);
void skipExpandedNodeId(BUFFER_T *b);
uint32_t getCount(BUFFER_T *b);                 /* the elements of an array; a null array has none */
uint32_t getExtensionObject(BUFFER_T *b);       /* its type; skips the body */
void skipText(BUFFER_T *b);                     /* a LocalizedText */
const uint8_t *getString(BUFFER_T *b, uint32_t *length);     /* the bytes stay in the message */
void skipString(BUFFER_T *b);
bool getEndpointUrl(BUFFER_T *b);               /* false: not opc.tcp, or too long */
void takeClientUrl(BUFFER_T *b);                /* for the reply, which names the server in the same way */
void getSecurityHeader(BUFFER_T *b, SECURITY_HEADER_T *h);
uint32_t getTypeId(BUFFER_T *b);                /* the number of a NodeId in namespace 0; else 0 */
/* Returns the request handle. The token is 0 if it is null or not one of ours; patience is how long
 * the client waits for the reply in ms, 0: for ever. */
uint32_t getRequestHeader(BUFFER_T *b, uint32_t *token, uint32_t *patience);
uint32_t getDuration(BUFFER_T *b);              /* a Double, as whole milliseconds; not below 0 */
void skipBytes(BUFFER_T *b, uint32_t n);
void skipNodeIds(BUFFER_T *b, uint32_t n);
void skipStrings(BUFFER_T *b);                  /* an array of strings */
void skipCertificates(BUFFER_T *b);             /* an array of SignedSoftwareCertificate */
void skipApplicationDescription(BUFFER_T *b);
bool getProfileUris(BUFFER_T *b);               /* true: ours is in the array, or it is empty */
bool getServerUris(BUFFER_T *b);                /* the same */
void getClient(BUFFER_T *b, CLIENT_T *c);         /* the first part of CreateSession, up to the certificate */
void getSignature(BUFFER_T *b, SIGNATURE_T *s);
void getUserToken(BUFFER_T *b, USER_TOKEN_T *t);
bool getView(BUFFER_T *b);                      /* a ViewDescription; true: none, all nodes */
bool getRange(BUFFER_T *b);                     /* an index range; true: there is one */
void skipQualifiedName(BUFFER_T *b);
uint32_t getPoint(BUFFER_T *b);                 /* a continuation point; 0: not one of ours */

/* Writing. A value that does not fit is dropped and sets bad. */
void beginMessage(BUFFER_T *b, const char *type);
void endMessage(BUFFER_T *b);                   /* fills in the size */
void putBytes(BUFFER_T *b, const void *bytes, uint32_t n);
void putU8(BUFFER_T *b, uint8_t value);
void putU16(BUFFER_T *b, uint16_t value);
void putU32(BUFFER_T *b, uint32_t value);
void putU64(BUFFER_T *b, uint64_t value);
void putDouble(BUFFER_T *b, double value);
void setU32(BUFFER_T *b, uint32_t at, uint32_t value);      /* over what is there */
void insertU32(BUFFER_T *b, uint32_t at, uint32_t value);
void putString(BUFFER_T *b, const char *text);
void putNullString(BUFFER_T *b);
void putText(BUFFER_T *b, const char *text);    /* a LocalizedText without a language */
uint32_t beginStructure(BUFFER_T *b, uint32_t encoding);    /* an ExtensionObject; the result is for */
void endStructure(BUFFER_T *b, uint32_t start);             /* the end, which fills in the length */
void putTypeId(BUFFER_T *b, uint32_t id);
void putNodeId(BUFFER_T *b, uint16_t space, uint32_t id);
void putDuration(BUFFER_T *b, uint32_t ms);     /* as Double */
void newNonce(NONCE_T *n);
void putNonce(BUFFER_T *b, const NONCE_T *n);
void copyNodeIds(BUFFER_T *from, BUFFER_T *to, uint32_t n);  /* as they are, of every kind */
void putServer(BUFFER_T *b);                    /* the ApplicationDescription of this server */
/* The array with the one endpoint of the server, with or without its certificate. */
void putEndpoints(BUFFER_T *b, bool withCertificate);
void putNow(BUFFER_T *b);                       /* the time as DateTime */
void putResponseHeader(BUFFER_T *b, uint32_t handle, uint32_t result);

/* Counts the server's own sequence numbers; after 4294966271 it begins again at 1. */
uint32_t nextSequence(uint32_t *last);

#endif
