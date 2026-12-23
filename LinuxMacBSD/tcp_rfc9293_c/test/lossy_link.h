/*
 * The link in the self-test, which can lose a segment. It is tunRead() and tunWrite() of
 * tun.h, put in front of the real ones: for the self-test the Makefile builds tun_macos.c or
 * tun_linux.c with those two renamed to tunReadReal() and tunWriteReal(). Nothing in src/
 * knows of it.
 *
 * Written by hand.
 */
#ifndef LOSSY_LINK_H
#define LOSSY_LINK_H

#include <stdint.h>

/* The next segment the state machine sends with exactly these control bits is lost on the
   way - CTL_SYN, CTL_PSH | CTL_ACK for data, CTL_FIN | CTL_ACK for a FIN, ... (segment.h).
   0 loses nothing. */
void linkLoseNextSent(uint8_t ctl);

/* The same for the other direction: the next segment from the host with exactly these
   control bits is lost before the state machine sees it. */
void linkLoseNextArriving(uint8_t ctl);

#endif
