/*
 * The connection with an open channel. Who answers a Publish request later, from a timer, needs it.
 */
#ifndef CHANNELS_H
#define CHANNELS_H

#include <stdint.h>

#include "opcua_ext.h"
#include "opcua.h"

/* NULL: no open channel has this number. main.c has the connections, and so has the test. */
OPCUA_INSTANCEDATA_T *findChannel(uint32_t channel);

/* Takes the oldest request out of the queue, which must have one and be clean, and begins its answer
 * in the reply of the connection returned. endPublish() adds the results of the acknowledgements and
 * sends it. */
OPCUA_INSTANCEDATA_T *beginPublish(PUBLISH_QUEUE_T *q, PUBLISH_T *p);
void endPublish(OPCUA_INSTANCEDATA_T *connection, const PUBLISH_T *p);

#endif
