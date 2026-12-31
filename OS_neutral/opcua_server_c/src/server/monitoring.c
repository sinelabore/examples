#include "monitoring.h"

#include <string.h>

#include "attributes.h"
#include "connection.h"
#include "ids.h"
#include "server.h"
#include "subscriptions.h"
#include "userhandling.h"

#define VALUE_ATTRIBUTE 13U
#define OVERFLOW_BITS 0x480U    /* in a status code: it is about a value, and values were lost */

static ITEM_T items[ITEM_MAX];
static SAMPLE_T samples[SAMPLE_MAX];
static bool taken[SAMPLE_MAX];
static uint32_t reserved;       /* the sum of the queue sizes, so a place in a queue always has a sample */
static uint32_t lastId;

void startItems(void) {
    memset(items, 0, sizeof items);
    memset(taken, 0, sizeof taken);
    reserved = 0U;
}

/* ------------------------------------------------------------ what a client wishes */

static void getFilter(BUFFER_T *b, WISHES_T *w) {
    uint32_t start = b->at;
    w->filter = getExtensionObject(b);
    w->trigger = ON_VALUE;
    w->deadband = 0U;
    if (w->filter == DATA_CHANGE_FILTER && !b->bad) {
        uint32_t end = b->at;
        b->at = start;
        (void)getTypeId(b);
        (void)getU8(b);
        uint32_t size = getU32(b);
        w->trigger = getU32(b);
        w->deadband = getU32(b);
        (void)getDouble(b);
        if (size != 16U) {
            b->bad = true;
        } else {
            b->at = end;
        }
    }
}

void getWishes(BUFFER_T *b, WISHES_T *w) {
    w->handle = getU32(b);
    w->sampling = getDouble(b);
    getFilter(b, w);
    w->size = getU32(b);
    w->discardOldest = getU8(b) != 0U;
}

uint32_t checkFilter(const WISHES_T *w, uint32_t attribute) {
    if (w->filter == 0U) {
        return Good;
    }
    if (w->filter != DATA_CHANGE_FILTER || w->deadband != 0U) {
        return BadMonitoredItemFilterUnsupported;
    }
    if (attribute != VALUE_ATTRIBUTE) {
        return BadFilterNotAllowed;
    }
    return w->trigger < TRIGGER_COUNT ? Good : BadMonitoredItemFilterInvalid;
}

void skipCreateItems(BUFFER_T *b, uint32_t n) {
    WISHES_T w;
    for (; n > 0U && !b->bad; n--) {
        (void)getNodeId(b);
        (void)getU32(b);
        skipString(b);
        skipQualifiedName(b);
        (void)getU32(b);
        getWishes(b, &w);
    }
}

void skipModifyItems(BUFFER_T *b, uint32_t n) {
    WISHES_T w;
    for (; n > 0U && !b->bad; n--) {
        (void)getU32(b);
        getWishes(b, &w);
    }
}

/* ------------------------------------------------------------ the items */

ITEM_T *addItem(uint8_t subscription) {
    if (reserved == SAMPLE_MAX) {
        return NULL;
    }
    for (uint32_t i = 0U; i < ITEM_MAX; i++) {
        if (items[i].id == 0U) {
            memset(&items[i], 0, sizeof items[i]);
            lastId = lastId == UINT32_MAX ? 1U : lastId + 1U;
            items[i].id = lastId;
            items[i].subscription = subscription;
            items[i].size = 1U;
            reserved++;
            return &items[i];
        }
    }
    return NULL;
}

ITEM_T *findItem(uint8_t subscription, uint32_t id) {
    for (uint32_t i = 0U; i < ITEM_MAX && id != 0U; i++) {
        if (items[i].id == id && items[i].subscription == subscription) {
            return &items[i];
        }
    }
    return NULL;
}

static SAMPLE_T *queued(const ITEM_T *item, uint32_t i) {
    return &samples[item->queue[i]];
}

/* Takes one sample out of the queue. */
static void discard(ITEM_T *item, uint32_t i) {
    taken[item->queue[i]] = false;
    item->count--;
    for (; i < item->count; i++) {
        item->queue[i] = item->queue[i + 1U];
    }
}

static void append(ITEM_T *item, const SAMPLE_T *sample) {
    uint16_t place = 0U;
    while (taken[place]) {      /* one is free: see reserved */
        place++;
    }
    taken[place] = true;
    samples[place] = *sample;
    item->queue[item->count] = place;
    item->count++;
}

static uint32_t limitSampling(double wanted, uint32_t publishing) {
    if (wanted < 0.0) {
        return publishing;
    }
    if (!(wanted > SAMPLING_MIN)) {     /* also what is not a number */
        return SAMPLING_MIN;
    }
    if (wanted >= SAMPLING_MAX) {
        return SAMPLING_MAX;
    }
    uint32_t ms = (uint32_t)wanted;
    return (double)ms < wanted ? ms + 1U : ms;  /* never faster than wished */
}

void setWishes(ITEM_T *item, const WISHES_T *w, uint32_t publishing) {
    uint32_t room = item->size + SAMPLE_MAX - reserved;
    uint32_t size = w->size == 0U ? 1U : w->size < QUEUE_MAX ? w->size : QUEUE_MAX;
    size = size < room ? size : room;
    reserved = reserved - item->size + size;
    item->size = size;
    item->discardOldest = w->discardOldest;
    while (item->count > size) {
        discard(item, item->discardOldest ? 0U : item->count - 1U);
        if (size > 1U) {
            queued(item, item->discardOldest ? 0U : item->count - 1U)->lost = true;
        }
    }
    item->handle = w->handle;
    item->trigger = w->trigger;
    item->interval = limitSampling(w->sampling, publishing);
    item->due = clockMs();
}

void setMode(ITEM_T *item, uint32_t mode) {
    if (item->mode == MODE_DISABLED) {          /* the first sample as soon as possible */
        item->due = clockMs();
        item->known = false;
    }
    while (mode == MODE_DISABLED && item->count > 0U) {
        discard(item, 0U);
    }
    item->mode = mode;
}

void removeItem(ITEM_T *item) {
    while (item->count > 0U) {
        discard(item, 0U);
    }
    reserved -= item->size;
    item->id = 0U;
}

void removeItems(uint8_t subscription) {
    for (uint32_t i = 0U; i < ITEM_MAX; i++) {
        if (items[i].id != 0U && items[i].subscription == subscription) {
            removeItem(&items[i]);
        }
    }
}

/* ------------------------------------------------------------ sampling */

static bool isDue(const ITEM_T *item, uint8_t subscription) {
    return item->id != 0U && item->subscription == subscription && item->mode != MODE_DISABLED && isOver(item->due);
}

bool isSampleDue(uint8_t subscription) {
    for (uint32_t i = 0U; i < ITEM_MAX; i++) {
        if (isDue(&items[i], subscription)) {
            return true;
        }
    }
    return false;
}

ITEM_T *nextDue(uint8_t subscription) {
    for (uint32_t i = 0U; i < ITEM_MAX; i++) {
        if (isDue(&items[i], subscription)) {
            items[i].due += items[i].interval;
            if (isOver(items[i].due)) {         /* too late for the next one as well: begin anew */
                items[i].due = clockMs() + items[i].interval;
            }
            return &items[i];
        }
    }
    return NULL;
}

bool takeSample(ITEM_T *item) {
    static BUFFER_T b;
    SAMPLE_T *s = &item->last;
    uint32_t oldSize = s->size, oldStatus = s->status;
    uint64_t oldSource = s->source;
    b.count = 0U;
    b.bad = false;
    putDataValue(&b, item->node, item->attribute, 3U, mayWrite(userOf(ownerOf(item->subscription))));
    /* its mask, the value, the status if not Good */
    uint32_t status = Good, size = b.count - 1U;
    if (b.bad || b.count > SAMPLE_SIZE) {
        status = BadEncodingLimitsExceeded;
        size = 0U;
    } else if ((b.bytes[0] & 2U) != 0U) {
        size -= 4U;
        b.at = 1U + size;
        b.size = b.count;
        status = getU32(&b);
    }
    bool other = size != oldSize || memcmp(s->bytes, b.bytes + 1U, size) != 0;
    memcpy(s->bytes, b.bytes + 1U, size);
    s->size = size;
    s->status = status;
    s->source = valueTime(item->node);
    s->server = server.currentTime;
    s->lost = false;
    bool changed = !item->known || status != oldStatus || (item->trigger != ON_STATUS && other)
            || (item->trigger == ON_TIME && s->source != oldSource);
    item->known = true;
    return changed;
}

void queueSample(ITEM_T *item) {
    bool full = item->count == item->size;
    if (full) {
        discard(item, item->discardOldest ? 0U : item->count - 1U);
    }
    append(item, &item->last);
    if (full && item->size > 1U) {
        queued(item, item->discardOldest ? 0U : item->count - 1U)->lost = true;
    }
}

/* ------------------------------------------------------------ reporting */

static bool isNewFor(const ITEM_T *item, uint8_t subscription) {
    return item->id != 0U && item->subscription == subscription && item->mode == MODE_REPORTING && item->count > 0U;
}

bool hasNotification(uint8_t subscription) {
    uint32_t turn = 0U;
    return nextNotification(subscription, &turn) != NULL;
}

ITEM_T *nextNotification(uint8_t subscription, uint32_t *turn) {
    for (uint32_t i = 0U; i < ITEM_MAX; i++) {
        uint32_t k = (*turn + i) % ITEM_MAX;
        if (isNewFor(&items[k], subscription)) {
            *turn = items[k].count > 1U ? k : k + 1U;   /* all of an item, then the next one */
            return &items[k];
        }
    }
    return NULL;
}

bool putNotification(BUFFER_T *b, ITEM_T *item, uint32_t limit) {
    const SAMPLE_T *s = queued(item, 0U);
    uint32_t start = b->count;
    uint32_t status = s->lost ? s->status | OVERFLOW_BITS : s->status;
    bool source = item->attribute == VALUE_ATTRIBUTE && (item->stamps == 0U || item->stamps == 2U);
    bool ours = item->stamps == 1U || item->stamps == 2U;
    putU32(b, item->handle);
    putU8(b, (uint8_t)((s->size != 0U ? 1U : 0U) | (status != Good ? 2U : 0U) | (source ? 4U : 0U) | (ours ? 8U : 0U)));
    putBytes(b, s->bytes, s->size);
    if (status != Good) {
        putU32(b, status);
    }
    if (source) {
        putU64(b, s->source);
    }
    if (ours) {
        putU64(b, s->server);
    }
    if (b->bad || b->count > limit) {
        b->count = start;
        b->bad = false;
        return false;
    }
    discard(item, 0U);
    return true;
}

/* ------------------------------------------------------------ the results of the services */

static void putResult(BUFFER_T *b, uint32_t status, const uint32_t *id, uint32_t interval, uint32_t size) {
    putU32(b, status);
    if (id != NULL) {
        putU32(b, *id);
    }
    putDuration(b, interval);
    putU32(b, size);
    putU8(b, 0U);               /* no filter result: a null NodeId, no body */
    putU8(b, 0U);
    putU8(b, 0U);
}

void putItemResult(BUFFER_T *b, const ITEM_T *item, bool created) {
    putResult(b, Good, created ? &item->id : NULL, item->interval, item->size);
}

void putNoItem(BUFFER_T *b, uint32_t status, bool created) {
    static const uint32_t none = 0U;
    putResult(b, status, created ? &none : NULL, 0U, 0U);
}
