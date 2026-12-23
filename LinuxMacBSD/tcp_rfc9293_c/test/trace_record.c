/*
 * The record of the self-test; see trace_record.h.
 *
 * Written by hand.
 */
#include "trace_record.h"
#include "trace.h"

#include <string.h>

/* The real trace, trace.c built with these names (Makefile). */
void traceStepEndReal(TCP_STATES_T before, TCP_EVENT_T event, TCP_STATES_T after, bool taken);
void traceNoteReal(const char *text);

/* Generated, in tcp_dbg.h, which only trace.c includes: it defines the function. */
const char *tcpGetNameByState(unsigned short state);

static char states[256];
static unsigned retransmissions;
static unsigned earlyAcks;

/* Whether text starts with prefix. */
static bool startsWith(const char *text, const char *prefix) {
    return strncmp(text, prefix, strlen(prefix)) == 0;
}

void traceStepEnd(TCP_STATES_T before, TCP_EVENT_T event, TCP_STATES_T after, bool taken) {
    traceStepEndReal(before, event, after, taken);
    if (taken && after != before) {
        const char *to = tcpGetNameByState((unsigned short)after);
        if (strlen(states) + strlen(to) + 2 < sizeof states) {
            if (states[0] != '\0') {
                strcat(states, " ");
            }
            strcat(states, to);
        }
    }
}

/* The remarks of connection.c that count: timeoutStep() and the segment that comes early. */
void traceNote(const char *text) {
    traceNoteReal(text);
    if (startsWith(text, "retransmission ")) {
        retransmissions++;
    } else if (startsWith(text, "came early:")) {
        earlyAcks++;
    }
}

void recordClear(void) {
    states[0] = '\0';
    retransmissions = 0;
    earlyAcks = 0;
}

const char *recordStates(void) {
    return states;
}

unsigned recordRetransmissions(void) {
    return retransmissions;
}

unsigned recordEarlyAcks(void) {
    return earlyAcks;
}
