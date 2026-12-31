#include "subscriptions.h"

#include <stddef.h>

#include "connection.h"
#include "device.h"
#include "monitoring.h"
#include "server.h"

#define KEEP_ALIVE_MAX 200000U  /* ms without a message */
#define LIFETIME_WISH_MAX 600000U       /* ms without a Publish request; more if keep-alives need it */

static SUBSCRIPTION_INSTANCEDATA_T subscriptions[SUBSCRIPTION_MAX];
static uint32_t lastId, lastServed;

void startSubscriptions(TS_SERVICE_T *timers) {
    static const SUBSCRIPTION_INSTANCEDATA_T fresh = SUBSCRIPTION_INSTANCEDATA_INIT;
    startItems();
    for (uint32_t i = 0U; i < SUBSCRIPTION_MAX; i++) {
        subscriptions[i] = fresh;
        subscriptionInitMachine(&subscriptions[i], (SUBSCRIPTION_INST_ID_T)i);
        subscriptions[i].timerService = timers;
        subscription(&subscriptions[i], SUBSCRIPTION_NO_MSG);
    }
}

void dispatchSubscription(SUBSCRIPTION_INSTANCEDATA_T *s, SUBSCRIPTION_EVENT_T event) {
    subscription(s, event);
}

/* The device is asked once, so the values of one moment belong together. */
static void takeSamples(void) {
    bool updated = false;
    for (uint32_t i = 0U; i < SUBSCRIPTION_MAX; i++) {
        if (subscriptionIsInRunning(&subscriptions[i]) && isSampleDue(subscriptions[i].inst_id)) {
            if (!updated) {
                updateServer();
                updateDevice();
                updated = true;
            }
            sampleItems(&subscriptions[i]);
        }
    }
}

void pollSubscriptions(const TS_TIMEOUT_T *expired, uint16_t n) {
    takeSamples();
    for (uint32_t s = 0U; s < SUBSCRIPTION_MAX; s++) {
        for (uint16_t i = 0U; i < n; i++) {
            if (expired[i].machine == &subscriptions[s]) {
                subscriptionSetTimeout(&subscriptions[s], expired[i].timerId);
            }
        }
        if (subscriptionTimeoutPending(&subscriptions[s]) != 0U) {
            subscription(&subscriptions[s], SUBSCRIPTION_NO_MSG);
            if (subscriptions[s].more) {        /* one message was not enough: use what else waits */
                servePublish(findSession(subscriptions[s].owner));
            }
        }
    }
}

bool isSubscribed(void) {
    for (uint32_t i = 0U; i < SUBSCRIPTION_MAX; i++) {
        if (subscriptionIsInRunning(&subscriptions[i])) {
            return true;
        }
    }
    return false;
}

SUBSCRIPTION_INSTANCEDATA_T *placeForSubscription(uint32_t token) {
    SUBSCRIPTION_INSTANCEDATA_T *place = NULL, *expired = NULL;
    uint32_t running = 0U;
    for (uint32_t i = 0U; i < SUBSCRIPTION_MAX; i++) {
        SUBSCRIPTION_INSTANCEDATA_T *s = &subscriptions[i];
        if (subscriptionIsInClosed(s)) {
            place = place != NULL ? place : s;
        } else if (subscriptionIsInExpired(s)) {
            expired = s;
        } else if (s->owner == token) {
            running++;
        }
    }
    if (running >= SUBSCRIPTIONS_PER_SESSION) {
        return NULL;
    }
    if (place == NULL && expired != NULL) {     /* nobody has fetched its last message */
        subscription(expired, evStop);
        place = expired;
    }
    if (place != NULL) {
        lastId = lastId == UINT32_MAX ? 1U : lastId + 1U;
        place->id = lastId;
        place->owner = token;
    }
    return place;
}

uint32_t ownerOf(uint8_t subscription) {
    return subscriptions[subscription].owner;
}

SUBSCRIPTION_INSTANCEDATA_T *findSubscription(uint32_t token, uint32_t id) {
    for (uint32_t i = 0U; i < SUBSCRIPTION_MAX; i++) {
        if (subscriptionIsInRunning(&subscriptions[i]) && subscriptions[i].id == id && subscriptions[i].owner == token) {
            return &subscriptions[i];
        }
    }
    return NULL;
}

bool hasSubscription(uint32_t token) {
    for (uint32_t i = 0U; i < SUBSCRIPTION_MAX; i++) {
        if (!subscriptionIsInClosed(&subscriptions[i]) && subscriptions[i].owner == token) {
            return true;
        }
    }
    return false;
}

void stopSubscriptions(uint32_t token) {
    for (uint32_t i = 0U; i < SUBSCRIPTION_MAX; i++) {
        if (!subscriptionIsInClosed(&subscriptions[i]) && subscriptions[i].owner == token) {
            subscription(&subscriptions[i], evStop);
        }
    }
}

static uint32_t limit(uint32_t wanted, uint32_t least, uint32_t most) {
    return wanted < least ? least : wanted > most ? most : wanted;
}

void setTimes(SUBSCRIPTION_INSTANCEDATA_T *s, double interval, uint32_t lifetime, uint32_t keepAlive) {
    /* the comparison is also false for what is not a number */
    s->interval = !(interval > PUBLISHING_MIN) ? PUBLISHING_MIN : interval < PUBLISHING_MAX ? (uint32_t)interval : PUBLISHING_MAX;
    s->keepAlive = limit(keepAlive, 1U, KEEP_ALIVE_MAX / s->interval);
    uint32_t least = 3U * s->keepAlive, most = LIFETIME_WISH_MAX / s->interval;
    s->lifetime = limit(lifetime, least, most > least ? most : least);
}

static bool isBefore(const SUBSCRIPTION_INSTANCEDATA_T *a, const SUBSCRIPTION_INSTANCEDATA_T *b) {
    return a->served != b->served ? (int32_t)(a->served - b->served) < 0 : (int32_t)(a->id - b->id) < 0;
}

static bool isWaiting(SUBSCRIPTION_INSTANCEDATA_T *s) {
    return subscriptionIsInLate(s) || subscriptionIsInExpired(s) || (subscriptionIsInNormal(s) && s->more && hasNews(s));
}

SUBSCRIPTION_INSTANCEDATA_T *nextToServe(uint32_t token) {
    SUBSCRIPTION_INSTANCEDATA_T *next = NULL;
    for (uint32_t i = 0U; i < SUBSCRIPTION_MAX; i++) {
        SUBSCRIPTION_INSTANCEDATA_T *s = &subscriptions[i];
        if (s->owner == token && isWaiting(s) && (next == NULL || s->priority > next->priority
                || (s->priority == next->priority && isBefore(s, next)))) {
            next = s;
        }
    }
    if (next != NULL) {
        lastServed++;
        next->served = lastServed;
    }
    return next;
}
