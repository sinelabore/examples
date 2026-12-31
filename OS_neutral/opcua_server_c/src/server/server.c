#include "server.h"

#include "certificate.h"
#include "connection.h"
#include "device.h"
#include "ids.h"
#include "monitoring.h"
#include "sessions.h"
#include "subscriptions.h"

SERVER_T server = {
    .state = 0,                 /* Running */
    .longest = BUFFER_SIZE,     /* no array or string can be longer than a message */
    .browseMax = BROWSE_MAX,
    .readMax = READ_MAX,
    .writeMax = WRITE_MAX,
    .registerMax = REGISTER_MAX,
    .translateMax = TRANSLATE_MAX,
    .sessionMax = SESSION_MAX,
    .subscriptionMax = SUBSCRIPTION_MAX,
    .sessionSubscriptionMax = SUBSCRIPTIONS_PER_SESSION,
    .itemMax = ITEM_MAX,
    .queueMax = QUEUE_MAX,
    .sampleRate = SAMPLING_MIN,
    .browsePoints = 1U,
    .serviceLevel = 255U,       /* fully able to work */
    .namespaces = { "http://opcfoundation.org/UA/", NULL, DEVICE_NAMESPACE },
    .locales = { "en" },
};

void startServer(void) {
    server.serverUris[0] = applicationUri();
    server.namespaces[1] = applicationUri();
    server.startTime = utcTime();
    server.currentTime = server.startTime;
}

void updateServer(void) {
    server.currentTime = utcTime();
}

static void putBuildInfoBody(BUFFER_T *b) {
    putString(b, PRODUCT_URI);
    putString(b, MANUFACTURER);
    putString(b, APPLICATION_NAME);
    putString(b, SOFTWARE_VERSION);
    putString(b, "");           /* no build number */
    putU64(b, server.buildDate);
}

void putBuildInfo(BUFFER_T *b) {
    uint32_t start = beginStructure(b, BUILD_INFO);
    putBuildInfoBody(b);
    endStructure(b, start);
}

void putServerStatus(BUFFER_T *b) {
    uint32_t start = beginStructure(b, SERVER_STATUS);
    putU64(b, server.startTime);
    putU64(b, server.currentTime);
    putU32(b, (uint32_t)server.state);
    putBuildInfoBody(b);
    putU32(b, server.secondsTillShutdown);
    putText(b, "");             /* no reason */
    endStructure(b, start);
}
