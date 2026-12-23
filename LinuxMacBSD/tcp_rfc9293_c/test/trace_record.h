/*
 * What the self-test checks besides the data: the states the machine entered, and what
 * connection.c remarks on - retransmissions, and ACKs taken from segments that came early.
 * It is traceStepEnd() and traceNote() of trace.h, put in front of the real ones: for the
 * self-test the Makefile builds trace.c with those two renamed to traceStepEndReal() and
 * traceNoteReal(). Nothing in src/ knows of it.
 *
 * Written by hand.
 */
#ifndef TRACE_RECORD_H
#define TRACE_RECORD_H

/* Starts a new record. */
void recordClear(void);

/* The states entered since recordClear(), separated by blanks. */
const char *recordStates(void);

/* Segments sent again since recordClear(). */
unsigned recordRetransmissions(void);

/* ACKs taken from segments that came early, since recordClear(). */
unsigned recordEarlyAcks(void);

#endif
