/*
 * The self-test: the application of src/app.c against sockets of the host's own TCP, in
 * both directions, with the states and the data checked; then again with one segment lost
 * on the way, which the state machine must send again.
 *
 *   sudo ./selftest         (make selftest; make docker-test runs it in a Linux container)
 *
 * It is built from the same files as tcpdemo, with three of its own in front: host.c, the
 * other end; lossy_link.c, a link that loses a segment; trace_record.c, which records the
 * states and the retransmissions. See the Makefile.
 *
 * Written by hand.
 */
#include "app.h"
#include "connection.h"
#include "host.h"
#include "lossy_link.h"
#include "segment.h"
#include "trace_record.h"
#include "tun.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static const char *shown(const char *text) {
    static char out[2][160];
    static int which;
    size_t o = 0;
    which = 1 - which;
    for (; *text != '\0' && o < sizeof out[which] - 3; text++) {
        if (*text == '\n') {
            out[which][o++] = '\\';
            out[which][o++] = 'n';
        } else {
            out[which][o++] = *text;
        }
    }
    out[which][o] = '\0';
    return out[which];
}

static int check(const char *what, const char *got, const char *expected) {
    bool ok = strcmp(got, expected) == 0;
    printf("  %s  %-28s \"%s\"", ok ? "ok  " : "FAIL", what, shown(got));
    if (!ok) {
        printf("   expected \"%s\"", shown(expected));
    }
    printf("\n");
    return ok ? 0 : 1;
}

/* Whether the lost segment was sent again. Without a loss no retransmission is needed, but
   one may happen all the same: the demo's clock runs 60 times faster (connection.c), and
   an ACK the host delays can come after the RTO. That count is only shown. */
static int checkRetransmissions(bool lost) {
    unsigned n = recordRetransmissions();
    if (!lost) {
        printf("        %-28s %u\n", "retransmissions", n);
        return 0;
    }
    printf("  %s  %-28s %u\n", n > 0U ? "ok  " : "FAIL", "retransmissions", n);
    return n > 0U ? 0 : 1;
}

/* The host connects, the state machine answers (passive OPEN). The link loses the next
   segment of the state machine with the control bits lose (lossy_link.h; 0 loses nothing). */
static int serverCase(const char *title, uint8_t lose) {
    char got[512] = "";
    char hostLine[] = HOST_LINE;
    int failures = 0;

    appCapitals(hostLine, strlen(hostLine));
    printf("=== %s ===\n\n", title);
    recordClear();
    linkLoseNextSent(lose);
    hostConnect(SERVER_PORT);
    failures += appServer(got, sizeof got, 20);
    const char *hostGot = hostFinish();
    linkLoseNextSent(0);
    printf("\n");
    failures += check("states", recordStates(), "Listen SynRcvd Established CloseWait LastAck Closed");
    failures += check("the state machine received", got, HOST_LINE);
    failures += check("the host received", hostGot, hostLine);
    failures += checkRetransmissions(lose != 0U);
    printf("\n");
    return failures;
}

/* As serverCase, and the host's FIN is lost. The host's later segments, its ACK of the
   answer among them, start after that FIN: they come early, and their ACK is to be taken
   all the same, not only once the FIN has come again. */
static int serverCaseFinLost(const char *title) {
    char got[512] = "";
    char hostLine[] = HOST_LINE;
    int failures = 0;

    appCapitals(hostLine, strlen(hostLine));
    printf("=== %s ===\n\n", title);
    recordClear();
    linkLoseNextArriving(CTL_FIN | CTL_ACK);
    hostConnect(SERVER_PORT);
    failures += appServer(got, sizeof got, 20);
    const char *hostGot = hostFinish();
    linkLoseNextArriving(0);
    printf("\n");
    failures += check("states", recordStates(), "Listen SynRcvd Established CloseWait LastAck Closed");
    failures += check("the state machine received", got, HOST_LINE);
    failures += check("the host received", hostGot, hostLine);
    unsigned early = recordEarlyAcks();
    printf("  %s  %-28s %u\n", early > 0U ? "ok  " : "FAIL", "ACKs of early segments", early);
    failures += early > 0U ? 0 : 1;
    failures += checkRetransmissions(false);
    printf("\n");
    return failures;
}

/* The state machine connects to the host (active OPEN), with a loss as above. */
static int clientCase(const char *title, uint8_t lose) {
    char got[512] = "";
    char clientLine[] = CLIENT_LINE;
    int failures = 0;

    appCapitals(clientLine, strlen(clientLine));
    printf("=== %s ===\n\n", title);
    recordClear();
    linkLoseNextSent(lose);
    hostListen(HOST_PORT);
    failures += appClient(got, sizeof got, 20);
    const char *hostGot = hostFinish();
    linkLoseNextSent(0);
    printf("\n");
    failures += check("states", recordStates(), "SynSent Established FinWait1 FinWait2 TimeWait Closed");
    failures += check("the host received", hostGot, CLIENT_LINE);
    failures += check("the state machine received", got, clientLine);
    failures += checkRetransmissions(lose != 0U);
    printf("\n");
    return failures;
}

static int runTest(void) {
    int failures = 0;

    failures += serverCase("1. The host connects; the state machine answers (passive OPEN)", 0);
    failures += clientCase("2. The state machine connects to the host (active OPEN)", 0);
    failures += clientCase("3. As 2, and its SYN is lost", CTL_SYN);
    failures += serverCase("4. As 1, and its SYN,ACK is lost", CTL_SYN | CTL_ACK);
    failures += clientCase("5. As 2, and its data is lost: data and FIN go again", CTL_PSH | CTL_ACK);
    failures += clientCase("6. As 2, and its FIN is lost", CTL_FIN | CTL_ACK);
    failures += serverCase("7. As 1, and its answer is lost", CTL_PSH | CTL_ACK);
    failures += serverCaseFinLost("8. As 1, and the host's FIN is lost: its ACKs come early");

    printf("%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}

int main(void) {
    if (!tunOpen()) {
        return 2;
    }
    printf("%s is up: the host is %s, the state machine %s\n\n", tunName(), HOST_IP, OUR_IP);
    connInit();                     /* creates the state machine; it lives in connection.c */
    int result = runTest();
    tunClose();
    return result;
}
