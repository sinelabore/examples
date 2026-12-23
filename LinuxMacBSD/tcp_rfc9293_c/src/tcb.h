/*
 * The transmission control block (TCB, RFC 9293 section 3.3.1) of a connection, and the
 * actions the generated state machine calls.
 *
 * The TCB is part of the state machine's instance data: model/tcp.xml declares it as the
 * attribute tcb, so the generated TCP_INSTANCEDATA_T holds a TCB_T and the generated tcp.h
 * includes this file (AdditionalMachineInclude in model/codegen.cfg). One machine instance
 * is one connection with its TCB. The actions get it as their first parameter; in the
 * model that reads sndSyn(TCB), with TCB a macro for &instanceVar->tcb (the model's
 * Header).
 *
 * This file is the hand-written side of the line between the two. The actions do what the
 * labels of RFC 9293 Figure 5 name - "create TCB", "snd SYN", "snd ACK" - and keep the
 * sequence numbers, the peer window and the buffers. Which action runs, and when, is the
 * state machine's decision.
 *
 * Written by hand.
 */
#ifndef TCB_H
#define TCB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MSS 536U                /* RFC 9293 section 3.7.1: the send MSS if the peer names none */
#define BUFFER_SIZE 4096U       /* each of the two buffers; the free room is our window */

/* The retransmission timeout (RTO) of RFC 6298, in milliseconds. It is not measured from
   the round-trip time here: it starts at the value RFC 6298 prescribes before the first
   measurement and doubles with every retransmission of the same segment (rule 5.5). */
#define RTO_INITIAL_MS 1000U    /* RFC 6298 rule 2.1 */
#define RTO_AFTER_SYN_MS 3000U  /* rule 5.7: the RTO once data flows, if the SYN was sent again */
#define RTO_MAX_MS 60000U       /* rule 2.5: an upper bound of at least 60 s */
/* Fixed R2-like retransmission limit for this example. The seventh retransmission goes out
   123 s after the first try, and the connection ends 60 s later: over the 100 s RFC 9293
   recommends for data and the 3 minutes it requires for a SYN. A full TCP lets the
   application configure R2 and also implements the R1 notification. */
#define MAX_RETRIES 7U

/* Sequence numbers count modulo 2^32 (RFC 9293 section 3.4): a < b if b is ahead of a by
   less than half the circle. */
#define SEQ_LT(a, b)  ((uint32_t)(a) != (uint32_t)(b) \
                       && (uint32_t)((uint32_t)(b) - (uint32_t)(a)) < 0x80000000U)
#define SEQ_LEQ(a, b) ((uint32_t)(a) == (uint32_t)(b) || SEQ_LT((a), (b)))
#define SEQ_GT(a, b)  SEQ_LT((b), (a))

typedef struct {
    /* the connection: the pair of sockets */
    uint32_t localIp, remoteIp;         /* host byte order */
    uint16_t localPort, remotePort;

    /* send sequence variables */
    uint32_t iss;                       /* ISS:     initial send sequence number */
    uint32_t sndUna;                    /* SND.UNA: the oldest number not acknowledged */
    uint32_t sndNxt;                    /* SND.NXT: the next number to send */
    uint32_t sndWnd;                    /* SND.WND: what the peer is willing to receive */
    uint32_t sndWl1;                    /* SND.WL1: SEG.SEQ of the last window update */
    uint32_t sndWl2;                    /* SND.WL2: SEG.ACK of the last window update */
    uint8_t synCtl;                     /* our SYN as sent: SYN, or SYN,ACK */
    bool activeOpen;                    /* our SYN went out first: an active OPEN */
    bool finSent;                       /* our FIN is out, ... */
    uint32_t finSeq;                    /* ... with this number */
    bool closePending;                  /* CLOSE waits until all queued data has been sent */

    /* receive sequence variables */
    uint32_t irs;                       /* IRS:     initial receive sequence number */
    uint32_t rcvNxt;                    /* RCV.NXT: the next number expected */

    /* retransmission (RFC 6298): the timer itself is the machine's named rtoTimer */
    uint32_t rto;                       /* current retransmission timeout, in ms */
    uint8_t retries;                    /* retransmissions of the oldest unacknowledged segment */

    /* the data between the application and the wire. sendBuf holds the data from SND.UNA
       on: the first sendSent bytes are out and not acknowledged yet - the retransmission
       queue -, the rest is queued and not sent. */
    uint8_t sendBuf[BUFFER_SIZE];       /* SEND puts it here, sndData() sends it */
    size_t sendLen;                     /* the bytes in sendBuf, ... */
    size_t sendSent;                    /* ... the first ones of which are sent */
    uint32_t sendSeq;                   /* the sequence number of sendBuf[0] */
    uint8_t recvBuf[BUFFER_SIZE];       /* deliverData() puts it here, RECEIVE takes it */
    size_t recvLen;

    /* the text of the segment being processed, for deliverData() */
    const uint8_t *segText;
    size_t segLen;
} TCB_T;

/* The actions. The segments are written as in RFC 9293. */
/* A new TCB, with a new ISS, from the parameters the OPEN event carries. A remote end of
   0 is unspecified: anyone may connect (passive OPEN). */
void createTcb(TCB_T *tcb, uint32_t localIp, uint16_t localPort, uint32_t remoteIp,
               uint16_t remotePort);
void preparePassiveSyn(TCB_T *tcb); /* a fresh ISS and send side for a SYN received in LISTEN */

void deleteTcb(TCB_T *tcb);     /* forget the connection */
void sndSyn(TCB_T *tcb);        /* <SEQ=ISS><CTL=SYN> */
void sndSynAck(TCB_T *tcb);     /* <SEQ=ISS><ACK=RCV.NXT><CTL=SYN,ACK> */
void sndAck(TCB_T *tcb);        /* <SEQ=SND.NXT><ACK=RCV.NXT><CTL=ACK> */
void sndFin(TCB_T *tcb);        /* <SEQ=SND.NXT><ACK=RCV.NXT><CTL=FIN,ACK> */
void sndRst(TCB_T *tcb);        /* <SEQ=SND.NXT><CTL=RST> */
void sndData(TCB_T *tcb);       /* the data SEND has queued, in segments of at most MSS bytes */
void deliverData(TCB_T *tcb);   /* the segment's text into the receive buffer */
void deferClose(TCB_T *tcb);    /* remember CLOSE until all queued data is on the wire */
/* The retransmission timeout (RFC 9293 section 3.10.8): the oldest unacknowledged segment
   again - the SYN, the first data segment, or the FIN - and the RTO doubled. */
void retransmit(TCB_T *tcb);
/* The fixed retransmission limit of this example was reached. The machine then deletes the
   TCB, as on every transition into Closed. */
void retransmissionLimit(TCB_T *tcb);

/* The RTO after a retransmission: twice as long, up to RTO_MAX_MS (RFC 6298 rule 5.5).
   retransmit() uses it, and so can a test's stand-in for retransmit(). */
static inline void tcbBackOff(TCB_T *tcb) {
    tcb->retries++;
    tcb->rto = tcb->rto >= RTO_MAX_MS / 2U ? RTO_MAX_MS : 2U * tcb->rto;
}

/* Not actions: connection.c calls these while validating an arriving segment. */
void tcbInitialSendWindow(TCB_T *tcb, uint32_t seq, uint32_t ack, uint16_t window);
bool tcbUpdateSendWindow(TCB_T *tcb, uint32_t seq, uint32_t ack, uint16_t window);
bool tcbCanSend(const TCB_T *tcb);
bool tcbCloseReady(const TCB_T *tcb);

/* An ACK moved SND.UNA. Acknowledged data leaves the retransmission queue. The retry count
   belongs to the new oldest segment and returns to zero; without an RTT measurement, the
   backed-off RTO is retained as RFC 6298 requires. */
void tcbAcknowledged(TCB_T *tcb, uint32_t ack);

#endif
