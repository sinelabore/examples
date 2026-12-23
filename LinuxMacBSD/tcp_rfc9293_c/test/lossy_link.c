/*
 * The link in the self-test; see lossy_link.h.
 *
 * Written by hand.
 */
#include "lossy_link.h"
#include "segment.h"
#include "trace.h"
#include "tun.h"

#include <stdbool.h>
#include <stdio.h>

/* The real interface, tun_macos.c or tun_linux.c built with these names (Makefile). */
size_t tunReadReal(uint8_t *packet, size_t size, int timeoutMs);
void tunWriteReal(const uint8_t *packet, size_t len);

static uint8_t losingSent;          /* the control bits of the next segment to lose, or 0 */
static uint8_t losingArriving;

void linkLoseNextSent(uint8_t ctl) {
    losingSent = ctl;
}

void linkLoseNextArriving(uint8_t ctl) {
    losingArriving = ctl;
}

/* Whether the IPv4 packet carries a TCP segment with exactly these control bits. */
static bool hasControlBits(const uint8_t *packet, size_t len, uint8_t ctl) {
    if (len < 20U || (packet[0] >> 4) != 4 || packet[9] != 6U) {
        return false;
    }
    size_t tcp = (size_t)(packet[0] & 0x0FU) * 4U;
    return len >= tcp + 20U && (packet[tcp + 13] & 0x1FU) == ctl;
}

size_t tunRead(uint8_t *packet, size_t size, int timeoutMs) {
    size_t n = tunReadReal(packet, size, timeoutMs);
    if (n > 0 && losingArriving != 0U && hasControlBits(packet, n, losingArriving)) {
        char note[96];
        snprintf(note, sizeof note, "a %s of the host lost on the way: the self-test dropped it",
                 segmentCtl(losingArriving));
        losingArriving = 0;
        traceNote(note);
        return 0;
    }
    return n;
}

void tunWrite(const uint8_t *packet, size_t len) {
    if (losingSent != 0U && hasControlBits(packet, len, losingSent)) {
        losingSent = 0;
        traceNote("lost on the way: the self-test dropped it");
        return;
    }
    tunWriteReal(packet, len);
}
