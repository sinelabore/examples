/*
 * What the demo prints; see trace.h.
 *
 * Written by hand. The names of states and events come from the generated tcp_dbg.h.
 */
#include "trace.h"
#include "tcb.h"
#include "tcp_dbg.h"                /* generated; it defines tables, so only this file includes it */

#include <stdio.h>
#include <string.h>

static char held[16384];            /* the lines held back during a step */
static size_t heldLen;
static bool holding;

static void emit(const char *line) {
    size_t n = strlen(line);
    if (holding && heldLen + n < sizeof held) {
        memcpy(held + heldLen, line, n + 1);
        heldLen += n;
    } else {
        fputs(line, stdout);
        fflush(stdout);
    }
}

/* The data as a quoted string, cut after 32 characters. */
static void quote(char *out, const uint8_t *text, size_t len) {
    size_t o = 0;
    out[o++] = '"';
    for (size_t i = 0; i < len && i < 32; i++) {
        if (text[i] == '\n') {
            out[o++] = '\\';
            out[o++] = 'n';
        } else {
            out[o++] = (text[i] >= 32 && text[i] < 127) ? (char)text[i] : '.';
        }
    }
    out[o++] = '"';
    if (len > 32) {
        memcpy(out + o, "...", 3);
        o += 3;
    }
    out[o] = '\0';
}

static const char *address(uint32_t ip, uint16_t port) {
    static char text[2][24];
    static int which;
    which = 1 - which;
    snprintf(text[which], sizeof text[which], "%u.%u.%u.%u:%u", (unsigned)(ip >> 24),
             (unsigned)(ip >> 16 & 0xFFU), (unsigned)(ip >> 8 & 0xFFU), (unsigned)(ip & 0xFFU),
             (unsigned)port);
    return text[which];
}

void traceSegment(TRACE_DIRECTION_T direction, const SEGMENT_T *s, const TCB_T *tcb) {
    bool in = direction == TRACE_IN;
    bool ofConnection = tcb != NULL;
    /* our numbers count from the ISS, theirs from the IRS; their SYN starts at 0 */
    uint32_t seqBase = 0U;
    uint32_t ackBase = 0U;
    if (ofConnection) {
        seqBase = in ? ((s->ctl & CTL_SYN) ? s->seq : tcb->irs) : tcb->iss;
        ackBase = in ? tcb->iss : tcb->irs;
    }
    char line[192];
    char text[72];
    size_t n = 0;

    n += (size_t)snprintf(line + n, sizeof line - n, "%s %-8s", in ? "<-" : "->", segmentCtl(s->ctl));
    if (ofConnection) {
        n += (size_t)snprintf(line + n, sizeof line - n, " seq %-4u", (unsigned)(s->seq - seqBase));
        if (s->ctl & CTL_ACK) {
            n += (size_t)snprintf(line + n, sizeof line - n, " ack %-4u", (unsigned)(s->ack - ackBase));
        } else {
            n += (size_t)snprintf(line + n, sizeof line - n, "         ");
        }
        if (s->len > 0) {
            quote(text, s->text, s->len);
            n += (size_t)snprintf(line + n, sizeof line - n, " %3zu bytes %s", s->len, text);
        }
    }
    if (!ofConnection || (s->ctl & (CTL_SYN | CTL_RST))) {
        n += (size_t)snprintf(line + n, sizeof line - n, "   %s > %s", address(s->srcIp, s->srcPort),
                              address(s->dstIp, s->dstPort));
    }
    while (n > 0 && line[n - 1] == ' ') {
        n--;                                    /* no padding at the end of the line */
    }
    snprintf(line + n, sizeof line - n, "\n");
    emit(line);
}

void traceStepBegin(void) {
    holding = true;
}

void traceStepEnd(TCP_STATES_T before, TCP_EVENT_T event, TCP_STATES_T after, bool taken) {
    const char *from = tcpGetNameByState((unsigned short)before);
    const char *name = event == TCP_NO_MSG ? "timeout" : tcpGetNameByEvent(event);

    holding = false;
    if (!taken) {
        printf("   %s: %s - ignored\n", from, name);
    } else if (after == before) {
        printf("   %s: %s\n", from, name);  /* the state stays */
    } else {
        const char *to = tcpGetNameByState((unsigned short)after);
        printf("   %s --%s--> %s\n", from, name, to);
    }
    fputs(held, stdout);
    held[0] = '\0';
    heldLen = 0;
    fflush(stdout);
}

void traceNote(const char *text) {
    char line[160];
    snprintf(line, sizeof line, "   (%s)\n", text);
    emit(line);                         /* during a step after the segment it is about */
}
