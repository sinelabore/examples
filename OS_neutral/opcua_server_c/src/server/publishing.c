#include "publishing.h"

#include <string.h>

#include "channels.h"
#include "connection.h"
#include "ids.h"

/* The connection may be about to answer a request of its own, so its numbers are given back. */
static void refusePublish(const PUBLISH_T *p, uint32_t status) {
    OPCUA_INSTANCEDATA_T *c = findChannel(p->channel);
    if (c != NULL) {
        uint32_t id = c->requestId, handle = c->requestHandle;
        c->requestId = p->id;
        c->requestHandle = p->handle;
        sendFault(c, status);
        c->requestId = id;
        c->requestHandle = handle;
    }
}

static void removePublish(PUBLISH_QUEUE_T *q, uint32_t i) {
    q->count--;
    memmove(&q->list[i], &q->list[i + 1U], (q->count - i) * sizeof q->list[0]);
}

bool takePublish(PUBLISH_QUEUE_T *q, PUBLISH_T *p) {
    if (q->count == 0U) {
        return false;
    }
    *p = q->list[0];
    removePublish(q, 0U);
    return true;
}

void addPublish(PUBLISH_QUEUE_T *q, const PUBLISH_T *p) {
    PUBLISH_T oldest;
    if (q->count == PUBLISH_MAX && takePublish(q, &oldest)) {
        refusePublish(&oldest, BadTooManyPublishRequests);
    }
    q->list[q->count] = *p;
    q->count++;
}

void cleanQueue(PUBLISH_QUEUE_T *q, uint32_t channel) {
    uint32_t i = 0U;
    while (i < q->count) {
        PUBLISH_T p = q->list[i];
        uint32_t status = p.channel != channel || findChannel(p.channel) == NULL ? BadSecureChannelIdInvalid
                : p.limited && isOver(p.deadline) ? BadTimeout : Good;
        if (status == Good) {
            i++;
        } else {
            removePublish(q, i);
            refusePublish(&p, status);
        }
    }
}

void emptyQueue(PUBLISH_QUEUE_T *q, uint32_t status) {
    PUBLISH_T p;
    while (takePublish(q, &p)) {
        refusePublish(&p, status);
    }
}

OPCUA_INSTANCEDATA_T *beginPublish(PUBLISH_QUEUE_T *q, PUBLISH_T *p) {
    (void)takePublish(q, p);
    OPCUA_INSTANCEDATA_T *c = findChannel(p->channel);
    c->requestId = p->id;
    c->requestHandle = p->handle;
    beginReply(c, PUBLISH_RESPONSE, Good);
    return c;
}

void endPublish(OPCUA_INSTANCEDATA_T *c, const PUBLISH_T *p) {
    putU32(&c->reply, p->ackCount);
    for (uint32_t i = 0U; i < p->ackCount; i++) {
        putU32(&c->reply, p->acks[i]);
    }
    putNullString(&c->reply);   /* no diagnostics */
    finishReply(c);
}
