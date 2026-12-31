/*
 * The subscriptions of the server. Each has its own instance of the machine
 * subscription of the model. It belongs to a session and ends with it: there is no
 * TransferSubscriptions to give it to another one.
 */
#ifndef SUBSCRIPTIONS_H
#define SUBSCRIPTIONS_H

#include <stdbool.h>
#include <stdint.h>

#include "sessions.h"
#include "subscription_ext.h"
#include "subscription.h"

#define SUBSCRIPTIONS_PER_SESSION 2U
#define SUBSCRIPTION_MAX (SESSION_MAX * SUBSCRIPTIONS_PER_SESSION)
#define SUBSCRIPTION_TIMERS (SUBSCRIPTION_MAX * SUBSCRIPTION_TM_COUNT)
#define PUBLISHING_MIN 100U     /* ms */
#define PUBLISHING_MAX 60000U

void startSubscriptions(TS_SERVICE_T *timers);
void dispatchSubscription(SUBSCRIPTION_INSTANCEDATA_T *s, SUBSCRIPTION_EVENT_T event);
/* To be called often: takes the samples that are due, then hands over the timeouts of tsPoll(). */
void pollSubscriptions(const TS_TIMEOUT_T *expired, uint16_t n);
bool isSubscribed(void);        /* is there any subscription at all? */

/* A subscription in the state Closed, with a new id, for the session with this token. NULL: it has
 * as many as it may have. */
SUBSCRIPTION_INSTANCEDATA_T *placeForSubscription(uint32_t token);
uint32_t ownerOf(uint8_t subscription);                 /* the token of its session */
SUBSCRIPTION_INSTANCEDATA_T *findSubscription(uint32_t token, uint32_t id);  /* NULL: not one of this session */
bool hasSubscription(uint32_t token);
void stopSubscriptions(uint32_t token);

/* The wishes of a client, as far as the server can fulfil them. */
void setTimes(SUBSCRIPTION_INSTANCEDATA_T *s, double interval, uint32_t lifetime, uint32_t keepAlive);

/* The one that gets the next Publish request at once: the most important one, then the one that
 * has waited longest. NULL: none is waiting. */
SUBSCRIPTION_INSTANCEDATA_T *nextToServe(uint32_t token);

#endif
