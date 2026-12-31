/*
 * The Publish requests that wait in a session until one of its subscriptions has something to say.
 * The answer to one leaves later, from a timer or after another request.
 */
#ifndef PUBLISHING_H
#define PUBLISHING_H

#include <stdbool.h>
#include <stdint.h>

#define PUBLISH_MAX 10U         /* requests waiting in one session */
#define ACK_MAX 32U             /* acknowledgements in one request */

typedef struct {
    uint32_t channel, id, handle;       /* where the answer goes, and to which request */
    bool limited;                       /* does the client give up waiting? */
    uint32_t deadline;                  /* clockMs() when it does */
    uint32_t ackCount;
    uint32_t acks[ACK_MAX];             /* what becomes of its acknowledgements */
} PUBLISH_T;

typedef struct {
    uint32_t count;
    PUBLISH_T list[PUBLISH_MAX];        /* the oldest first */
} PUBLISH_QUEUE_T;

/* If the queue is full, the oldest one is answered with BadTooManyPublishRequests. */
void addPublish(PUBLISH_QUEUE_T *q, const PUBLISH_T *p);
/* Without those that waited too long (BadTimeout) and those that came on another channel. */
void cleanQueue(PUBLISH_QUEUE_T *q, uint32_t channel);
void emptyQueue(PUBLISH_QUEUE_T *q, uint32_t status);       /* answers all of them with this */
bool takePublish(PUBLISH_QUEUE_T *q, PUBLISH_T *p);         /* the oldest one; false: there is none */

#endif
