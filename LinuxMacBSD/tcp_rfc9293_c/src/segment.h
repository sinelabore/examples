/*
 * TCP segments on the wire: a TCP header (RFC 9293 section 3.1) in an IPv4 packet
 * (RFC 791), sent and received through the virtual interface (tun.h).
 *
 * Only what this example needs: no IP options and no fragments; no TCP options are sent,
 * and those of a received segment are skipped.
 *
 * Written by hand.
 */
#ifndef SEGMENT_H
#define SEGMENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The control bits, written as in RFC 9293: <CTL=SYN,ACK> is CTL_SYN | CTL_ACK. */
#define CTL_FIN 0x01U
#define CTL_SYN 0x02U
#define CTL_RST 0x04U
#define CTL_PSH 0x08U
#define CTL_ACK 0x10U

typedef struct {
    uint32_t srcIp, dstIp;          /* host byte order, as everything here */
    uint16_t srcPort, dstPort;
    uint32_t seq;                   /* SEG.SEQ */
    uint32_t ack;                   /* SEG.ACK, if CTL_ACK is set */
    uint8_t ctl;                    /* the control bits */
    uint16_t window;                /* SEG.WND */
    const uint8_t *text;            /* the data ... */
    size_t len;                     /* ... and its length */
} SEGMENT_T;

/* Builds the packet, with both checksums, and sends it. */
void segmentSend(const SEGMENT_T *s);

/* Waits up to timeoutMs for a TCP segment. Returns false if none came; malformed packets,
   fragments, bad IPv4/TCP checksums and packets that are not TCP over IPv4 are dropped.
   The text points into a buffer the next call reuses. */
bool segmentReceive(SEGMENT_T *s, int timeoutMs);

/* The control bits as text, e.g. "SYN,ACK". */
const char *segmentCtl(uint8_t ctl);

#endif
