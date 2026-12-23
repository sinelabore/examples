/*
 * TCP segments on the wire; see segment.h.
 *
 * Written by hand.
 */
#include "segment.h"
#include "tun.h"

#include <string.h>

#define IP_HEADER 20U               /* an IPv4 header without options */
#define TCP_HEADER 20U              /* a TCP header without options */
#define PROTOCOL_TCP 6U
#define MAX_TEXT 1460U              /* fits a 1500-byte link; the actions send at most MSS */

/* Network byte order, written and read one byte at a time. */
static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void put32(uint8_t *p, uint32_t v) { put16(p, v >> 16); put16(p + 2, v); }
static uint16_t get16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)get16(p) << 16 | get16(p + 2); }

/* The Internet checksum (RFC 1071): the ones' complement of the ones' complement sum of
   the 16-bit words. sum16() adds words to a sum, fold() finishes it. */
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

void segmentSend(const SEGMENT_T *s) {
    static uint16_t id;
    uint8_t packet[IP_HEADER + TCP_HEADER + MAX_TEXT];
    uint8_t *ip = packet;
    uint8_t *tcp = packet + IP_HEADER;
    uint8_t pseudo[12];
    size_t len = s->len < MAX_TEXT ? s->len : MAX_TEXT;
    size_t tcpLen = TCP_HEADER + len;

    memset(packet, 0, IP_HEADER + TCP_HEADER);

    /* the IPv4 header */
    ip[0] = 0x45;                               /* version 4, header of 5 words */
    put16(ip + 2, (uint32_t)(IP_HEADER + tcpLen));
    put16(ip + 4, id++);
    ip[8] = 64;                                 /* time to live */
    ip[9] = PROTOCOL_TCP;
    put32(ip + 12, s->srcIp);
    put32(ip + 16, s->dstIp);
    put16(ip + 10, fold(sum16(ip, IP_HEADER, 0)));

    /* the TCP header and the data */
    put16(tcp + 0, s->srcPort);
    put16(tcp + 2, s->dstPort);
    put32(tcp + 4, s->seq);
    put32(tcp + 8, s->ack);
    tcp[12] = 5 << 4;                           /* data offset: 5 words, no options */
    tcp[13] = s->ctl;
    put16(tcp + 14, s->window);
    if (len > 0) {
        memcpy(tcp + TCP_HEADER, s->text, len);
    }

    /* the TCP checksum also covers a pseudo header: the addresses, the protocol and the
       length of the segment */
    put32(pseudo, s->srcIp);
    put32(pseudo + 4, s->dstIp);
    pseudo[8] = 0;
    pseudo[9] = PROTOCOL_TCP;
    put16(pseudo + 10, (uint32_t)tcpLen);
    put16(tcp + 16, fold(sum16(tcp, tcpLen, sum16(pseudo, sizeof pseudo, 0))));

    tunWrite(packet, IP_HEADER + tcpLen);
}

bool segmentReceive(SEGMENT_T *s, int timeoutMs) {
    static uint8_t packet[65536];
    size_t n = tunRead(packet, sizeof packet, timeoutMs);
    if (n < IP_HEADER + TCP_HEADER) {
        return false;
    }

    const uint8_t *ip = packet;
    size_t ipLen = (size_t)(ip[0] & 0x0FU) * 4U;
    size_t total = get16(ip + 2);
    if ((ip[0] >> 4) != 4 || ip[9] != PROTOCOL_TCP || ipLen < IP_HEADER || total > n
        || total < ipLen + TCP_HEADER) {
        return false;
    }
    uint16_t fragment = get16(ip + 6);
    if ((fragment & 0xBFFFU) != 0U || fold(sum16(ip, ipLen, 0U)) != 0U) {
        return false;                            /* reserved/MF/offset, or a bad IPv4 checksum */
    }
    const uint8_t *tcp = ip + ipLen;
    size_t segmentLen = total - ipLen;
    size_t tcpLen = (size_t)(tcp[12] >> 4) * 4U;  /* the header, with any options */
    if (tcpLen < TCP_HEADER || ipLen + tcpLen > total) {
        return false;
    }
    uint8_t pseudo[12];
    memcpy(pseudo, ip + 12, 8);                  /* source and destination addresses */
    pseudo[8] = 0U;
    pseudo[9] = PROTOCOL_TCP;
    put16(pseudo + 10, (uint32_t)segmentLen);
    if (fold(sum16(tcp, segmentLen, sum16(pseudo, sizeof pseudo, 0U))) != 0U) {
        return false;
    }

    s->srcIp = get32(ip + 12);
    s->dstIp = get32(ip + 16);
    s->srcPort = get16(tcp + 0);
    s->dstPort = get16(tcp + 2);
    s->seq = get32(tcp + 4);
    s->ack = get32(tcp + 8);
    s->ctl = tcp[13] & 0x1FU;                   /* FIN SYN RST PSH ACK; URG and ECN not used */
    s->window = get16(tcp + 14);
    s->text = tcp + tcpLen;
    s->len = segmentLen - tcpLen;
    return true;
}

const char *segmentCtl(uint8_t ctl) {
    static const char *names[] = { "FIN", "SYN", "RST", "PSH", "ACK" };
    static char text[24];
    text[0] = '\0';
    for (unsigned bit = 0; bit < 5; bit++) {
        if (ctl & (1U << bit)) {
            if (text[0] != '\0') {
                strcat(text, ",");
            }
            strcat(text, names[bit]);
        }
    }
    return text;
}
