/*
 * What the standard nodes of the Server object show; generated/standard_nodes.c points here.
 */
#ifndef SERVER_H
#define SERVER_H

#include <stdbool.h>
#include <stdint.h>

#include "coding.h"

#define BROWSE_MAX 32U          /* nodes in one Browse or BrowseNext */
#define READ_MAX 100U           /* attributes in one Read */
#define WRITE_MAX 100U          /* and in one Write */
#define REGISTER_MAX 100U       /* nodes in one RegisterNodes or UnregisterNodes */
#define TRANSLATE_MAX 32U       /* paths in one TranslateBrowsePathsToNodeIds */

typedef struct {
    uint64_t startTime, currentTime, buildDate;
    int32_t state, redundancy;
    uint32_t secondsTillShutdown, longest, browseMax, readMax, writeMax, registerMax, translateMax, sessionMax;
    uint32_t subscriptionMax, sessionSubscriptionMax, itemMax, queueMax;
    uint16_t browsePoints, noPoints;
    uint8_t serviceLevel;
    bool auditing;
    double sampleRate;
    const char *serverUris[1], *namespaces[3], *locales[1];
} SERVER_T;

extern SERVER_T server;

void startServer(void);                 /* after the certificate was read: it has the URI */
void updateServer(void);                /* before values are read */
void putServerStatus(BUFFER_T *b);      /* the structures, each as ExtensionObject */
void putBuildInfo(BUFFER_T *b);

#endif
