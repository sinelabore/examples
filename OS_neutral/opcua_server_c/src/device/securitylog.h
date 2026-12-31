/*
 * What happens with logins and rights. To adapt the server, replace securitylog.c: write the events to
 * a file, to syslog, to the memory of the device, show them on its display; nothing else.
 */
#ifndef SECURITYLOG_H
#define SECURITYLOG_H

#include <stdint.h>

typedef enum {
    LOGIN_ACCEPTED,             /* also when the user of a session changes */
    LOGIN_WRONG,                /* unknown name or wrong password */
    LOGIN_UNREADABLE,           /* a password not encrypted for this server and session, perhaps a recorded one */
    LOGIN_CLEAR_TEXT,           /* a password in clear text or encrypted in another way; nobody looked at it */
    LOGIN_LOCKED,               /* not looked at: too many wrong ones before */
    LOGIN_MISSING,              /* wanted in without a name, or with another kind of token */
    SESSION_REFUSED,            /* the login was right, but the session belongs to another user or connection */
    SESSION_ENDED,              /* closed by the client, or after its timeout */
    WRITE_REFUSED,              /* the user has no right to write */
    CLIENT_ACCEPTED,            /* an encrypted connection with a certificate that is not in the folder trusted; name: its URI */
    CLIENT_REFUSED,             /* an encrypted connection with a certificate that is not trusted or not valid; name: its URI */
    MESSAGE_REFUSED,            /* a message on an encrypted connection that was not encrypted or signed correctly */
    SECURITY_EVENT_COUNT
} SECURITY_EVENT_T;

typedef struct {
    SECURITY_EVENT_T event;
    uint32_t session;           /* its number; 0: none yet */
    uint32_t user;              /* of userhandling.h, as logged in; NOBODY: not logged in */
    const uint8_t *name;        /* as the client sent it with a login: any bytes, not ended by a 0; else NULL */
    uint32_t nameLength;
    uint32_t node;              /* the id of the node with WRITE_REFUSED, in the namespace of the device; else 0 */
} SECURITY_RECORD_T;

/* Called with every event. It must not wait, and must copy what it keeps. A client can cause any
 * number of events: limit them before writing to a flash memory. There is no password in them, but
 * people do type their password in the field for the name. */
void onSecurityEvent(const SECURITY_RECORD_T *r);

/* Called when acceptClient() of clienthandling.h refused a client, before CLIENT_REFUSED. It must not
 * wait either.
 * uri: the name of the client, as it says itself. fingerprint: SHA-1 of the certificate, 40 hex digits;
 * the client shows the same. file: where the certificate was put, NULL if there was no room for it.
 * trusted: the folder to which the file has to be moved. */
void onUnknownClient(const char *uri, const char *fingerprint, const char *file, const char *trusted);

#endif
