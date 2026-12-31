/*
 * The monitored items: which value of which node a subscription watches, how often it is sampled,
 * and the queue of the samples not yet reported.
 */
#ifndef MONITORING_H
#define MONITORING_H

#include <stdbool.h>
#include <stdint.h>

#include "coding.h"
#include "nodes.h"

#define ITEM_MAX 100U           /* of all subscriptions together; also in one call */
#define QUEUE_MAX 10U           /* samples one item can queue */
#define SAMPLE_MAX 300U         /* samples all items together can queue */
#define SAMPLE_SIZE 256U        /* a longer value is reported as BadEncodingLimitsExceeded */
#define SAMPLING_MIN 100U       /* ms */
#define SAMPLING_MAX 3600000U

#define ITEM_CREATED_SIZE 23U   /* one result of CreateMonitoredItems, */
#define ITEM_MODIFIED_SIZE 19U  /* and of ModifyMonitoredItems */

typedef enum { MODE_DISABLED, MODE_SAMPLING, MODE_REPORTING, MODE_COUNT } MONITORING_T;
typedef enum { ON_STATUS, ON_VALUE, ON_TIME, TRIGGER_COUNT } TRIGGER_T;

typedef struct {
    uint8_t bytes[SAMPLE_SIZE]; /* the value as it is sent */
    uint32_t size;              /* 0: only a status */
    uint32_t status;
    uint64_t source, server;    /* the times */
    bool lost;                  /* samples were discarded beside this one */
} SAMPLE_T;

typedef struct {
    uint32_t id;                /* 0: free */
    uint8_t subscription;       /* its inst_id */
    uint32_t handle;            /* the client's name for it */
    const NODE_T *node;
    uint32_t attribute, stamps, mode, trigger;
    uint32_t interval, due;     /* ms; clockMs() of the next sample */
    bool discardOldest;
    uint32_t size, count;       /* of the queue: places, and samples in it */
    uint16_t queue[QUEUE_MAX];  /* the samples, the oldest first */
    bool known;                 /* is there a last sample to compare with? */
    SAMPLE_T last;
} ITEM_T;

/* What a client wishes, a MonitoringParameters. */
typedef struct {
    uint32_t handle;
    double sampling;
    uint32_t filter;            /* its type; 0: none */
    uint32_t trigger, deadband;
    uint32_t size;
    bool discardOldest;
} WISHES_T;

void startItems(void);

void getWishes(BUFFER_T *b, WISHES_T *w);
uint32_t checkFilter(const WISHES_T *w, uint32_t attribute);    /* Good, or why it cannot be used */
void skipCreateItems(BUFFER_T *b, uint32_t n);
void skipModifyItems(BUFFER_T *b, uint32_t n);

ITEM_T *addItem(uint8_t subscription);          /* NULL: no place, or no sample left for its queue */
ITEM_T *findItem(uint8_t subscription, uint32_t id);
/* The wishes as far as the server can fulfil them; publishing is the interval taken by default. */
void setWishes(ITEM_T *item, const WISHES_T *w, uint32_t publishing);
void setMode(ITEM_T *item, uint32_t mode);
void removeItem(ITEM_T *item);
void removeItems(uint8_t subscription);

bool isSampleDue(uint8_t subscription);
ITEM_T *nextDue(uint8_t subscription);          /* one to be sampled now, NULL: none; sets its next time */
bool takeSample(ITEM_T *item);                  /* true: it differs from the last one, as the client wishes */
void queueSample(ITEM_T *item);

bool hasNotification(uint8_t subscription);
ITEM_T *nextNotification(uint8_t subscription, uint32_t *turn);     /* the items take turns */
bool putNotification(BUFFER_T *b, ITEM_T *item, uint32_t limit);    /* false: no room, it stays queued */

void putItemResult(BUFFER_T *b, const ITEM_T *item, bool created);
void putNoItem(BUFFER_T *b, uint32_t status, bool created);

#endif
