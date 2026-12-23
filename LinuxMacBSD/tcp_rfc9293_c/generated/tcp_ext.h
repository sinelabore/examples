/* The TCP connection state machine of RFC 9293 - a SinelaboreRT example */

/* Command line options: -p ssc -l cx -o ../generated/tcp tcp.xml   */
/* This file is generated from tcp.xml - do not edit manually  */
/* Generated on: Wed Dec 23 11:25:36 CET 2026 / 8.6.1 */




#ifndef TCP_EXT_H
#define TCP_EXT_H

/*Events which can be sent to the state-machine  */
typedef enum
{
	evAbort=0U,
	evActiveOpen,
	evClose,
	evPassiveOpen,
	evRcvAck,
	evRcvAckOfFin,
	evRcvAckOfSyn,
	evRcvData,
	evRcvFin,
	evRcvRst,
	evRcvSyn,
	evRcvSynAck,
	evSend,
	evSendReady,
	TCP_NO_MSG
} TCP_EVENT_T;

/* Message carrying the event and, for events that have fields, their payload. */
typedef struct {
	uint32_t localIp;
	uint16_t localPort;
	uint32_t remoteIp;
	uint16_t remotePort;
} TCP_EVACTIVEOPEN_T;

typedef struct {
	uint32_t localIp;
	uint16_t localPort;
} TCP_EVPASSIVEOPEN_T;

typedef struct {
	TCP_EVENT_T msg;
	union {
		TCP_EVACTIVEOPEN_T evActiveOpen;
		TCP_EVPASSIVEOPEN_T evPassiveOpen;
	} data;
} TCP_MSG_T;


#endif // TCP_EXT_H
