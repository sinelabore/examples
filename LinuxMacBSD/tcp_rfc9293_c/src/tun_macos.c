/*
 * The virtual interface on macOS: a utun device.
 *
 * A program gets one by connecting a control socket to the kernel's utun control; the
 * kernel names it utun0, utun1, ... Each packet read or written starts with four bytes,
 * the protocol family (AF_INET for IPv4). The addresses are set with ifconfig, the command
 * one would type.
 *
 * Written by hand.
 */
#include "tun.h"

#include <arpa/inet.h>
#include <errno.h>
#include <net/if_utun.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/kern_control.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/sys_domain.h>
#include <sys/uio.h>
#include <unistd.h>

static int fd = -1;
static char name[32];

bool tunOpen(void) {
    struct ctl_info info;
    struct sockaddr_ctl address;
    socklen_t nameLen = sizeof name;
    char command[128];

    fd = socket(PF_SYSTEM, SOCK_DGRAM, SYSPROTO_CONTROL);
    memset(&info, 0, sizeof info);
    snprintf(info.ctl_name, sizeof info.ctl_name, "%s", UTUN_CONTROL_NAME);
    if (fd < 0 || ioctl(fd, CTLIOCGINFO, &info) < 0) {
        perror("utun control");
        return false;
    }
    memset(&address, 0, sizeof address);
    address.sc_len = sizeof address;
    address.sc_family = AF_SYSTEM;
    address.ss_sysaddr = AF_SYS_CONTROL;
    address.sc_id = info.ctl_id;
    address.sc_unit = 0;                        /* 0: the next free utun */
    if (connect(fd, (struct sockaddr *)&address, sizeof address) < 0) {
        fprintf(stderr, "cannot create a utun interface: %s%s\n", strerror(errno),
                errno == EPERM ? " - run it with sudo" : "");
        return false;
    }
    if (getsockopt(fd, SYSPROTO_CONTROL, UTUN_OPT_IFNAME, name, &nameLen) < 0) {
        perror("utun name");
        return false;
    }

    /* the host's end of the link and ours */
    snprintf(command, sizeof command, "ifconfig %s inet %s %s up", name, HOST_IP, OUR_IP);
    if (system(command) != 0) {
        fprintf(stderr, "failed: %s\n", command);
        return false;
    }
    return true;
}

const char *tunName(void) {
    return name;
}

size_t tunRead(uint8_t *packet, size_t size, int timeoutMs) {
    static uint8_t buffer[4 + 65536];
    struct timeval timeout = { timeoutMs / 1000, (timeoutMs % 1000) * 1000 };
    fd_set readable;
    uint32_t family;

    FD_ZERO(&readable);
    FD_SET(fd, &readable);
    if (select(fd + 1, &readable, NULL, NULL, &timeout) <= 0) {
        return 0;
    }
    ssize_t n = read(fd, buffer, sizeof buffer);
    if (n <= 4) {
        return 0;
    }
    memcpy(&family, buffer, 4);
    if (ntohl(family) != AF_INET) {
        return 0;                               /* IPv6: not for this example */
    }
    size_t len = (size_t)n - 4;
    if (len > size) {
        len = size;
    }
    memcpy(packet, buffer + 4, len);
    return len;
}

void tunWrite(const uint8_t *packet, size_t len) {
    uint32_t family = htonl(AF_INET);
    struct iovec parts[2] = { { &family, 4 }, { (void *)packet, len } };
    if (writev(fd, parts, 2) < 0) {
        perror("utun write");
    }
}

void tunClose(void) {
    if (fd >= 0) {
        close(fd);                              /* the interface goes with the socket */
        fd = -1;
    }
}
