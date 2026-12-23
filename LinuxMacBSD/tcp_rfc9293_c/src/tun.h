/*
 * The virtual network interface: a point-to-point link between the host's own TCP/IP
 * stack and this program.
 *
 *     host: its own TCP          the link         this program: the state machine
 *     HOST_IP 10.200.0.1   <================>     OUR_IP 10.200.0.2
 *
 * Every IPv4 packet the host sends to OUR_IP can be read here, and every packet written
 * here reaches the host as if it had come over a cable. Creating the interface needs root;
 * it goes away when the program ends.
 *
 * Written by hand. tun_macos.c implements it with a utun device, tun_linux.c with a tun
 * device; the Makefile picks one.
 */
#ifndef TUN_H
#define TUN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HOST_IP "10.200.0.1"
#define OUR_IP  "10.200.0.2"

/* Creates the interface and gives it the two addresses. Prints why and returns false if
   it cannot. */
bool tunOpen(void);

/* The interface's name, e.g. utun5 or tun0. */
const char *tunName(void);

/* Waits up to timeoutMs for an IPv4 packet and copies it to packet. Returns its length,
   or 0 if none came. */
size_t tunRead(uint8_t *packet, size_t size, int timeoutMs);

/* Sends an IPv4 packet to the host. */
void tunWrite(const uint8_t *packet, size_t len);

void tunClose(void);

#endif
