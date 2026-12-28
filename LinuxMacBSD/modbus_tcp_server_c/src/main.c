/*
 * A Modbus TCP server: the sockets around the generated state machine.
 *
 *     ./modbus_server [-t] [port]   default 1502, on this computer only (127.0.0.1)
 *
 * With -t it prints the trace: the transitions taken and the way through the activities.
 *
 * This file knows nothing of Modbus. It turns what happens on the sockets into the events
 * evConnected, evData and evClosed, and hands timeouts to the machine. How many bytes it
 * reads is decided by the machine: never more than the attribute wanted says.
 *
 * Every client has its own instance of the machine. They all run in this one loop, one event
 * after the other, so the registers they share need no lock. No call on a socket may wait: it
 * would stop all of them.
 */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "modbus_ext.h"
#include "modbus.h"
#include "modbus_dbg.h"
#include "connection.h"
#include "registers.h"

#define CLIENT_MAX 8U           /* one more waits in the queue of listen() until one leaves */
#define TIMER_MAX (CLIENT_MAX * MODBUS_TM_COUNT)

typedef struct {
    int socket;                 /* -1: free */
    MODBUS_INSTANCEDATA_T machine;      /* its inst_id is the index in connections */
} CONNECTION_T;

static CONNECTION_T connections[CLIENT_MAX];
static TS_TIMER_T timerTable[TIMER_MAX];
static TS_SERVICE_T timers;
static volatile sig_atomic_t stop;
static bool tracing;            /* option -t */

static void onSignal(int number) {
    (void)number;
    stop = 1;
}

/* Milliseconds; a tick of the timer service (TS_TICK_US). */
static TS_TICKS_T now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (TS_TICKS_T)((uint64_t)t.tv_sec * 1000U + (uint64_t)t.tv_nsec / 1000000U);
}

/* One step of a machine, printed with its inst_id when it changes the state. */
static void dispatch(MODBUS_INSTANCEDATA_T *machine, MODBUS_EVENT_T event) {
    MODBUS_STATES_T before = modbusGetInnermostActiveState(machine);
    modbus(machine, event);
    MODBUS_STATES_T after = modbusGetInnermostActiveState(machine);
    if (after != before) {
        printf("[%u] %s -> %s\n", (unsigned)machine->inst_id, modbusGetNameByState(before), modbusGetNameByState(after));
        fflush(stdout);
    }
}

/* ------------------------------------------------------------ what a machine asks */

void sendReply(uint8_t id, const ADU_T *reply) {
    int client = connections[id].socket;
    size_t sent = 0U;
    while (sent < reply->count) {
        ssize_t n = send(client, reply->bytes + sent, reply->count - sent, 0);
        if (n < 0 && errno == EINTR) {
            continue;
        }
        if (n <= 0) {
            /* The client has left, or it does not read its replies and the buffer is full. The
             * next read then says that the connection is closed: evClosed. */
            shutdown(client, SHUT_RDWR);
            return;
        }
        sent += (size_t)n;
    }
    updateInputRegister(INPUT_REPLIES, (uint16_t)(readInputRegister(INPUT_REPLIES) + 1U));
}

void closeConnection(uint8_t id) {
    if (connections[id].socket >= 0) {
        close(connections[id].socket);
        connections[id].socket = -1;
    }
}

/* ------------------------------------------------------------ the trace (codegen -Trace) */

/* A transition was taken, in the words of the model. The call comes after the actions, so the
 * activities they run are printed before it. */
void modbusTraceEvent(uint16_t inst_id, uint16_t evt) {
    if (tracing && evt < MODBUS_TRACE_EVENT_LEN) {
        printf("[%u]   %s\n", (unsigned)inst_id, modbusTraceEvents[evt]);
    }
}

/* An activity starts, takes a branch or ends. */
void modbusTraceActivity(uint16_t inst_id, uint16_t id) {
    if (tracing && id < MODBUS_TRACE_ACTIVITY_LEN) {
        printf("[%u]     %s\n", (unsigned)inst_id, modbusTraceActivities[id]);
    }
}

/* ------------------------------------------------------------ the sockets */

static bool setNonBlocking(int s) {
    int flags = fcntl(s, F_GETFL);
    return flags >= 0 && fcntl(s, F_SETFL, flags | O_NONBLOCK) >= 0;
}

static int listenOn(uint16_t port) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    struct sockaddr_in here;
    memset(&here, 0, sizeof here);
    here.sin_family = AF_INET;
    here.sin_port = htons(port);
    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (s < 0 || setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) < 0
            || bind(s, (struct sockaddr *)&here, sizeof here) < 0 || listen(s, 4) < 0
            || !setNonBlocking(s)) {
        perror("cannot listen");
        exit(EXIT_FAILURE);
    }
    return s;
}

static CONNECTION_T *freeConnection(void) {
    for (size_t i = 0U; i < CLIENT_MAX; i++) {
        if (connections[i].socket < 0) {
            return &connections[i];
        }
    }
    return NULL;
}

static void acceptClient(int listener, CONNECTION_T *connection) {
    int client = accept(listener, NULL, NULL);
    if (client < 0) {
        return;
    }
    if (!setNonBlocking(client)) {
        close(client);
        return;
    }
    connection->socket = client;
    dispatch(&connection->machine, evConnected);
}

static void readClient(CONNECTION_T *connection) {
    MODBUS_INSTANCEDATA_T *machine = &connection->machine;
    /* wanted is more than received whenever the machine waits for data */
    ssize_t n = recv(connection->socket, machine->request.bytes + machine->received,
            (size_t)(machine->wanted - machine->received), 0);
    if (n > 0) {
        machine->received = (uint16_t)(machine->received + n);
        dispatch(machine, evData);
    } else if (n == 0 || (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)) {
        dispatch(machine, evClosed);
    }
}

/* Every timeout goes to the machine that started the timer. */
static void pollTimers(void) {
    TS_TIMEOUT_T expired[TIMER_MAX];
    uint16_t n = tsPoll(&timers, now(), expired, TIMER_MAX);
    for (size_t c = 0U; c < CLIENT_MAX; c++) {
        MODBUS_INSTANCEDATA_T *machine = &connections[c].machine;
        for (uint16_t i = 0U; i < n; i++) {
            if (expired[i].machine == machine) {
                modbusSetTimeout(machine, expired[i].timerId);
            }
        }
        if (modbusTimeoutPending(machine) != 0U) {
            dispatch(machine, MODBUS_NO_MSG);
        }
    }
}

int main(int argc, char *argv[]) {
    long port = 1502;
    int arg = 1;
    if (arg < argc && strcmp(argv[arg], "-t") == 0) {
        tracing = true;
        arg++;
    }
    if (arg < argc) {
        char *end;
        port = strtol(argv[arg], &end, 10);
        if (*end != '\0' || port < 1 || port > 65535) {
            fprintf(stderr, "usage: %s [-t] [port]\n", argv[0]);
            return EXIT_FAILURE;
        }
    }
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = onSignal;
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);
    signal(SIGPIPE, SIG_IGN);

    int listener = listenOn((uint16_t)port);
    registersInit();
    tsInit(&timers, timerTable, TIMER_MAX, now());
    for (size_t i = 0U; i < CLIENT_MAX; i++) {
        static const MODBUS_INSTANCEDATA_T fresh = MODBUS_INSTANCEDATA_INIT;
        connections[i].socket = -1;
        connections[i].machine = fresh;
        modbusInitMachine(&connections[i].machine, (MODBUS_INST_ID_T)i);
        connections[i].machine.timerService = &timers;
    }
    printf("Modbus TCP server on 127.0.0.1:%ld for %u clients, stop with Ctrl-C\n", port, (unsigned)CLIENT_MAX);
    fflush(stdout);

    TS_TICKS_T started = now();
    while (stop == 0) {
        /* poll() skips a negative socket: a free connection, or the listener while none is free */
        struct pollfd p[1U + CLIENT_MAX];
        CONNECTION_T *next = freeConnection();
        p[0] = (struct pollfd){ .fd = next != NULL ? listener : -1, .events = POLLIN };
        for (size_t i = 0U; i < CLIENT_MAX; i++) {
            p[1U + i] = (struct pollfd){ .fd = connections[i].socket, .events = POLLIN };
        }
        int ready = poll(p, 1U + CLIENT_MAX, 50);
        uint16_t uptime = (uint16_t)((TS_TICKS_T)(now() - started) / 1000U);
        updateInputRegister(INPUT_UPTIME, uptime);
        updateDiscreteInput(INPUT_BLINK, uptime % 2U == 1U);
        updateDiscreteInput(INPUT_FEEDBACK, readCoil(0U));
        for (size_t i = 0U; ready > 0 && i < CLIENT_MAX; i++) {
            if (p[1U + i].revents != 0) {
                readClient(&connections[i]);
            }
        }
        if (ready > 0 && p[0].revents != 0) {
            acceptClient(listener, next);
        }
        pollTimers();
    }
    for (size_t i = 0U; i < CLIENT_MAX; i++) {
        closeConnection((uint8_t)i);
    }
    close(listener);
    return EXIT_SUCCESS;
}
