/*
 * The queries the guards of the state machine ask: Operations in model/tcp.xml, each named
 * by a define there - UNACKED is unacked(instanceVar). The generated tcp.h declares them; the
 * generated code passes them the machine's instance, and they read its TCB.
 *
 * Written by hand.
 */
#include <stdint.h>                 /* before tcp_ext.h: the OPEN events' fields are uint32_t, ... */
#include "tcp_ext.h"
#include "tcp.h"
#include "tcb.h"

/* UNACKED: data of ours is out and not acknowledged yet, SND.UNA behind SND.NXT */
bool unacked(TCP_INSTANCEDATA_T *const instanceVar) {
    return instanceVar->tcb.sndUna != instanceVar->tcb.sndNxt;
}

/* UNSENT: bytes of a SEND that have not gone out yet */
bool unsent(TCP_INSTANCEDATA_T *const instanceVar) {
    return instanceVar->tcb.sendSent < instanceVar->tcb.sendLen;
}

/* RETRIES_LEFT: the oldest unacknowledged segment may go out once more */
bool retriesLeft(TCP_INSTANCEDATA_T *const instanceVar) {
    return instanceVar->tcb.retries < MAX_RETRIES;
}

/* REMOTE_KNOWN: the OPEN named the remote end */
bool remoteKnown(TCP_INSTANCEDATA_T *const instanceVar) {
    return instanceVar->tcb.remotePort != 0U;
}

/* ACTIVE_OPEN: our SYN went out first */
bool activeOpen(TCP_INSTANCEDATA_T *const instanceVar) {
    return instanceVar->tcb.activeOpen;
}

/* NOTHING_QUEUED: no SEND waits, so a CLOSE can send its FIN at once */
bool nothingQueued(TCP_INSTANCEDATA_T *const instanceVar) {
    return instanceVar->tcb.sendLen == 0U;
}
