/*
 * One TCP connection, from the side of the generated state machine: everything here ends
 * in a call of tcp(), the function generated from model/tcp.xml.
 *
 * RFC 9293 section 3.10 sorts what happens to a TCP into three kinds of events, and each
 * has its place here:
 *
 *   user calls          OPEN, SEND, CLOSE, ABORT    connOpenPassive(), connSend(), ...
 *   arriving segments   SEGMENT ARRIVES             connPoll() -> segmentArrives()
 *   timeouts            retransmission, retry       connPoll() -> the timer service
 *                       limit, TIME-WAIT
 *
 * The hand-written code validates and classifies calls, segments and timeouts. The generated
 * machine selects the modeled transitions and invokes the actions. This file checks a
 * segment as RFC 9293 section 3.10.7 does for the state the machine is in, and tells the
 * machine what the segment carries: a SYN, a new ACK, the ACK of our SYN or FIN, data, a
 * FIN, a RST, or newly usable send-window space. The state is asked through the generated
 * helpers (tcpIsInListen(), ...), never read from the machine's variables.
 *
 * Written by hand.
 */
#include "connection.h"
#include "segment.h"
#include "tcb.h"
#include "trace.h"
#include "tun.h"

#include "tcp_ext.h"                /* generated: the events */
#include "tcp.h"                    /* generated: the machine */
#include "timer_service.h"          /* the library behind the machine's after() */

#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* TIME-WAIT lasts 2 MSL = 240 s (after(240s) in the model; RFC 9293 takes the MSL as two
   minutes). The timer service runs on a clock this many times faster, so the demo waits
   4 s, and the first retransmission timeout of 1 s takes 17 ms. 1 makes it real time. */
#define CLOCK_SPEEDUP 60U

/* The state machine of the one connection. Its instance data holds the connection's TCB
   (the attribute tcb in model/tcp.xml): the state and the TCB are one object. */
static TCP_INSTANCEDATA_T machine = TCP_INSTANCEDATA_INIT;
static TCB_T *const tcb = &machine.tcb;
static TS_TIMER_T timerTable[TCP_TM_COUNT];
static TS_SERVICE_T timers;

/* The time the timer service sees: milliseconds since the first call, times CLOCK_SPEEDUP.
   A tick of the timer service is a millisecond (TS_TICK_US in timer_service.h). */
static TS_TICKS_T demoClock(void) {
    static struct timespec start;
    static bool started;
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (!started) {
        start = now;
        started = true;
    }
    int64_t ms = (int64_t)(now.tv_sec - start.tv_sec) * 1000 + (now.tv_nsec - start.tv_nsec) / 1000000;
    return (TS_TICKS_T)((uint64_t)ms * CLOCK_SPEEDUP);
}

void connInit(void) {
    tsInit(&timers, timerTable, TCP_TM_COUNT, demoClock());
    tcpInitMachine(&machine, 0U);
    machine.timerService = &timers;
}

/* Hands one message to the generated state machine: an event, and for the two OPEN events
   their parameters (TCP_MSG_T, generated from the model's EventPayloads). True if the
   machine took it. */
static bool dispatchMessage(const TCP_MSG_T *message) {
    TCP_STATES_T before = tcpGetInnermostActiveState(&machine);
    traceStepBegin();
    bool taken = tcp(&machine, message) != 0U;
    traceStepEnd(before, message->msg, tcpGetInnermostActiveState(&machine), taken);
    return taken;
}

/* The same for an event without parameters: all the others. */
static bool dispatch(TCP_EVENT_T event) {
    TCP_MSG_T message;
    memset(&message, 0, sizeof message);
    message.msg = event;
    return dispatchMessage(&message);
}

/* ---------------------------------------------------------------- the user calls */

static bool ipAddress(const char *text, uint32_t *address) {
    struct in_addr a;
    if (text == NULL || address == NULL || inet_pton(AF_INET, text, &a) != 1) {
        return false;
    }
    *address = ntohl(a.s_addr);
    return true;
}

/* OPEN, passive: the event carries our end; the remote end stays open - anyone may
   connect. */
void connOpenPassive(uint16_t localPort) {
    TCP_MSG_T open = { .msg = evPassiveOpen };
    if (!ipAddress(OUR_IP, &open.data.evPassiveOpen.localIp)) {
        traceNote("invalid local IPv4 address");
        return;
    }
    open.data.evPassiveOpen.localPort = localPort;
    (void)dispatchMessage(&open);
}

/* OPEN, active: the event carries both ends. */
bool connOpenActive(uint16_t localPort, const char *remoteIp, uint16_t remotePort) {
    TCP_MSG_T open = { .msg = evActiveOpen };
    if (!ipAddress(OUR_IP, &open.data.evActiveOpen.localIp)
        || !ipAddress(remoteIp, &open.data.evActiveOpen.remoteIp)) {
        traceNote("invalid IPv4 address");
        return false;
    }
    open.data.evActiveOpen.localPort = localPort;
    open.data.evActiveOpen.remotePort = remotePort;
    return dispatchMessage(&open);
}

/* The data is queued, and the machine decides: ESTABLISHED and CLOSE-WAIT send it, the
   closing states refuse it ("connection closing", RFC 9293 section 3.10.2), and then the
   data is taken back. */
bool connSend(const char *data, size_t len) {
    if (len > BUFFER_SIZE - tcb->sendLen) {
        return false;
    }
    memcpy(tcb->sendBuf + tcb->sendLen, data, len);
    tcb->sendLen += len;
    if (dispatch(evSend)) {
        return true;
    }
    tcb->sendLen -= len;
    return false;
}

/* RECEIVE needs no event: the data is in the buffer once the machine has delivered it. */
size_t connReceive(char *buffer, size_t size) {
    size_t n = tcb->recvLen < size ? tcb->recvLen : size;
    memcpy(buffer, tcb->recvBuf, n);
    memmove(tcb->recvBuf, tcb->recvBuf + n, tcb->recvLen - n);
    tcb->recvLen -= n;
    return n;
}

/* CLOSE. False if the machine does not take it: our side is closed already, or in SynRcvd
   a SEND is still queued - the FIN must come after that data, which goes out once the
   connection stands. */
bool connClose(void) {
    return dispatch(evClose);
}

void connAbort(void) {
    (void)dispatch(evAbort);
}

bool connEstablished(void) {
    return tcpIsInEstablished(&machine) != 0U;
}

bool connPeerHasClosed(void) {
    return tcpIsInCloseWait(&machine) != 0U;
}

bool connClosed(void) {
    return tcpIsInClosed(&machine) != 0U;
}

/* ---------------------------------------------------------------- arriving segments */

/* SEG.LEN: the data, and one for a SYN and one for a FIN, which take a number each. */
static uint32_t segLen(const SEGMENT_T *s) {
    return (uint32_t)s->len + ((s->ctl & CTL_SYN) ? 1U : 0U) + ((s->ctl & CTL_FIN) ? 1U : 0U);
}

static int finishAck(bool newAck, bool windowUpdated);

/* A segment no connection here is waiting for gets a RST (RFC 9293 section 3.10.7.1), so
   the other end learns at once that nobody listens - as at a closed port. */
static void replyReset(const SEGMENT_T *in) {
    SEGMENT_T out;
    if (in->ctl & CTL_RST) {
        traceNote("a RST for no connection: dropped");
        return;
    }
    memset(&out, 0, sizeof out);
    out.srcIp = in->dstIp;
    out.srcPort = in->dstPort;
    out.dstIp = in->srcIp;
    out.dstPort = in->srcPort;
    if (in->ctl & CTL_ACK) {
        out.seq = in->ack;                      /* <SEQ=SEG.ACK><CTL=RST> */
        out.ctl = CTL_RST;
    } else {
        out.seq = 0;                            /* <SEQ=0><ACK=SEG.SEQ+SEG.LEN><CTL=RST,ACK> */
        out.ack = in->seq + segLen(in);
        out.ctl = CTL_RST | CTL_ACK;
    }
    traceNote("no connection for this segment: reset");
    traceSegment(TRACE_OUT, &out, NULL);
    (void)segmentSend(&out);
}

/* Whether the segment belongs to our connection. In LISTEN the remote end is not known
   yet, and a segment from anyone to our port belongs to it. */
static bool belongsToUs(const SEGMENT_T *s) {
    if (tcpIsInClosed(&machine) || s->dstIp != tcb->localIp || s->dstPort != tcb->localPort) {
        return false;
    }
    return tcpIsInListen(&machine) || (s->srcIp == tcb->remoteIp && s->srcPort == tcb->remotePort);
}

/* LISTEN (section 3.10.7.2): only a SYN opens a connection. */
static void inListen(const SEGMENT_T *s) {
    if (s->ctl & CTL_RST) {
        traceNote("a RST in LISTEN: dropped");
    } else if (s->ctl & CTL_ACK) {
        replyReset(s);                          /* we sent nothing it could acknowledge */
    } else if (s->ctl & CTL_SYN) {
        tcb->remoteIp = s->srcIp;                /* now the remote end is known */
        tcb->remotePort = s->srcPort;
        tcb->irs = s->seq;
        tcb->rcvNxt = s->seq + 1U;
        tcbInitialSendWindow(tcb, s->seq, s->ack, s->window);
        (void)dispatch(evRcvSyn);
    } else {
        traceNote("dropped");
    }
}

/* SYN-SENT (section 3.10.7.3): waits for the SYN that acknowledges ours. */
static void inSynSent(const SEGMENT_T *s) {
    bool hasAck = (s->ctl & CTL_ACK) != 0U;
    bool ackOk = hasAck && SEQ_LT(tcb->sndUna, s->ack) && SEQ_LEQ(s->ack, tcb->sndNxt);
    if (hasAck && !ackOk) {
        replyReset(s);                          /* acknowledges something we never sent */
    } else if (s->ctl & CTL_RST) {
        if (ackOk) {
            (void)dispatch(evRcvRst);           /* "connection refused" */
        } else {
            traceNote("a RST without ACK: dropped");
        }
    } else if (s->ctl & CTL_SYN) {
        tcb->irs = s->seq;
        tcb->rcvNxt = s->seq + 1U;
        tcbInitialSendWindow(tcb, s->seq, s->ack, s->window);
        if (ackOk) {
            tcbAcknowledged(tcb, s->ack);
            (void)dispatch(evRcvSynAck);
            (void)finishAck(true, true);
        } else {
            (void)dispatch(evRcvSyn);           /* both ends opened at the same time */
        }
    } else {
        traceNote("dropped");
    }
}

/* Whether an ACK that moves SND.UNA from una to ack acknowledges sequence number x. */
static bool acknowledges(uint32_t una, uint32_t ack, uint32_t x) {
    return SEQ_LEQ(una, x) && SEQ_LT(x, ack);
}

/* New ACKs drive the RFC 6298 timer in the model. A newly usable send window lets queued
   data go out; a deferred CLOSE follows only after all of it is on the wire. */
static int finishAck(bool newAck, bool windowUpdated) {
    int events = 0;
    if (newAck) {
        events += dispatch(evRcvAck) ? 1 : 0;
    }
    if ((newAck || windowUpdated) && tcbCanSend(tcb)) {
        events += dispatch(evSendReady) ? 1 : 0;
    }
    if (tcbCloseReady(tcb)) {
        events += dispatch(evClose) ? 1 : 0;
    }
    return events;
}

/* The fifth step (section 3.10.7.4): an ACK that acknowledges something new moves SND.UNA,
   and it may acknowledge our SYN or our FIN. The caller has checked that s->ack is not
   beyond SND.NXT. Returns the number of events the machine took; *newAck tells whether
   the ACK was new. */
static int takeAck(const SEGMENT_T *s, bool *newAck) {
    int events = 0;
    bool windowUpdated = tcbUpdateSendWindow(tcb, s->seq, s->ack, s->window);
    *newAck = SEQ_GT(s->ack, tcb->sndUna);
    if (*newAck) {
        uint32_t una = tcb->sndUna;
        tcbAcknowledged(tcb, s->ack);           /* SND.UNA moves, the data leaves the queue */
        if (acknowledges(una, s->ack, tcb->iss)) {
            events += dispatch(evRcvAckOfSyn) ? 1 : 0;
        }
        if (tcb->finSent && acknowledges(una, s->ack, tcb->finSeq)) {
            events += dispatch(evRcvAckOfFin) ? 1 : 0;
        }
    }
    return events + finishAck(*newAck, windowUpdated);
}

/* Whether a segment starts after RCV.NXT, within our window (RCV.WND): the RFC calls it
   acceptable, though one before it is missing. */
static bool comesEarly(const SEGMENT_T *s) {
    uint32_t window = BUFFER_SIZE - (uint32_t)tcb->recvLen;
    return SEQ_GT(s->seq, tcb->rcvNxt) && SEQ_LT(s->seq, tcb->rcvNxt + window);
}

/* SYN-RECEIVED and the synchronized states (section 3.10.7.4). One segment can carry
   several things; they become events in the RFC's order: the ACK (fifth step), the text
   (seventh), the FIN (eighth). */
static void inOtherStates(const SEGMENT_T *in) {
    SEGMENT_T s = *in;
    int events = 0;

    /* a SYN we already have, from both ends opening at once: the RFC trims it off */
    if ((s.ctl & CTL_SYN) && s.seq + 1U == tcb->rcvNxt) {
        s.ctl &= (uint8_t)~CTL_SYN;
        s.seq++;
    }

    /* TIME-WAIT: "The only thing that can arrive in this state is a retransmission of the
       remote FIN. Acknowledge it, and restart the 2 MSL timeout." (eighth step). It ends
       where RCV.NXT is now, so the sequence check below would only acknowledge it; the
       machine is to see it as the FIN it is. */
    if (tcpIsInTimeWait(&machine) && (s.ctl & CTL_FIN) && !(s.ctl & (CTL_RST | CTL_SYN))
        && s.seq + (uint32_t)s.len + 1U == tcb->rcvNxt) {
        (void)dispatch(evRcvFin);
        return;
    }

    /* first, the sequence number. Only the segment that starts at RCV.NXT is taken. Any
       other is acknowledged and dropped: an old one the peer sent again because our ACK
       did not reach it, or one that came early because one before it was lost - the peer
       sends that one again after our ACK. The RFC wants a segment that comes early held
       for later (SHOULD); this TCP keeps no such queue. Its ACK, though, is taken: the RFC
       accepts a segment within the window and goes on to the fifth step. Without it, a
       lost FIN of the peer would hide every later ACK of the peer, which all start after
       that FIN, and our data would be sent again until we give up. */
    if (s.seq != tcb->rcvNxt) {
        if (s.ctl & CTL_RST) {
            return;
        }
        if (comesEarly(&s) && !(s.ctl & CTL_SYN) && (s.ctl & CTL_ACK)
            && SEQ_LEQ(s.ack, tcb->sndNxt)) {
            bool newAck;
            (void)takeAck(&s, &newAck);
            if (newAck) {
                traceNote("came early: its ACK is taken, the segment acknowledged and dropped");
                sndAck(tcb);
                return;
            }
        }
        traceNote("not the expected sequence number: acknowledged and dropped");
        sndAck(tcb);
        return;
    }
    /* SYN-RECEIVED accepts only an ACK of something we sent. An unacceptable ACK gets a
       reset and leaves the half-open connection in SYN-RECEIVED (section 3.10.7.4). */
    if (tcpIsInSynRcvd(&machine) && (s.ctl & CTL_ACK) && !(s.ctl & CTL_RST)
        && !(SEQ_LT(tcb->sndUna, s.ack) && SEQ_LEQ(s.ack, tcb->sndNxt))) {
        traceNote("unacceptable ACK in SYN-RECEIVED: reset");
        replyReset(&s);
        return;
    }
    /* second, the RST */
    if (s.ctl & CTL_RST) {
        (void)dispatch(evRcvRst);
        return;
    }
    /* third, security: not used here. fourth, a SYN: an error of the other end (RFC 5961
       asks for an ACK) */
    if (s.ctl & CTL_SYN) {
        traceNote("a SYN in a synchronized state: acknowledged and dropped");
        sndAck(tcb);
        return;
    }
    /* fifth, the ACK: is our SYN or our FIN acknowledged now? */
    if (!(s.ctl & CTL_ACK)) {
        traceNote("no ACK bit: dropped");
        return;
    }
    if (SEQ_GT(s.ack, tcb->sndNxt)) {
        traceNote("acknowledges data never sent: acknowledged and dropped");
        sndAck(tcb);
        return;
    }
    bool newAck;
    events += takeAck(&s, &newAck);
    /* Keep only data inside RCV.WND. A FIN beyond the accepted data is outside the window
       too and must be sent again after the window opens. */
    size_t room = BUFFER_SIZE - tcb->recvLen;
    if (s.len > room) {
        s.len = room;
        s.ctl &= (uint8_t)~CTL_FIN;
    }
    /* seventh, the text */
    if (s.len > 0) {
        tcb->segText = s.text;
        tcb->segLen = s.len;
        events += dispatch(evRcvData) ? 1 : 0;
    }
    /* eighth, the FIN - if everything before it has been taken */
    if ((s.ctl & CTL_FIN) && tcb->rcvNxt == s.seq + (uint32_t)s.len) {
        uint32_t beforeFin = tcb->rcvNxt;
        tcb->rcvNxt++;                           /* a FIN takes one sequence number */
        bool taken = dispatch(evRcvFin);
        events += taken ? 1 : 0;
        if (!taken) {
            tcb->rcvNxt = beforeFin;
            traceNote("FIN not accepted in the current state");
        }
    }
    if (events == 0 && s.len == 0 && !(s.ctl & CTL_FIN)) {
        traceNote(newAck ? "no event: it only acknowledges data" : "no event: nothing new");
    }
}

static void segmentArrives(const SEGMENT_T *s) {
    bool ours = belongsToUs(s);
    traceSegment(TRACE_IN, s, ours ? tcb : NULL);
    if (!ours) {
        replyReset(s);                          /* section 3.10.7.1 */
    } else if (tcpIsInListen(&machine)) {
        inListen(s);                            /* section 3.10.7.2 */
    } else if (tcpIsInSynSent(&machine)) {
        inSynSent(s);                           /* section 3.10.7.3 */
    } else {
        inOtherStates(s);                       /* section 3.10.7.4 */
    }
}

/* ---------------------------------------------------------------- the loop's step */

/* One step without event: the machine takes an expired timer. A retransmission shows in
   the TCB: retransmit() counts the tries of the segment. */
static void timeoutStep(void) {
    uint8_t before = tcb->retries;
    (void)dispatch(TCP_NO_MSG);
    if (tcb->retries > before) {
        char note[96];
        snprintf(note, sizeof note, "retransmission %u of this segment; the next timeout after %u s",
                 (unsigned)tcb->retries, (unsigned)(tcb->rto / 1000U));
        traceNote(note);
    }
}

void connPoll(int timeoutMs) {
    SEGMENT_T s;
    TS_TIMEOUT_T expired[TCP_TM_COUNT];

    if (segmentReceive(&s, timeoutMs)) {
        segmentArrives(&s);
    }

    /* An expired timer goes to the machine, which takes it in a step without event. A
       named RTO timeout may be spent when its guard is false, e.g. nothing outstanding in
       Established; the machine therefore steps while a timeout waits, at most once per
       timer. */
    uint16_t n = tsPoll(&timers, demoClock(), expired, TCP_TM_COUNT);
    for (uint16_t i = 0; i < n; i++) {
        tcpSetTimeout(&machine, expired[i].timerId);
    }
    for (unsigned i = 0; i < TCP_TM_COUNT && tcpTimeoutPending(&machine) != 0U; i++) {
        timeoutStep();
    }
}
