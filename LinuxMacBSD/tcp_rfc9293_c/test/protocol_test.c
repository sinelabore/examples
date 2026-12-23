/*
 * Protocol tests of the hand-written boundary: segment.c, tcb.c and the connection adapter.
 * No root and no virtual interface: tunRead() and tunWrite() are the fakes below.
 *
 *   make protocol-test
 *
 * Written by hand.
 */
#include "connection.h"
#include "segment.h"
#include "tcb.h"
#include "trace.h"
#include "tun.h"

#include <stdio.h>
#include <string.h>

#define IP_HEADER 20U
#define TCP_HEADER 20U
#define PROTOCOL_TCP 6U
#define OUR  0x0AC80002U            /* 10.200.0.2 */
#define HOST 0x0AC80001U            /* 10.200.0.1 */
#define PEER_PORT 50000U
#define PEER_ISS 1000U

static int failures;
static int cases;

/* ---------------------------------------------------------------- fake link */

static uint8_t incoming[2048];
static size_t incomingLen;
static uint8_t outgoing[32][2048];
static size_t outgoingLen[32];
static unsigned outgoingCount;

bool tunOpen(void) { return true; }
const char *tunName(void) { return "fake"; }
void tunClose(void) {}

size_t tunRead(uint8_t *packet, size_t size, int timeoutMs) {
    (void)timeoutMs;
    if (incomingLen == 0U || incomingLen > size) {
        return 0;
    }
    memcpy(packet, incoming, incomingLen);
    size_t n = incomingLen;
    incomingLen = 0;
    return n;
}

void tunWrite(const uint8_t *packet, size_t len) {
    if (outgoingCount < 32U && len <= sizeof outgoing[0]) {
        memcpy(outgoing[outgoingCount], packet, len);
        outgoingLen[outgoingCount] = len;
        outgoingCount++;
    }
}

void traceSegment(TRACE_DIRECTION_T direction, const SEGMENT_T *s, const TCB_T *tcb) {
    (void)direction; (void)s; (void)tcb;
}
void traceStepBegin(void) {}
void traceStepEnd(TCP_STATES_T before, TCP_EVENT_T event, TCP_STATES_T after, bool taken) {
    (void)before; (void)event; (void)after; (void)taken;
}
void traceNote(const char *text) { (void)text; }

/* ---------------------------------------------------------------- checks */

static void expect(const char *what, bool ok) {
    cases++;
    printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    failures += ok ? 0 : 1;
}

/* ---------------------------------------------------------------- packets */

static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void put32(uint8_t *p, uint32_t v) { put16(p, v >> 16); put16(p + 2, v); }
static uint16_t get16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)get16(p) << 16 | get16(p + 2); }

static uint32_t sum16(const uint8_t *p, size_t n, uint32_t sum) {
    for (; n > 1; p += 2, n -= 2) {
        sum += get16(p);
    }
    if (n == 1) {
        sum += (uint32_t)p[0] << 8;
    }
    return sum;
}

static uint16_t fold(uint32_t sum) {
    while (sum >> 16) {
        sum = (sum & 0xFFFFU) + (sum >> 16);
    }
    return (uint16_t)~sum;
}

static size_t buildPacket(uint8_t *packet, uint32_t srcIp, uint32_t dstIp, uint16_t srcPort,
                          uint16_t dstPort, uint32_t seq, uint32_t ack, uint8_t ctl,
                          uint16_t window, const uint8_t *text, size_t len, uint16_t fragment) {
    uint8_t *ip = packet;
    uint8_t *tcp = packet + IP_HEADER;
    uint8_t pseudo[12];
    size_t tcpLen = TCP_HEADER + len;

    memset(packet, 0, IP_HEADER + tcpLen);
    memset(pseudo, 0, sizeof pseudo);
    ip[0] = 0x45;
    put16(ip + 2, (uint32_t)(IP_HEADER + tcpLen));
    put16(ip + 6, fragment);
    ip[8] = 64;
    ip[9] = PROTOCOL_TCP;
    put32(ip + 12, srcIp);
    put32(ip + 16, dstIp);
    put16(ip + 10, fold(sum16(ip, IP_HEADER, 0)));

    put16(tcp + 0, srcPort);
    put16(tcp + 2, dstPort);
    put32(tcp + 4, seq);
    put32(tcp + 8, ack);
    tcp[12] = 5 << 4;
    tcp[13] = ctl;
    put16(tcp + 14, window);
    if (len > 0) {
        memcpy(tcp + TCP_HEADER, text, len);
    }
    put32(pseudo, srcIp);
    put32(pseudo + 4, dstIp);
    pseudo[9] = PROTOCOL_TCP;
    put16(pseudo + 10, (uint32_t)tcpLen);
    put16(tcp + 16, fold(sum16(tcp, tcpLen, sum16(pseudo, sizeof pseudo, 0))));
    return IP_HEADER + tcpLen;
}

static void inject(uint32_t seq, uint32_t ack, uint8_t ctl, uint16_t window,
                   const uint8_t *text, size_t len) {
    incomingLen = buildPacket(incoming, HOST, OUR, PEER_PORT, 7000U, seq, ack, ctl, window,
                              text, len, 0);
}

static bool receiveOk(void) {
    SEGMENT_T s;
    return segmentReceive(&s, 0);
}

static bool lastOut(SEGMENT_T *s, uint8_t *text, size_t textSize) {
    if (outgoingCount == 0U) {
        return false;
    }
    const uint8_t *ip = outgoing[outgoingCount - 1U];
    size_t n = outgoingLen[outgoingCount - 1U];
    size_t ipLen = (size_t)(ip[0] & 0x0FU) * 4U;
    size_t total = get16(ip + 2);
    if (n < total || total < ipLen + TCP_HEADER) {
        return false;
    }
    const uint8_t *tcp = ip + ipLen;
    size_t tcpLen = (size_t)(tcp[12] >> 4) * 4U;
    s->srcIp = get32(ip + 12);
    s->dstIp = get32(ip + 16);
    s->srcPort = get16(tcp + 0);
    s->dstPort = get16(tcp + 2);
    s->seq = get32(tcp + 4);
    s->ack = get32(tcp + 8);
    s->ctl = tcp[13] & 0x1FU;
    s->window = get16(tcp + 14);
    s->len = total - ipLen - tcpLen;
    if (text != NULL && s->len > 0U) {
        size_t ncopy = s->len < textSize ? s->len : textSize;
        memcpy(text, tcp + tcpLen, ncopy);
    }
    s->text = text;
    return true;
}

static bool findOut(uint8_t ctl, SEGMENT_T *s) {
    for (unsigned i = 0; i < outgoingCount; i++) {
        const uint8_t *tcp = outgoing[i] + IP_HEADER;
        if ((tcp[13] & 0x1FU) == ctl) {
            unsigned saved = outgoingCount;
            outgoingCount = i + 1U;
            bool ok = lastOut(s, NULL, 0);
            outgoingCount = saved;
            return ok;
        }
    }
    return false;
}

static void clearLink(void) {
    incomingLen = 0;
    outgoingCount = 0;
}

static void pollOnce(void) {
    connPoll(0);
}

/* Completes a passive handshake with the given peer window. Leaves the machine Established.
   *ourIss is the ISS from the SYN,ACK. */
static bool handshake(uint16_t window, uint32_t *ourIss) {
    SEGMENT_T synAck;
    clearLink();
    connInit();
    connOpenPassive(7000U);
    inject(PEER_ISS, 0, CTL_SYN, window, NULL, 0);
    pollOnce();
    if (!findOut(CTL_SYN | CTL_ACK, &synAck)) {
        return false;
    }
    *ourIss = synAck.seq;
    inject(PEER_ISS + 1U, *ourIss + 1U, CTL_ACK, window, NULL, 0);
    pollOnce();
    return connEstablished();
}

/* ---------------------------------------------------------------- cases */

static void testChecksumsAndFragments(void) {
    uint8_t packet[128];
    SEGMENT_T s;
    size_t n;

    printf("Incoming packets: checksums, fragments, lengths\n");
    n = buildPacket(packet, HOST, OUR, PEER_PORT, 7000U, 1, 0, CTL_SYN, 512, NULL, 0, 0);
    memcpy(incoming, packet, n);
    incomingLen = n;
    expect("a well-formed SYN is accepted", receiveOk());

    packet[10] ^= 0x01U;                        /* break the IPv4 checksum */
    memcpy(incoming, packet, n);
    incomingLen = n;
    expect("a bad IPv4 checksum is dropped", !receiveOk());

    n = buildPacket(packet, HOST, OUR, PEER_PORT, 7000U, 1, 0, CTL_SYN, 512, NULL, 0, 0);
    packet[IP_HEADER + 16] ^= 0x01U;            /* break the TCP checksum */
    memcpy(incoming, packet, n);
    incomingLen = n;
    expect("a bad TCP checksum is dropped", !receiveOk());

    n = buildPacket(packet, HOST, OUR, PEER_PORT, 7000U, 1, 0, CTL_SYN, 512, NULL, 0, 0x2000U);
    memcpy(incoming, packet, n);
    incomingLen = n;
    expect("an IPv4 fragment (MF) is dropped", !receiveOk());

    n = buildPacket(packet, HOST, OUR, PEER_PORT, 7000U, 1, 0, CTL_SYN, 512, NULL, 0, 0x0001U);
    memcpy(incoming, packet, n);
    incomingLen = n;
    expect("an IPv4 fragment offset is dropped", !receiveOk());

    n = buildPacket(packet, HOST, OUR, PEER_PORT, 7000U, 1, 0, CTL_SYN, 512, NULL, 0, 0);
    memcpy(incoming, packet, n - 1U);           /* shorter than the IPv4 total length */
    incomingLen = n - 1U;
    expect("a truncated packet is dropped", !receiveOk());

    n = buildPacket(packet, HOST, OUR, PEER_PORT, 7000U, 1, 0, CTL_SYN, 512, NULL, 0, 0);
    packet[IP_HEADER + 12] = 4 << 4;            /* TCP header shorter than 20 bytes */
    /* checksum is now wrong as well; either check may drop it */
    memcpy(incoming, packet, n);
    incomingLen = n;
    expect("a short TCP header is dropped", !segmentReceive(&s, 0));
}

static void testSendWindow(void) {
    TCB_T tcb;
    uint8_t payload[10];

    printf("\nThe peer's send window\n");
    memset(&tcb, 0, sizeof tcb);
    memset(payload, 'a', sizeof payload);
    tcb.localIp = OUR;
    tcb.remoteIp = HOST;
    tcb.localPort = 7000U;
    tcb.remotePort = PEER_PORT;
    tcb.iss = 50;
    tcb.sndUna = 51;
    tcb.sndNxt = 51;
    tcb.sendSeq = 51;
    tcb.rcvNxt = PEER_ISS + 1U;
    memcpy(tcb.sendBuf, payload, sizeof payload);
    tcb.sendLen = sizeof payload;
    tcbInitialSendWindow(&tcb, PEER_ISS, 51, 0);
    outgoingCount = 0;
    sndData(&tcb);
    expect("a zero window sends no new data", outgoingCount == 0U && tcb.sendSent == 0U);

    tcbUpdateSendWindow(&tcb, PEER_ISS + 1U, 51, 4);
    sndData(&tcb);
    expect("a small window sends only what fits", tcb.sendSent == 4U && tcb.sndNxt == 55U);

    tcbUpdateSendWindow(&tcb, PEER_ISS + 2U, 51, 10);
    sndData(&tcb);
    expect("a reopened window sends the rest", tcb.sendSent == 10U && tcb.sndNxt == 61U);

    expect("an old ACK does not shrink the window",
           !tcbUpdateSendWindow(&tcb, PEER_ISS + 3U, 50, 1) && tcb.sndWnd == 10U);
}

static void testSynRcvdAck(void) {
    uint32_t iss;
    SEGMENT_T rst;

    printf("\nSYN-RECEIVED and the adapter\n");
    clearLink();
    connInit();
    connOpenPassive(7000U);
    inject(PEER_ISS, 0, CTL_SYN, 512, NULL, 0);
    pollOnce();
    expect("the SYN is answered", findOut(CTL_SYN | CTL_ACK, &rst));
    iss = rst.seq;
    outgoingCount = 0;
    inject(PEER_ISS + 1U, iss, CTL_ACK, 512, NULL, 0);   /* ACK of ISS, not ISS+1 */
    pollOnce();
    expect("an unacceptable ACK in SYN-RECEIVED gets a RST", findOut(CTL_RST, &rst));
    expect("the half-open connection stays in SYN-RECEIVED", !connEstablished() && !connClosed());

    outgoingCount = 0;
    inject(PEER_ISS + 1U, iss, CTL_ACK | CTL_FIN, 512, NULL, 0);
    /* unacceptable ACK with FIN: RST, and RCV.NXT must stay where the SYN left it */
    pollOnce();
    outgoingCount = 0;
    inject(PEER_ISS + 1U, iss + 1U, CTL_ACK, 512, NULL, 0);
    pollOnce();
    expect("the handshake still completes after the rejected FIN", connEstablished());
    outgoingCount = 0;
    inject(PEER_ISS + 1U, iss + 1U, CTL_ACK | CTL_PSH, 512, (const uint8_t *)"hi", 2);
    pollOnce();
    char got[8] = "";
    expect("RCV.NXT was preserved: the expected data is delivered",
           connReceive(got, sizeof got) == 2U && strcmp(got, "hi") == 0);
}

static void testPassiveIss(void) {
    SEGMENT_T first, second;
    uint32_t iss1, iss2;

    printf("\nA fresh ISS for each passive handshake\n");
    clearLink();
    connInit();
    connOpenPassive(7000U);
    inject(PEER_ISS, 0, CTL_SYN, 512, NULL, 0);
    pollOnce();
    expect("first SYN,ACK", findOut(CTL_SYN | CTL_ACK, &first));
    iss1 = first.seq;
    inject(PEER_ISS + 1U, iss1 + 1U, CTL_RST, 512, NULL, 0);
    pollOnce();
    expect("RST returns to Listen", !connClosed());
    outgoingCount = 0;
    inject(PEER_ISS + 10U, 0, CTL_SYN, 512, NULL, 0);
    pollOnce();
    expect("second SYN,ACK", findOut(CTL_SYN | CTL_ACK, &second));
    iss2 = second.seq;
    expect("the second handshake does not reuse the first ISS", iss1 != iss2);
}

static void testWindowsOnTheWire(void) {
    uint32_t iss;
    char payload[11] = "abcdefghij";
    SEGMENT_T s;

    printf("\nZero, small and reopened windows on a connection\n");
    expect("handshake with a zero window", handshake(0, &iss));
    outgoingCount = 0;
    expect("SEND is queued", connSend(payload, 10));
    expect("no data leaves while the window is zero", !findOut(CTL_PSH | CTL_ACK, &s));
    expect("CLOSE is deferred while data is unsent", connClose());
    expect("the FIN has not gone out", !findOut(CTL_FIN | CTL_ACK, &s) && !connClosed());

    inject(PEER_ISS + 1U, iss + 1U, CTL_ACK, 4, NULL, 0);
    pollOnce();
    expect("a small window sends four bytes", findOut(CTL_PSH | CTL_ACK, &s) && s.len == 4U);

    outgoingCount = 0;
    inject(PEER_ISS + 1U, iss + 1U + 4U, CTL_ACK, 10, NULL, 0);
    pollOnce();
    expect("a reopened window sends the rest", findOut(CTL_PSH | CTL_ACK, &s) && s.len == 6U);
    expect("the deferred FIN follows the data", findOut(CTL_FIN | CTL_ACK, &s));
}

static void testAckTimersAndFin(void) {
    uint32_t iss;
    char payload[11] = "abcdefghij";
    SEGMENT_T s;
    uint8_t big[MSS];
    char got[600];
    size_t n;

    printf("\nACK progress, deferred FIN, and a full-size segment\n");
    expect("handshake", handshake(512, &iss));
    outgoingCount = 0;
    expect("SEND", connSend(payload, 10));
    expect("the data goes out", findOut(CTL_PSH | CTL_ACK, &s) && s.len == 10U);

    /* A new ACK of some of the data: the adapter reports ACK progress (evRcvAck), and the
       machine restarts the named RTO; here the connection must stay up. */
    inject(PEER_ISS + 1U, iss + 1U + 4U, CTL_ACK, 512, NULL, 0);
    pollOnce();
    expect("a partial ACK keeps the connection", connEstablished());

    inject(PEER_ISS + 1U, iss + 1U + 10U, CTL_ACK, 512, NULL, 0);
    pollOnce();
    expect("an ACK of all data keeps the connection", connEstablished());

    outgoingCount = 0;
    expect("CLOSE after the data is on the wire", connClose());
    expect("the FIN goes out", findOut(CTL_FIN | CTL_ACK, &s));

    printf("\nA 536-byte payload plus FIN\n");
    expect("handshake for the large segment", handshake(1024, &iss));
    memset(big, 'Z', sizeof big);
    outgoingCount = 0;
    inject(PEER_ISS + 1U, iss + 1U, CTL_ACK | CTL_PSH | CTL_FIN, 1024, big, sizeof big);
    pollOnce();
    n = connReceive(got, sizeof got);
    expect("536 bytes are delivered", n == MSS && got[0] == 'Z' && got[MSS - 1U] == 'Z');
    expect("the FIN is accepted with them", connPeerHasClosed());
}

int main(void) {
    testChecksumsAndFragments();
    testSendWindow();
    testSynRcvdAck();
    testPassiveIss();
    testWindowsOnTheWire();
    testAckTimersAndFin();
    printf("\n%d cases, %s\n", cases, failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
