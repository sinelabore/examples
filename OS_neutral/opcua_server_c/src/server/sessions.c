#include "sessions.h"

#include <stddef.h>

#include "connection.h"
#include "ids.h"
#include "userhandling.h"

#define TIMEOUT_MIN 1000U
#define TIMEOUT_MAX 600000U     /* ten minutes: a client that is gone keeps its place so long */

static SESSION_INSTANCEDATA_T sessions[SESSION_MAX];
static uint32_t lastNumber;

#define WRONG_MAX 5U
#define WRONG_FORGOTTEN 10000U  /* ms, for each one */
static uint32_t wrongLogins, oneForgottenAt;

void startSessions(TS_SERVICE_T *timers) {
    static const SESSION_INSTANCEDATA_T fresh = SESSION_INSTANCEDATA_INIT;
    for (uint32_t i = 0U; i < SESSION_MAX; i++) {
        sessions[i] = fresh;
        sessionInitMachine(&sessions[i], (SESSION_INST_ID_T)i);
        sessions[i].timerService = timers;
        session(&sessions[i], SESSION_NO_MSG);
    }
}

void dispatchSession(SESSION_INSTANCEDATA_T *s, SESSION_EVENT_T event) {
    session(s, event);
}

bool isLoginLocked(void) {
    return wrongLogins >= WRONG_MAX;
}

static void countWrongLogin(void) {
    if (wrongLogins == 0U) {
        oneForgottenAt = clockMs() + WRONG_FORGOTTEN;
    }
    wrongLogins++;
}

void logLogin(const SESSION_INSTANCEDATA_T *s, const USER_TOKEN_T *t, SECURITY_EVENT_T event) {
    onSecurityEvent(&(SECURITY_RECORD_T){ .event = event, .session = s->number, .user = s->user,
        .name = t->name, .nameLength = t->nameLength });
}

void logEnd(const SESSION_INSTANCEDATA_T *s) {
    if (s->user != NOBODY) {
        onSecurityEvent(&(SECURITY_RECORD_T){ .event = SESSION_ENDED, .session = s->number, .user = s->user });
    }
}

uint32_t refuseLogin(const SESSION_INSTANCEDATA_T *s, const USER_TOKEN_T *t, SECURITY_EVENT_T event, uint32_t status) {
    if (event == LOGIN_WRONG || event == LOGIN_UNREADABLE) {
        countWrongLogin();
    }
    logLogin(s, t, event);
    return status;
}

uint32_t refuseWrite(const SESSION_INSTANCEDATA_T *s, uint32_t node) {
    onSecurityEvent(&(SECURITY_RECORD_T){ .event = WRITE_REFUSED, .session = s->number, .user = s->user, .node = node });
    return BadUserAccessDenied;
}

static void forgetWrongLogins(void) {
    while (wrongLogins > 0U && isOver(oneForgottenAt)) {
        wrongLogins--;
        oneForgottenAt += WRONG_FORGOTTEN;
    }
}

void timeoutSessions(const TS_TIMEOUT_T *expired, uint16_t n) {
    forgetWrongLogins();
    for (uint32_t s = 0U; s < SESSION_MAX; s++) {
        for (uint16_t i = 0U; i < n; i++) {
            if (expired[i].machine == &sessions[s]) {
                sessionSetTimeout(&sessions[s], expired[i].timerId);
            }
        }
        if (sessionTimeoutPending(&sessions[s]) != 0U) {
            session(&sessions[s], SESSION_NO_MSG);
        }
        cleanQueue(&sessions[s].requests, sessions[s].channel);
    }
}

SESSION_INSTANCEDATA_T *placeForSession(void) {
    SESSION_INSTANCEDATA_T *place = NULL;
    for (uint32_t i = 0U; i < SESSION_MAX && place == NULL; i++) {
        if (sessionIsInFree(&sessions[i])) {
            place = &sessions[i];
        }
    }
    if (place == NULL) {
        for (uint32_t i = 0U; i < SESSION_MAX; i++) {
            /* the numbers count up, so the smaller one is older */
            if (sessionIsInCreated(&sessions[i])
                    && (place == NULL || (int32_t)(sessions[i].number - place->number) < 0)) {
                place = &sessions[i];
            }
        }
        if (place != NULL) {
            session(place, evDiscard);
        }
    }
    if (place != NULL) {
        lastNumber++;
        place->number = lastNumber;
    }
    return place;
}

SESSION_INSTANCEDATA_T *findSession(uint32_t token) {
    for (uint32_t i = 0U; i < SESSION_MAX; i++) {
        if (!sessionIsInFree(&sessions[i]) && sessions[i].token == token) {
            return &sessions[i];
        }
    }
    return NULL;
}

bool hasSession(uint32_t channel) {
    for (uint32_t i = 0U; i < SESSION_MAX; i++) {
        if (!sessionIsInFree(&sessions[i]) && sessions[i].channel == channel) {
            return true;
        }
    }
    return false;
}

uint32_t userOf(uint32_t token) {
    const SESSION_INSTANCEDATA_T *s = findSession(token);
    return s != NULL ? s->user : NOBODY;
}

uint32_t newSessionToken(void) {
    uint32_t token;
    do {
        uint8_t b[4];
        randomBytes(b, sizeof b);
        token = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
    } while (token == 0U || findSession(token) != NULL);
    return token;
}

uint32_t newPoint(void) {
    static uint32_t last;
    last++;
    if (last == 0U) {
        last = 1U;
    }
    return last;
}

uint32_t limitTimeout(uint32_t wanted) {
    if (wanted == 0U || wanted > TIMEOUT_MAX) {
        return TIMEOUT_MAX;
    }
    return wanted < TIMEOUT_MIN ? TIMEOUT_MIN : wanted;
}
