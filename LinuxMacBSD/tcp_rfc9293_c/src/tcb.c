/*
 * The actions the generated state machine calls, and the TCB they work on; see tcb.h.
 *
 * Written by hand.
 */
#include "tcb.h"
#include "segment.h"
#include "trace.h"

#include <stdio.h>
#include <string.h>


/* A new initial sequence number. Random bytes are adequate for this educational endpoint;
   a production TCP uses the clock-driven, keyed construction of RFC 9293 section 3.4.1. */
static uint32_t newIss(void) {
    uint32_t iss = 0;
    FILE *random = fopen("/dev/urandom", "rb");
    if (random != NULL) {
        if (fread(&iss, sizeof iss, 1, random) != 1) {
            iss = 0;
        }
        fclose(random);
    }
    return iss;
}

/* Sends one segment of this connection. The window is the room left in the receive
   buffer (RCV.WND). */
static void transmit(const TCB_T *tcb, uint8_t ctl, uint32_t seq, const uint8_t *text, size_t len) {
    SEGMENT_T s;
    memset(&s, 0, sizeof s);
    s.srcIp = tcb->localIp;
    s.srcPort = tcb->localPort;
    s.dstIp = tcb->remoteIp;
    s.dstPort = tcb->remotePort;
    s.seq = seq;
    s.ack = (ctl & CTL_ACK) ? tcb->rcvNxt : 0U;
    s.ctl = ctl;
    s.window = (uint16_t)(BUFFER_SIZE - tcb->recvLen);
    s.text = text;
    s.len = len;
    traceSegment(TRACE_OUT, &s, tcb);
    segmentSend(&s);
}

/* A new oldest segment starts with no retransmissions. The current RTO is retained: without
   an RTT measurement RFC 6298 does not allow an ACK to collapse a backed-off RTO. */
static void firstTry(TCB_T *tcb) {
    tcb->retries = 0;
}

/* A new handshake on this TCB. Keep the two sockets and the window learned from the
   incoming SYN, but do not reuse an ISS or queued data from an earlier half-open attempt. */
void preparePassiveSyn(TCB_T *tcb) {
    uint32_t previousIss = tcb->iss;
    tcb->iss = newIss();
    if (tcb->iss == previousIss) {
        tcb->iss++;
    }
    tcb->sndUna = tcb->iss;
    tcb->sndNxt = tcb->iss;
    tcb->sendSeq = tcb->iss + 1U;
    tcb->synCtl = 0U;
    tcb->activeOpen = false;
    tcb->finSent = false;
    tcb->finSeq = 0U;
    tcb->closePending = false;
    tcb->sendLen = 0U;
    tcb->sendSent = 0U;
    tcb->recvLen = 0U;
    tcb->segText = NULL;
    tcb->segLen = 0U;
    tcb->rto = RTO_INITIAL_MS;
    firstTry(tcb);
}

void createTcb(TCB_T *tcb, uint32_t localIp, uint16_t localPort, uint32_t remoteIp,
               uint16_t remotePort) {
    memset(tcb, 0, sizeof *tcb);
    tcb->localIp = localIp;
    tcb->localPort = localPort;
    tcb->remoteIp = remoteIp;
    tcb->remotePort = remotePort;
    tcb->iss = newIss();
    tcb->sndUna = tcb->iss;
    tcb->sndNxt = tcb->iss;
    tcb->sendSeq = tcb->iss + 1U;               /* the data starts after the SYN */
    tcb->rto = RTO_INITIAL_MS;
}

void deleteTcb(TCB_T *tcb) {
    memset(tcb, 0, sizeof *tcb);
}

void sndSyn(TCB_T *tcb) {
    tcb->synCtl = CTL_SYN;
    tcb->activeOpen = true;                     /* our SYN is the first */
    firstTry(tcb);
    transmit(tcb, CTL_SYN, tcb->iss, NULL, 0);
    tcb->sndNxt = tcb->iss + 1U;                /* a SYN takes one sequence number */
}

void sndSynAck(TCB_T *tcb) {
    tcb->synCtl = CTL_SYN | CTL_ACK;
    firstTry(tcb);
    transmit(tcb, CTL_SYN | CTL_ACK, tcb->iss, NULL, 0);
    tcb->sndNxt = tcb->iss + 1U;
}

void sndAck(TCB_T *tcb) {
    transmit(tcb, CTL_ACK, tcb->sndNxt, NULL, 0);
}

void sndFin(TCB_T *tcb) {
    tcb->closePending = false;
    tcb->finSent = true;
    tcb->finSeq = tcb->sndNxt;
    transmit(tcb, CTL_FIN | CTL_ACK, tcb->sndNxt, NULL, 0);
    tcb->sndNxt++;                              /* a FIN takes one sequence number too */
}

void sndRst(TCB_T *tcb) {
    transmit(tcb, CTL_RST, tcb->sndNxt, NULL, 0);
}

/* Sends queued data up to the peer's advertised window. It stays in sendBuf until it is
   acknowledged, for retransmit(). Window scaling and zero-window probes are out of scope. */
void sndData(TCB_T *tcb) {
    while (tcb->sendSent < tcb->sendLen) {
        uint32_t flight = tcb->sndNxt - tcb->sndUna;
        uint32_t usable = tcb->sndWnd > flight ? tcb->sndWnd - flight : 0U;
        if (usable == 0U) {
            break;
        }
        size_t left = tcb->sendLen - tcb->sendSent;
        size_t n = left < MSS ? left : MSS;
        if (n > usable) {
            n = usable;
        }
        transmit(tcb, CTL_PSH | CTL_ACK, tcb->sndNxt, tcb->sendBuf + tcb->sendSent, n);
        tcb->sndNxt += (uint32_t)n;
        tcb->sendSent += n;
    }
}

void deferClose(TCB_T *tcb) {
    tcb->closePending = true;
}

/* RCV.NXT moves over the data taken (RFC 9293 section 3.10.7.4, seventh step). The peer
   sends no more than our window, so all of it fits. */
void deliverData(TCB_T *tcb) {
    size_t room = BUFFER_SIZE - tcb->recvLen;
    size_t n = tcb->segLen < room ? tcb->segLen : room;
    memcpy(tcb->recvBuf + tcb->recvLen, tcb->segText, n);
    tcb->recvLen += n;
    tcb->rcvNxt += (uint32_t)n;
}

/* RFC 6298 rule 5.4: the earliest segment not acknowledged, and only that one. The data
   segment carries the FIN too if it holds the last data and our FIN is out. */
void retransmit(TCB_T *tcb) {
    tcbBackOff(tcb);
    if (SEQ_LEQ(tcb->sndUna, tcb->iss)) {       /* our SYN is not acknowledged */
        transmit(tcb, tcb->synCtl, tcb->iss, NULL, 0);
    } else if (tcb->sendSent > 0U) {
        size_t n = tcb->sendSent < MSS ? tcb->sendSent : MSS;
        uint8_t ctl = CTL_PSH | CTL_ACK;
        if (n == tcb->sendSent && tcb->finSent) {
            ctl |= CTL_FIN;
        }
        transmit(tcb, ctl, tcb->sendSeq, tcb->sendBuf, n);
    } else if (tcb->finSent) {
        transmit(tcb, CTL_FIN | CTL_ACK, tcb->finSeq, NULL, 0);
    }
}

void retransmissionLimit(TCB_T *tcb) {
    traceNote("error: retransmission limit reached (R2)");
    tcb->sendLen = 0;                           /* "flush all queues" */
    tcb->sendSent = 0;
    tcb->closePending = false;
}

void tcbAcknowledged(TCB_T *tcb, uint32_t ack) {
    bool retransmittedSyn = SEQ_LEQ(tcb->sndUna, tcb->iss) && tcb->retries > 0U;
    if (SEQ_GT(ack, tcb->sendSeq)) {
        size_t n = (size_t)(uint32_t)(ack - tcb->sendSeq);
        if (n > tcb->sendSent) {
            n = tcb->sendSent;                  /* the rest is the FIN */
        }
        memmove(tcb->sendBuf, tcb->sendBuf + n, tcb->sendLen - n);
        tcb->sendLen -= n;
        tcb->sendSent -= n;
        tcb->sendSeq += (uint32_t)n;
    }
    tcb->sndUna = ack;
    if (retransmittedSyn) {
        tcb->rto = RTO_AFTER_SYN_MS;             /* RFC 6298 rule 5.7 */
    }
    firstTry(tcb);
}

void tcbInitialSendWindow(TCB_T *tcb, uint32_t seq, uint32_t ack, uint16_t window) {
    tcb->sndWnd = window;
    tcb->sndWl1 = seq;
    tcb->sndWl2 = ack;
}

bool tcbUpdateSendWindow(TCB_T *tcb, uint32_t seq, uint32_t ack, uint16_t window) {
    /* RFC 9293 section 3.10.7.4: only an ACK in [SND.UNA, SND.NXT] may move the window. */
    if (!(SEQ_LEQ(tcb->sndUna, ack) && SEQ_LEQ(ack, tcb->sndNxt))) {
        return false;
    }
    if (SEQ_LT(tcb->sndWl1, seq)
        || (tcb->sndWl1 == seq && SEQ_LEQ(tcb->sndWl2, ack))) {
        tcb->sndWnd = window;
        tcb->sndWl1 = seq;
        tcb->sndWl2 = ack;
        return true;
    }
    return false;
}

bool tcbCanSend(const TCB_T *tcb) {
    uint32_t flight = tcb->sndNxt - tcb->sndUna;
    return tcb->sendSent < tcb->sendLen && tcb->sndWnd > flight;
}

bool tcbCloseReady(const TCB_T *tcb) {
    return tcb->closePending && tcb->sendSent == tcb->sendLen;
}
