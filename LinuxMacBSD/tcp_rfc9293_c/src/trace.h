/*
 * What the demo prints: a line for each segment in (<-) and out (->), and a line for each
 * event with what the state machine did with it. Sequence numbers are counted from each
 * side's first one, as tcpdump shows them.
 *
 * Written by hand.
 */
#ifndef TRACE_H
#define TRACE_H

#include <stdbool.h>

#include "segment.h"
#include "tcb.h"
#include "tcp_ext.h"                /* generated: the events */
#include "tcp.h"                    /* generated: the states */

typedef enum { TRACE_IN, TRACE_OUT } TRACE_DIRECTION_T;

/* tcb: the connection the segment belongs to; its sequence numbers are shown counted from
   the connection's start. NULL for a segment of no connection: only its addresses are
   shown. */
void traceSegment(TRACE_DIRECTION_T direction, const SEGMENT_T *s, const TCB_T *tcb);

/* Around one step of the machine. The segments its actions send are held back and printed
   after the step's own line, so that a step reads like a label of RFC 9293 Figure 5: the
   event first, then what is sent - "rcv SYN / snd SYN,ACK". */
void traceStepBegin(void);
void traceStepEnd(TCP_STATES_T before, TCP_EVENT_T event, TCP_STATES_T after, bool taken);

/* A remark on a segment, e.g. why it is no event for the machine. During a step it is held
   back with the segments. */
void traceNote(const char *text);

#endif
