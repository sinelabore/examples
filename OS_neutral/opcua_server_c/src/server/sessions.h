/*
 * The sessions of the server. Each has its own instance of the machine session of the model.
 * A session does not belong to a connection: it outlives one, and a client may take it to a
 * new channel with ActivateSession.
 */
#ifndef SESSIONS_H
#define SESSIONS_H

#include <stdbool.h>
#include <stdint.h>

#include "securitylog.h"
#include "session_ext.h"
#include "session.h"

#define SESSION_MAX 3U          /* a server has one channel more than sessions (part 4, 5.7.2.1) */
#define SESSION_TIMERS (SESSION_MAX * SESSION_TM_COUNT)

void startSessions(TS_SERVICE_T *timers);
void dispatchSession(SESSION_INSTANCEDATA_T *s, SESSION_EVENT_T event);
void timeoutSessions(const TS_TIMEOUT_T *expired, uint16_t n);  /* those tsPoll() has returned */

/* A session in the state Free, with a new number. If all are taken, the oldest one that was never
 * activated is given up; NULL if there is none. */
SESSION_INSTANCEDATA_T *placeForSession(void);
SESSION_INSTANCEDATA_T *findSession(uint32_t token);    /* NULL: no session has this token */
bool hasSession(uint32_t channel);                      /* does any session belong to this channel? */
uint32_t userOf(uint32_t token);                        /* NOBODY without a session */
uint32_t newSessionToken(void);                         /* random; not 0, not in use */
uint32_t limitTimeout(uint32_t wanted);
uint32_t newPoint(void);                                /* the number of a continuation point; not 0 */

/* Against guessing passwords: after five wrong ones no other is looked at, right or wrong, and every
 * ten seconds one more attempt is free again. */
bool isLoginLocked(void);

/* These tell securitylog.c what has happened. Those that refuse give back the status to answer with. */
void logLogin(const SESSION_INSTANCEDATA_T *s, const USER_TOKEN_T *t, SECURITY_EVENT_T event);
void logEnd(const SESSION_INSTANCEDATA_T *s);           /* only of a session somebody was logged in to */
uint32_t refuseLogin(const SESSION_INSTANCEDATA_T *s, const USER_TOKEN_T *t, SECURITY_EVENT_T event, uint32_t status);  /* counts the wrong ones */
uint32_t refuseWrite(const SESSION_INSTANCEDATA_T *s, uint32_t node);

#endif
