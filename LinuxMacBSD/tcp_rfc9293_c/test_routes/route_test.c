/*
 * The test routes of the model check, replayed on the generated state machine, with the
 * values the check found for its guards.
 *
 * make check (codegen -c2) searches every configuration the machine can reach and writes
 * routes through it that together take every transition: check/tcp_tests.csv. Each row is
 * one step of a route, and every route starts in Closed:
 *
 *     Route,From,To,Trigger,ConstraintsFrom,ConstraintsTo,Values
 *     22,Established,Established,evSend (...),,,Established: unacked(instanceVar) = true
 *
 * The guards ask the TCB through queries the model declares (Operations in tcp.xml), each
 * named by a define: UNACKED is unacked(instanceVar). With Z3 (CheckGuardsWithSolver=yes) the
 * check decides the guards over the queries' return types and names, in the column Values,
 * values under which the generated code takes the step: here unacked() true, so that evSend
 * takes [UNACKED].
 *
 * This program reads the file and runs each route on a new machine. Before a step, the
 * queries get the step's values; the stubs below return them. Then it sends the event or
 * lets the simulated clock run that long, and checks that the machine took exactly one step
 * and is in the state the route names. A query the code asks and the step names no value
 * for fails the step, and so does a state constraint, which it cannot check.
 *
 * What the guards mean is not in this program: it knows the names of the queries, which
 * the generated tcp.h declares, and a query the model adds stops the link until it has a
 * stub here. What the queries compute is src/queries.c; the protocol test and the self-test
 * run it with the real TCB.
 *
 * The actions are stubs that do nothing. The search takes a duration written as an
 * expression, after(TCB->rto ms), as 1 s; the TCB's RTO stays at 1000 ms.
 *
 *   make route-test    the routes in check/tcp_tests.csv
 *   make check         writes them anew from the model (needs CODEGEN_PATH and Z3)
 *
 * Written by hand.
 */
#include <stdint.h>                 /* before tcp_ext.h: the OPEN events' fields are uint32_t, ... */
#include "tcp_ext.h"
#include "tcp.h"
#include "tcp_dbg.h"
#include "tcb.h"
#include "timer_service.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- the stubs */

void createTcb(TCB_T *tcb, uint32_t localIp, uint16_t localPort, uint32_t remoteIp,
               uint16_t remotePort) {
    (void)tcb;
    (void)localIp;
    (void)localPort;
    (void)remoteIp;
    (void)remotePort;
}

#define STUB(action) void action(TCB_T *tcb) { (void)tcb; }
STUB(preparePassiveSyn)
STUB(deleteTcb)
STUB(sndSyn)
STUB(sndSynAck)
STUB(sndAck)
STUB(sndFin)
STUB(sndRst)
STUB(sndData)
STUB(deliverData)
STUB(deferClose)
STUB(retransmit)
STUB(retransmissionLimit)

/* ---------------------------------------------------------------- the queries */

/* The values the current step names, by the query's name: unacked(instanceVar) = true is
   unacked, 1. The generated code passes every query the machine, so the name is enough. */
#define MAX_VALUES 8
#define NAME_SIZE 64
static struct {
    char query[NAME_SIZE];
    long long value;
} values[MAX_VALUES];
static size_t valueCount;
static char unnamed[NAME_SIZE];     /* the first query the code asked without a value */

static long long valueOf(const char *query) {
    for (size_t i = 0; i < valueCount; i++) {
        if (strcmp(values[i].query, query) == 0) {
            return values[i].value;
        }
    }
    if (unnamed[0] == '\0') {
        snprintf(unnamed, sizeof unnamed, "%s", query);
    }
    return 0;
}

/* The queries the model declares, as the generated tcp.h names them. */
#define QUERY(name) \
    bool name(TCP_INSTANCEDATA_T *const instanceVar) { (void)instanceVar; return valueOf(#name) != 0; }
QUERY(unacked)
QUERY(unsent)
QUERY(retriesLeft)
QUERY(remoteKnown)
QUERY(activeOpen)
QUERY(nothingQueued)

/* ---------------------------------------------------------------- the machine */

static TS_TIMER_T timerTable[TCP_TM_COUNT];
static TS_SERVICE_T timers;
static TS_TICKS_T clockMs;          /* the simulated clock: a tick of the timer service is 1 ms */
static TCP_INSTANCEDATA_T machine;

static void newMachine(void) {
    clockMs = 0;
    tsInit(&timers, timerTable, TCP_TM_COUNT, clockMs);
    TCP_INSTANCEDATA_T fresh = TCP_INSTANCEDATA_INIT;     /* with an empty TCB */
    machine = fresh;
    tcpInitMachine(&machine, 0U);
    machine.timerService = &timers;
    machine.tcb.rto = 1000U;        /* the duration the search took for after(TCB->rto ms) */
}

/* An event as a message, the OPEN events with zeros; whether the machine took it. */
static bool send(TCP_EVENT_T event) {
    TCP_MSG_T message;
    memset(&message, 0, sizeof message);
    message.msg = event;
    return tcp(&machine, &message) != 0U;
}

/* One millisecond of the simulated clock, as connPoll() runs it: the expired timers go to
   the machine, which takes one in each step without event. Returns the steps it took. */
static unsigned tick(void) {
    TS_TIMEOUT_T expired[TCP_TM_COUNT];
    unsigned taken = 0U;
    clockMs++;
    uint16_t n = tsPoll(&timers, clockMs, expired, TCP_TM_COUNT);
    for (uint16_t i = 0; i < n; i++) {
        tcpSetTimeout(&machine, expired[i].timerId);
    }
    for (unsigned i = 0; i < TCP_TM_COUNT && tcpTimeoutPending(&machine) != 0U; i++) {
        taken += send(TCP_NO_MSG) ? 1U : 0U;
    }
    return taken;
}

static const char *stateNow(void) {
    return tcpGetNameByState(tcpGetInnermostActiveState(&machine));
}

/* ---------------------------------------------------------------- the routes file */

enum { ROUTE, FROM, TO, TRIGGER, CONSTRAINTS_FROM, CONSTRAINTS_TO, VALUES, FIELDS };
#define FIELD_SIZE 256
#define MAX_WAIT_MS 86400000UL      /* a day: no route of this machine waits longer */

/* A line of the file into its fields. A field holding a comma is in quotes, and a quote
   inside one is doubled. False if the line does not have exactly FIELDS fields, or a field
   is too long. */
static bool splitLine(const char *line, char field[FIELDS][FIELD_SIZE]) {
    int f = 0;
    size_t len = 0;
    bool quoted = false;
    field[0][0] = '\0';
    for (const char *p = line; *p != '\0' && *p != '\n' && *p != '\r'; p++) {
        if (quoted && *p == '"') {
            if (p[1] != '"') {
                quoted = false;
                continue;
            }
            p++;                            /* "" inside quotes: one " */
        } else if (!quoted && *p == '"' && len == 0) {
            quoted = true;
            continue;
        } else if (!quoted && *p == ',') {
            if (++f == FIELDS) {
                return false;
            }
            len = 0;
            field[f][0] = '\0';
            continue;
        }
        if (len + 1U >= FIELD_SIZE) {
            return false;
        }
        field[f][len++] = *p;
        field[f][len] = '\0';
    }
    return !quoted && f == FIELDS - 1;
}

/* A step, as its trigger names it. */
typedef struct {
    bool isWait;                    /* time passes, ... */
    unsigned long waitMs;           /* ... this long; */
    TCP_EVENT_T event;              /* or this event comes */
    char guard[FIELD_SIZE];         /* the text in [...], "" if there is none */
} STEP_T;

/* The event of that name, from the names the generator wrote into tcp_dbg.h. */
static bool eventNamed(const char *name, size_t len, TCP_EVENT_T *event) {
    for (size_t i = 0; i < sizeof tcp_event_values / sizeof tcp_event_values[0]; i++) {
        TCP_EVENT_T e = (TCP_EVENT_T)tcp_event_values[i];
        const char *n = tcpGetNameByEvent(e);
        if (e != TCP_NO_MSG && strlen(n) == len && strncmp(n, name, len) == 0) {
            *event = e;
            return true;
        }
    }
    return false;
}

/* "evRcvSyn", "evSend (Established: evSend[UNACKED])", "wait 1000 ms, rtoTimer: ...[else]" */
static bool readTrigger(const char *text, STEP_T *step) {
    memset(step, 0, sizeof *step);
    const char *open = strchr(text, '[');
    if (open != NULL) {             /* up to the matching ]: a guard may index an array */
        const char *close = open;
        int depth = 0;
        for (; *close != '\0'; close++) {
            depth += *close == '[' ? 1 : *close == ']' ? -1 : 0;
            if (depth == 0) {
                break;
            }
        }
        size_t len = (size_t)(close - open) - 1U;
        if (*close != ']' || len >= sizeof step->guard) {
            return false;
        }
        memcpy(step->guard, open + 1, len);
        step->guard[len] = '\0';
    }
    if (strncmp(text, "wait ", 5) == 0) {
        char *end;
        step->isWait = true;
        step->waitMs = strtoul(text + 5, &end, 10);
        return end != text + 5 && strncmp(end, " ms", 3) == 0 && step->waitMs <= MAX_WAIT_MS;
    }
    size_t len = strcspn(text, " [");
    return len > 0 && eventNamed(text, len, &step->event);
}

/* ---------------------------------------------------------------- a step */

static char why[1024];              /* what went wrong in the last step */

/* The column Values into values[]: "where: q(x) = v, r(x) = w; where: ...", a part for each
   decision of the step, with its state or timer in front. A value is true, false or a whole
   number. False, with why, if the text is not in that form or two parts disagree. */
static bool readValues(const char *text) {
    char copy[FIELD_SIZE];
    valueCount = 0;
    snprintf(copy, sizeof copy, "%s", text);
    char *decision = copy;
    while (*decision != '\0') {
        char *nextDecision = strstr(decision, "; ");
        if (nextDecision != NULL) {
            *nextDecision = '\0';
            nextDecision += 2;
        }
        char *assignment = strstr(decision, ": ");
        if (assignment == NULL) {
            snprintf(why, sizeof why, "values this test does not understand: %s", text);
            return false;
        }
        assignment += 2;
        while (assignment != NULL) {
            char *nextAssignment = strstr(assignment, ", ");
            if (nextAssignment != NULL) {
                *nextAssignment = '\0';
                nextAssignment += 2;
            }
            char *equals = strstr(assignment, " = ");
            size_t len = equals == NULL ? 0U : strcspn(assignment, "( ");
            if (equals == NULL || len == 0U || len >= NAME_SIZE || valueCount == MAX_VALUES) {
                snprintf(why, sizeof why, "values this test does not understand: %s", text);
                return false;
            }
            const char *v = equals + 3;
            char *end = NULL;
            long long value = strcmp(v, "true") == 0 ? 1 : strcmp(v, "false") == 0 ? 0
                              : strtoll(v, &end, 10);
            if (end != NULL && (end == v || *end != '\0')) {
                snprintf(why, sizeof why, "values this test does not understand: %s", text);
                return false;
            }
            char query[NAME_SIZE];
            memcpy(query, assignment, len);
            query[len] = '\0';
            for (size_t i = 0; i < valueCount; i++) {
                if (strcmp(values[i].query, query) == 0 && values[i].value != value) {
                    snprintf(why, sizeof why, "two values for %s in one step: %s", query, text);
                    return false;
                }
            }
            memcpy(values[valueCount].query, query, sizeof query);
            values[valueCount++].value = value;
            assignment = nextAssignment;
        }
        decision = nextDecision != NULL ? nextDecision : decision + strlen(decision);
    }
    return true;
}
static char path[4096];             /* the route so far: Closed -evActiveOpen-> SynSent ... */

static void addToPath(const char *format, const char *a, const char *b, const char *c) {
    size_t len = strlen(path);
    if (len < sizeof path) {
        snprintf(path + len, sizeof path - len, format, a, b, c);
    }
}

/* One row of the file on the machine: its values, its trigger, and the check. */
static bool runStep(char field[FIELDS][FIELD_SIZE]) {
    STEP_T step;
    if (field[CONSTRAINTS_FROM][0] != '\0' || field[CONSTRAINTS_TO][0] != '\0') {
        snprintf(why, sizeof why, "a state constraint, which this test cannot check: %s / %s",
                 field[CONSTRAINTS_FROM], field[CONSTRAINTS_TO]);
        return false;
    }
    if (strcmp(stateNow(), field[FROM]) != 0) {
        snprintf(why, sizeof why, "the machine is in %s, not in %s", stateNow(), field[FROM]);
        return false;
    }
    if (!readTrigger(field[TRIGGER], &step)) {
        snprintf(why, sizeof why, "a trigger this test does not understand: %s", field[TRIGGER]);
        return false;
    }
    if (!readValues(field[VALUES])) {
        return false;
    }
    unnamed[0] = '\0';

    unsigned taken = 0U;
    char waited[32];
    if (step.isWait) {
        for (unsigned long ms = 0; ms < step.waitMs; ms++) {
            taken += tick();
        }
        snprintf(waited, sizeof waited, "%lu ms", step.waitMs);
    }
    else {
        taken = send(step.event) ? 1U : 0U;
    }
    addToPath(step.guard[0] != '\0' ? " -%s[%s]-> %s" : " -%s%s-> %s",
              step.isWait ? waited : tcpGetNameByEvent(step.event), step.guard, stateNow());
    if (unnamed[0] != '\0') {
        snprintf(why, sizeof why, "the code asked %s(), for which the step names no value%s",
                 unnamed, field[VALUES][0] == '\0' ? " (make check writes values with Z3 only)" : "");
        return false;
    }
    if (taken != 1U || strcmp(stateNow(), field[TO]) != 0) {
        snprintf(why, sizeof why, "%u steps taken and in %s; the route: 1 step, to %s", taken,
                 stateNow(), field[TO]);
        return false;
    }
    return true;
}

/* ---------------------------------------------------------------- the routes */

#define MAX_SEEN 256
static char seen[MAX_SEEN][3 * FIELD_SIZE];     /* the different steps: From, To, trigger */
static size_t seenCount;

static void remember(char field[FIELDS][FIELD_SIZE]) {
    char key[3 * FIELD_SIZE];
    snprintf(key, sizeof key, "%s|%s|%s", field[FROM], field[TO], field[TRIGGER]);
    for (size_t i = 0; i < seenCount; i++) {
        if (strcmp(seen[i], key) == 0) {
            return;
        }
    }
    if (seenCount < MAX_SEEN) {
        memcpy(seen[seenCount++], key, sizeof key);
    }
}

static void reportRoute(long route, bool ok, unsigned failedLine) {
    printf("  %s  route %2ld  %s\n", ok ? "ok  " : "FAIL", route, path);
    if (!ok) {
        printf("        line %u: %s\n", failedLine, why);
    }
}

int main(int argc, char **argv) {
    static const char header[] = "Route,From,To,Trigger,ConstraintsFrom,ConstraintsTo,Values";
    char line[1024];
    char field[FIELDS][FIELD_SIZE];

    if (argc != 2) {
        fprintf(stderr, "usage: %s check/tcp_tests.csv\n", argv[0]);
        return 2;
    }
    FILE *file = fopen(argv[1], "r");
    if (file == NULL) {
        fprintf(stderr, "%s: cannot read %s; make check writes it\n", argv[0], argv[1]);
        return 2;
    }
    if (fgets(line, sizeof line, file) == NULL || strncmp(line, header, strlen(header)) != 0) {
        fprintf(stderr, "%s: %s does not start with the line %s\n", argv[0], argv[1], header);
        fclose(file);
        return 2;
    }

    printf("The test routes of the model check, from %s\n", argv[1]);
    long route = -1;
    bool routeOk = true;
    unsigned lineNo = 1U, failedLine = 0U, routes = 0U, steps = 0U, failedRoutes = 0U;
    while (fgets(line, sizeof line, file) != NULL) {
        lineNo++;
        char *end = NULL;
        long number = 0;
        bool whole = strchr(line, '\n') != NULL || feof(file);
        if (whole && strspn(line, "\r\n") == strlen(line)) {
            continue;                       /* an empty line */
        }
        if (whole && splitLine(line, field)) {
            number = strtol(field[ROUTE], &end, 10);
        }
        if (end == NULL || end == field[ROUTE] || *end != '\0' || number < 0) {
            fprintf(stderr, "%s:%u: not a step of a route\n", argv[1], lineNo);
            fclose(file);
            return 2;
        }
        if (number != route) {              /* a new route, on a new machine */
            if (route >= 0) {
                reportRoute(route, routeOk, failedLine);
            }
            route = number;
            routes++;
            routeOk = true;
            newMachine();
            snprintf(path, sizeof path, "%s", stateNow());
        }
        if (!routeOk) {
            continue;                       /* the rest of a failed route */
        }
        steps++;
        remember(field);
        if (!runStep(field)) {
            routeOk = false;
            failedLine = lineNo;
            failedRoutes++;
        }
    }
    fclose(file);
    if (route < 0) {
        fprintf(stderr, "%s: %s holds no routes\n", argv[0], argv[1]);
        return 2;
    }
    reportRoute(route, routeOk, failedLine);

    printf("\n%u routes, %u steps, %zu%s different transitions", routes, steps, seenCount,
           seenCount == MAX_SEEN ? " or more" : "");
    if (failedRoutes > 0U) {
        printf(", %u routes failed", failedRoutes);
    }
    printf("\n%s\n", failedRoutes == 0U ? "PASS" : "FAIL");
    return failedRoutes == 0U ? 0 : 1;
}
