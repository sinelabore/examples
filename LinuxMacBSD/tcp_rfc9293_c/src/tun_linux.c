/*
 * The virtual interface on Linux: a tun device from /dev/net/tun.
 *
 * IFF_NO_PI: the packets come and go without a header of their own. The addresses are set
 * with ioctl() rather than with the ip command, so the program needs nothing but the
 * kernel - in a container, too (make docker-test).
 *
 * Written by hand.
 */
#include "tun.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <linux/if_tun.h>
#include <net/if.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

static int fd = -1;
static char name[IFNAMSIZ];

/* Sets one end of the link: SIOCSIFADDR the host's end (HOST_IP), SIOCSIFDSTADDR the far
   end, where the state machine is (OUR_IP). */
static bool setAddress(int s, unsigned long request, const char *ip) {
    struct ifreq ifr;
    struct sockaddr_in address;

    memset(&ifr, 0, sizeof ifr);
    snprintf(ifr.ifr_name, sizeof ifr.ifr_name, "%s", name);
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    inet_pton(AF_INET, ip, &address.sin_addr);
    memcpy(&ifr.ifr_addr, &address, sizeof address);
    if (ioctl(s, request, &ifr) < 0) {
        perror(ip);
        return false;
    }
    return true;
}

bool tunOpen(void) {
    struct ifreq ifr;

    fd = open("/dev/net/tun", O_RDWR);
    if (fd < 0) {
        perror("/dev/net/tun");
        return false;
    }
    memset(&ifr, 0, sizeof ifr);
    ifr.ifr_flags = IFF_TUN | IFF_NO_PI;
    if (ioctl(fd, TUNSETIFF, &ifr) < 0) {
        perror("cannot create a tun interface (run it as root)");
        return false;
    }
    snprintf(name, sizeof name, "%s", ifr.ifr_name);

    /* the host's end of the link and ours, then up */
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    bool ok = s >= 0 && setAddress(s, SIOCSIFADDR, HOST_IP) && setAddress(s, SIOCSIFDSTADDR, OUR_IP);
    if (ok) {
        memset(&ifr, 0, sizeof ifr);
        snprintf(ifr.ifr_name, sizeof ifr.ifr_name, "%s", name);
        ok = ioctl(s, SIOCGIFFLAGS, &ifr) == 0;
        ifr.ifr_flags |= IFF_UP | IFF_RUNNING;
        ok = ok && ioctl(s, SIOCSIFFLAGS, &ifr) == 0;
        if (!ok) {
            perror("interface up");
        }
    }
    if (s >= 0) {
        close(s);
    }
    return ok;
}

const char *tunName(void) {
    return name;
}

size_t tunRead(uint8_t *packet, size_t size, int timeoutMs) {
    struct timeval timeout = { timeoutMs / 1000, (timeoutMs % 1000) * 1000 };
    fd_set readable;

    FD_ZERO(&readable);
    FD_SET(fd, &readable);
    if (select(fd + 1, &readable, NULL, NULL, &timeout) <= 0) {
        return 0;
    }
    ssize_t n = read(fd, packet, size);
    if (n <= 0 || (packet[0] >> 4) != 4) {
        return 0;                               /* IPv6: not for this example */
    }
    return (size_t)n;
}

void tunWrite(const uint8_t *packet, size_t len) {
    if (write(fd, packet, len) < 0) {
        perror("tun write");
    }
}

void tunClose(void) {
    if (fd >= 0) {
        close(fd);                              /* the interface goes with the file */
        fd = -1;
    }
}
