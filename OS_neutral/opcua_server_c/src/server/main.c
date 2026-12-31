/*
 * An OPC UA server: the main loop around the generated state machines.
 *
 *     ./opcua_server [-l address] [-e | -n] [-t] [-p folder] [port]
 *
 * It listens on port 4840, or the one given, and on this computer only (127.0.0.1). With -l other
 * computers can reach it: at the address of one network card, or at all of them with 0.0.0.0. Then
 * only encrypted connections are possible, as with -e, unless -n allows the others.
 *
 * The certificate and the private key are in the folder pki, or in the one named with -p; the
 * first start makes them. With -t it prints the trace: the transitions taken and the way through
 * the activities.
 *
 * With -e sessions are only possible on encrypted connections, and only for the clients whose
 * certificate is in the folder trusted or that clienthandling.c accepts.
 *
 * This file knows nothing of OPC UA. It hands the bytes of a client to the activity
 * nextMessage(), which says when a message is complete and which event it is, and it hands
 * timeouts to the machine. It never reads more than the attribute wanted says.
 *
 * Every client has its own instance of the machine. They all run in this one loop, one event
 * after the other. No call on a socket may wait: it would stop all of them. The sockets and
 * all else that depends on the operating system are in src/platform.
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "platform.h"
#include "opcua_ext.h"
#include "opcua.h"
#include "opcua_dbg.h"
#include "opcua_trace.h"
#include "session_trace.h"
#include "certificate.h"
#include "crypto.h"
#include "identity.h"
#include "trust.h"
#include "connection.h"
#include "sessions.h"
#include "subscriptions.h"
#include "subscription_trace.h"
#include "channels.h"
#include "nodes.h"
#include "server.h"

#define CLIENT_MAX 4U           /* one more than SESSION_MAX, so one of them is always without a session */
#define HOST_MAX 65U
#define TIMER_MAX (CLIENT_MAX * OPCUA_TM_COUNT + SESSION_TIMERS + SUBSCRIPTION_TIMERS)

typedef struct {
    SOCKET_T socket;            /* NO_SOCKET: free */
    OPCUA_INSTANCEDATA_T machine;      /* its inst_id is the index in connections */
    uint32_t number;            /* they count up: the smaller one is older */
} CONNECTION_T;

static CONNECTION_T connections[CLIENT_MAX];
static TS_TIMER_T timerTable[TIMER_MAX];
static TS_SERVICE_T timers;
static bool tracing;            /* option -t */
static char ownName[HOST_MAX];  /* of this computer, as in its certificate */
static uint16_t ownPort;
static SOCKET_T asking = NO_SOCKET;     /* the socket of the client whose message is being handled */
static size_t nameUsed;         /* as many characters of ownName are in its URL; 0: it uses another host */

/* Milliseconds; a tick of the timer service (TS_TICK_US). */
static TS_TICKS_T now(void) {
    return (TS_TICKS_T)osTicks();
}

/* One step of a machine, printed with its inst_id when it changes the state. */
static void dispatch(OPCUA_INSTANCEDATA_T *machine, OPCUA_EVENT_T event) {
    OPCUA_STATES_T before = opcuaGetInnermostActiveState(machine);
    opcua(machine, event);
    OPCUA_STATES_T after = opcuaGetInnermostActiveState(machine);
    if (after != before) {
        printf("[%u] %s -> %s\n", (unsigned)machine->inst_id, opcuaGetNameByState(before), opcuaGetNameByState(after));
        fflush(stdout);
    }
}

/* ------------------------------------------------------------ what a machine asks */

void sendReply(uint8_t id, const BUFFER_T *reply) {
    SOCKET_T client = connections[id].socket;
    size_t sent = 0U;
    while (sent < reply->count) {
        int n = osSend(client, reply->bytes + sent, reply->count - sent);
        if (n == 0) {
            /* The client has left, or it does not read its replies and the buffer is full. The
             * next read then says that the connection is closed: evClosed. */
            osShutdown(client, true);
            return;
        }
        sent += (size_t)n;
    }
}

void closeConnection(uint8_t id) {
    SOCKET_T client = connections[id].socket;
    if (client != NO_SOCKET) {
        /* What is still unread would make osClose() reset the connection, and the client would
         * lose the error message sent just before. Bounded, so nobody can keep us here. */
        uint8_t rest[1024];
        osShutdown(client, false);
        for (int i = 0; i < 64 && osReceive(client, rest, sizeof rest) > 0; i++) {
        }
        osClose(client);
        connections[id].socket = NO_SOCKET;
    }
}

uint32_t clockMs(void) {
    return now();
}

bool isOver(uint32_t time) {
    return (int32_t)(now() - time) >= 0;
}

OPCUA_INSTANCEDATA_T *findChannel(uint32_t channel) {
    for (size_t i = 0U; i < CLIENT_MAX; i++) {
        if (opcuaIsInOpen(&connections[i].machine) && connections[i].machine.channelId == channel) {
            return &connections[i].machine;
        }
    }
    return NULL;
}

/* MyHost and MyHost.local are both our name. Only its length is kept, never what the client wrote. */
void noteClientUrl(const uint8_t *url, uint32_t n) {
    static const char scheme[] = "opc.tcp://";
    const size_t start = sizeof scheme - 1U, full = strlen(ownName);
    nameUsed = 0U;
    if (n < start || !osSameText((const char *)url, scheme, start)) {
        return;
    }
    const char *host = (const char *)url + start;
    size_t length = 0U;
    while (start + length < n && host[length] != ':' && host[length] != '/') {
        length++;
    }
    if ((length == full || length == strcspn(ownName, ".")) && osSameText(host, ownName, length)) {
        nameUsed = length;
    }
}

const char *serverUrl(void) {
    static char url[HOST_MAX + 20U];
    uint32_t here;
    char address[ADDRESS_SIZE] = "127.0.0.1";
    if (nameUsed != 0U) {
        snprintf(url, sizeof url, "opc.tcp://%.*s:%u", (int)nameUsed, ownName, (unsigned)ownPort);
    } else {
        if (osOwnAddress(asking, &here)) {
            osPrintAddress(here, address);
        }
        snprintf(url, sizeof url, "opc.tcp://%s:%u", address, (unsigned)ownPort);
    }
    return url;
}

void randomBytes(uint8_t *bytes, uint32_t n) {
    if (!osRandom(bytes, n)) {
        fprintf(stderr, "no random numbers\n");
        exit(EXIT_FAILURE);     /* guessable tokens would be worse */
    }
}

uint32_t newChannelId(void) {
    static uint32_t last;
    if (last == 0U) {
        last = (uint32_t)time(NULL) << 4;
    }
    last++;
    if (last == 0U) {
        last = 1U;
    }
    return last;
}

uint64_t utcTime(void) {
    return osUtcTime();
}

/* ------------------------------------------------------------ the trace (codegen -Trace) */

/* A transition was taken, in the words of the model. The call comes after the actions, so the
 * activities they run are printed before it. */
void opcuaTraceEvent(uint16_t inst_id, uint16_t evt) {
    if (tracing && evt < OPCUA_TRACE_EVENT_LEN) {
        printf("[%u]   %s\n", (unsigned)inst_id, opcuaTraceEvents[evt]);
    }
}

/* An activity starts, takes a branch or ends. */
void opcuaTraceActivity(uint16_t inst_id, uint16_t id) {
    if (tracing && id < OPCUA_TRACE_ACTIVITY_LEN) {
        printf("[%u]     %s\n", (unsigned)inst_id, opcuaTraceActivities[id]);
    }
}

/* The same for a session, which has a number of its own. */
void sessionTraceEvent(uint16_t inst_id, uint16_t evt) {
    if (tracing && evt < SESSION_TRACE_EVENT_LEN) {
        printf("[session %u]   %s\n", (unsigned)inst_id, sessionTraceEvents[evt]);
    }
}

void sessionTraceActivity(uint16_t inst_id, uint16_t id) {
    if (tracing && id < SESSION_TRACE_ACTIVITY_LEN) {
        printf("[session %u]     %s\n", (unsigned)inst_id, sessionTraceActivities[id]);
    }
}

/* And for a subscription. */
void subscriptionTraceEvent(uint16_t inst_id, uint16_t evt) {
    if (tracing && evt < SUBSCRIPTION_TRACE_EVENT_LEN) {
        printf("[subscription %u]   %s\n", (unsigned)inst_id, subscriptionTraceEvents[evt]);
    }
}

void subscriptionTraceActivity(uint16_t inst_id, uint16_t id) {
    if (tracing && id < SUBSCRIPTION_TRACE_ACTIVITY_LEN) {
        printf("[subscription %u]     %s\n", (unsigned)inst_id, subscriptionTraceActivities[id]);
    }
}

/* ------------------------------------------------------------ the clients */

static CONNECTION_T *freeConnection(void) {
    for (size_t i = 0U; i < CLIENT_MAX; i++) {
        if (connections[i].socket == NO_SOCKET) {
            return &connections[i];
        }
    }
    return NULL;
}

/* Which one has to go when a new client finds all places taken: the oldest one without a session
 * (part 4, 5.6.2). It may still be opening its channel. NULL: all of them have a session. */
static CONNECTION_T *displaceable(void) {
    CONNECTION_T *oldest = NULL;
    for (size_t i = 0U; i < CLIENT_MAX; i++) {
        CONNECTION_T *c = &connections[i];
        if (c->socket != NO_SOCKET && !(opcuaIsInOpen(&c->machine) && hasSession(c->machine.channelId))
                && (oldest == NULL || (int32_t)(c->number - oldest->number) < 0)) {
            oldest = c;
        }
    }
    return oldest;
}

static CONNECTION_T *nextPlace(void) {
    CONNECTION_T *place = freeConnection();
    return place != NULL ? place : displaceable();
}

static void acceptClient(SOCKET_T listener, CONNECTION_T *connection) {
    static uint32_t lastNumber;
    SOCKET_T client = osAccept(listener);
    if (client == NO_SOCKET) {
        return;
    }
    if (connection->socket != NO_SOCKET) {
        dispatch(&connection->machine, evDisplaced);
    }
    lastNumber++;
    connection->number = lastNumber;
    connection->socket = client;
    dispatch(&connection->machine, evConnected);
}

static void readClient(CONNECTION_T *connection) {
    OPCUA_INSTANCEDATA_T *machine = &connection->machine;
    asking = connection->socket;
    nameUsed = 0U;
    /* wanted is more than count whenever the machine waits for data */
    int n = osReceive(connection->socket, machine->request.bytes + machine->request.count,
            (size_t)(machine->wanted - machine->request.count));
    if (n > 0) {
        machine->request.count += (uint32_t)n;
        OPCUA_EVENT_T event = nextMessage(machine);
        if (event != OPCUA_NO_MSG) {
            dispatch(machine, event);
        }
    } else if (n != NOTHING_YET) {
        dispatch(machine, evClosed);
    }
}

/* Every timeout goes to the machine that started the timer. */
static void pollTimers(void) {
    TS_TIMEOUT_T expired[TIMER_MAX];
    uint16_t n = tsPoll(&timers, now(), expired, TIMER_MAX);
    timeoutSessions(expired, n);
    pollSubscriptions(expired, n);
    for (size_t c = 0U; c < CLIENT_MAX; c++) {
        OPCUA_INSTANCEDATA_T *machine = &connections[c].machine;
        for (uint16_t i = 0U; i < n; i++) {
            if (expired[i].machine == machine) {
                opcuaSetTimeout(machine, expired[i].timerId);
            }
        }
        if (opcuaTimeoutPending(machine) != 0U) {
            dispatch(machine, OPCUA_NO_MSG);
        }
    }
}

static int usage(const char *name) {
    fprintf(stderr, "usage: %s [-l address] [-e | -n] [-t] [-p folder] [port]\n", name);
    return EXIT_FAILURE;
}

/* The name of this computer, with only what a host name and a URN may have. */
static void nameOfHost(char *host, size_t size) {
    if (!osHostName(host, size)) {
        snprintf(host, size, "localhost");
    }
    for (char *c = host; *c != '\0'; c++) {
        if (!isalnum((unsigned char)*c) && *c != '.') {
            *c = '-';
        }
    }
}

/* The first start makes the certificate. A damaged or missing part is never made anew, because
 * clients may trust the old one. */
static bool takeCertificate(const char *folder) {
    char host[HOST_MAX], file[512];
    const char *mistake;
    if (!hasIdentity(folder)) {
        nameOfHost(host, sizeof host);
        printf("first start: making a certificate for %s\n", host);
        fflush(stdout);
        mistake = makeIdentity(folder, host, time(NULL));
        if (mistake != NULL) {
            fprintf(stderr, "no certificate in %s: %s\n", folder, mistake);
            return false;
        }
    }
    int n = snprintf(file, sizeof file, "%s" CERTIFICATE_FILE, folder);
    mistake = n < 0 || (size_t)n >= sizeof file ? "has a name that is too long" : readCertificate(file);
    if (mistake != NULL) {
        fprintf(stderr, "the certificate %s" CERTIFICATE_FILE " %s\n", folder, mistake);
        return false;
    }
    mistake = useKey(folder);
    if (mistake != NULL) {
        fprintf(stderr, "the private key %s" KEY_FILE " %s\n", folder, mistake);
        return false;
    }
    printf("certificate %s for %s\n", file, applicationUri());
    return true;
}

int main(int argc, char *argv[]) {
    long port = 4840;
    int arg = 1;
    const char *folder = "pki";
    bool encrypted = false, notEncrypted = false;
    uint32_t address = 0x7F000001U;     /* 127.0.0.1 */
    for (; arg < argc && argv[arg][0] == '-'; arg++) {
        if (strcmp(argv[arg], "-t") == 0) {
            tracing = true;
        } else if (strcmp(argv[arg], "-e") == 0) {
            encrypted = true;
        } else if (strcmp(argv[arg], "-n") == 0) {
            notEncrypted = true;
        } else if (strcmp(argv[arg], "-l") == 0 && arg + 1 < argc && osReadAddress(argv[arg + 1], &address)) {
            arg++;
        } else if (strcmp(argv[arg], "-p") == 0 && arg + 1 < argc) {
            arg++;
            folder = argv[arg];
        } else {
            return usage(argv[0]);
        }
    }
    if (arg < argc) {
        char *end;
        port = strtol(argv[arg], &end, 10);
        if (*end != '\0' || port < 1 || port > 65535) {
            return usage(argv[0]);
        }
    }
    bool local = address >> 24 == 127U;
    if (encrypted && notEncrypted) {
        return usage(argv[0]);
    }
    if (encrypted || (!local && !notEncrypted)) {
        requireEncryption();
    }
    if (!osStart()) {
        fprintf(stderr, "the operating system refuses the network or the signals\n");
        return EXIT_FAILURE;
    }

    const NODE_T *wrong;
    const char *mistake = prepareNodes(&wrong);
    if (mistake != NULL) {
        fprintf(stderr, "node %u:%u \"%s\" %s\n", (unsigned)wrong->space, (unsigned)wrong->id,
                wrong->name != NULL ? wrong->name : "", mistake);
        return EXIT_FAILURE;
    }
    if (!takeCertificate(folder)) {
        return EXIT_FAILURE;
    }
    if (isEncryptionRequired() && !useTrustList(folder)) {
        fprintf(stderr, "the folders trusted and rejected cannot be made in %s\n", folder);
        return EXIT_FAILURE;
    }
    startServer();

    SOCKET_T listener = osListen(address, (uint16_t)port);
    if (listener == NO_SOCKET) {
        return EXIT_FAILURE;
    }
    char where[ADDRESS_SIZE];
    osPrintAddress(address, where);
    nameOfHost(ownName, sizeof ownName);
    ownPort = (uint16_t)port;
    tsInit(&timers, timerTable, TIMER_MAX, now());
    startSubscriptions(&timers);
    startSessions(&timers);
    for (size_t i = 0U; i < CLIENT_MAX; i++) {
        static const OPCUA_INSTANCEDATA_T fresh = OPCUA_INSTANCEDATA_INIT;
        connections[i].socket = NO_SOCKET;
        connections[i].machine = fresh;
        opcuaInitMachine(&connections[i].machine, (OPCUA_INST_ID_T)i);
        connections[i].machine.timerService = &timers;
        opcua(&connections[i].machine, OPCUA_NO_MSG);   /* enters Disconnected, before there is a client */
    }
    if (isEncryptionRequired()) {
        printf("only encrypted connections; src/device/clienthandling.c decides about clients that are not in %s/trusted\n", folder);
    }
    if (!local && !isEncryptionRequired()) {
        printf("WARNING: other computers can connect without encryption, and everybody on the network can read along\n");
    }
    printf("OPC UA server on opc.tcp://%s:%u for %u clients, stop with Ctrl-C\n", where, (unsigned)ownPort, (unsigned)CLIENT_MAX);
    fflush(stdout);

    while (!osStopped()) {
        /* osWait() skips NO_SOCKET: a free connection, or the listener while nobody can be accepted */
        SOCKET_T sockets[1U + CLIENT_MAX];
        bool ready[1U + CLIENT_MAX];
        CONNECTION_T *next = nextPlace();
        sockets[0] = next != NULL ? listener : NO_SOCKET;
        for (size_t i = 0U; i < CLIENT_MAX; i++) {
            sockets[1U + i] = connections[i].socket;
        }
        /* how late a timer may be: more matters for a subscription with a short cycle */
        osWait(sockets, ready, 1U + CLIENT_MAX, isSubscribed() ? 10 : 50);
        for (size_t i = 0U; i < CLIENT_MAX; i++) {
            if (ready[1U + i]) {
                readClient(&connections[i]);
            }
        }
        next = nextPlace();     /* again: one of them may have a session by now */
        if (ready[0] && next != NULL) {
            acceptClient(listener, next);
        }
        pollTimers();
    }
    for (size_t i = 0U; i < CLIENT_MAX; i++) {
        closeConnection((uint8_t)i);
    }
    osClose(listener);
    return EXIT_SUCCESS;
}
