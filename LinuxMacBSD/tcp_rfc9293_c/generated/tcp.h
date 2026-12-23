/* The TCP connection state machine of RFC 9293 - a SinelaboreRT example */

/* Command line options: -p ssc -l cx -o ../generated/tcp tcp.xml   */
/* This file is generated from tcp.xml - do not edit manually*/
/* Generated on: Wed Dec 23 11:25:36 CET 2026 / 8.6.1 */


#ifndef TCP_H
#define TCP_H


/* Header to define simple data types. See 'AdditionalMachineInclude' */
#include <stdint.h>
#include <stdbool.h>
#include "tcb.h"

/* Timer service, see UseTimerService */
#include "timer_service.h"

/* Timer ids: the named timers, then one per timed transition without a name */
#define TCP_TM_RTOTIMER 0U /* rtoTimer: SynSent: after(TCB->rto ms) -> RetrySynSent, SynRcvd: after(TCB->rto ms) -> RetrySynRcvd, Established: after(TCB->rto ms) -> RetryEstablished, FinWait1: after(TCB->rto ms) -> RetryFinWait1, CloseWait: after(TCB->rto ms) -> RetryCloseWait, Closing: after(TCB->rto ms) -> RetryClosing, LastAck: after(TCB->rto ms) -> RetryLastAck */
#define TCP_TM_TIMEWAIT_0 1U /* TimeWait: after(240s) -> Closed */
#define TCP_TM_COUNT 2U
#define TCP_TM_NAMED_COUNT 1U

/* Timer names as the model writes them, for calls of the timer service in the
   application's own code. Keep them unique in the project. */
#define rtoTimer TCP_TM_RTOTIMER

/* The model's literal durations must fit TS_TICKS_T: one that does not fails to
   compile here; see TS_TICKS_TYPE and TS_TICK_US in timer_service.h. */
typedef char TCP_TS_FITS_0[(TS_S_FITS(240U)) ? 1 : -1]; /* TS_S(240U) */

/* State definitions */
typedef enum{
	Closed,
	CloseWait,
	Closing,
	Connected,
	Established,
	FinWait1,
	FinWait2,
	LastAck,
	Listen,
	Open,
	SynRcvd,
	SynSent,
	TimeWait,
	__TCP_LAST_STATE__} TCP_STATES_T;






/* Predefined types required by the codegen. You can provide your own  */
/* definitions by setting the following define somewhere in your built env. */
#ifndef PROVIDE_OWN_TCP_STATEMACHINE_TYPES
	typedef uint8_t TCP_ENTRY_FLAG_T;
	typedef TCP_STATES_T TCP_STATEVAR_T;
	typedef uint8_t TCP_INST_ID_T;
	typedef uint8_t TCP_EV_CONSUMED_FLAG_T ;
#endif // PROVIDE_OWN_TCP_STATEMACHINE_TYPES

/* Instance data definition of state machine */
typedef struct {
	TCP_ENTRY_FLAG_T closedEntry;
	TCP_STATEVAR_T stateVar;
	TCP_STATEVAR_T stateVarOpen;
	TCP_STATEVAR_T stateVarConnected;

	/* Start of user defined attributes */
	TCB_T tcb;
	/* End of user defined attributes */

	/* Timers (UseTimerService) */
	uint8_t timer[TCP_TM_COUNT]; /* TS_IDLE, TS_RUNNING, TS_EXPIRED */
	TS_TICKS_T timerTime[TCP_TM_NAMED_COUNT]; /* a named timer's time while it does not run */
	TS_SERVICE_T * timerService; /* set before the first call of the machine */

	TCP_INST_ID_T inst_id;
} TCP_INSTANCEDATA_T ;

/* Helper to initialize the machine's instance data */
#define TCP_INSTANCEDATA_INIT {\
	1,\
	(TCP_STATEVAR_T) Closed /* set init state of top state */,\
	(TCP_STATEVAR_T) Listen /* set init state of Open */,\
	(TCP_STATEVAR_T) SynRcvd /* set init state of Connected */,\
	{0} /* init for user defined attribute tcb */,\
	{0U} /* timers */,\
	{0U} /* timer times */,\
	NULL /* timerService */,\
	0 /* instance id */ } 


/* user defined functions */
bool unacked(TCP_INSTANCEDATA_T * const instanceVar);

bool unsent(TCP_INSTANCEDATA_T * const instanceVar);

bool retriesLeft(TCP_INSTANCEDATA_T * const instanceVar);

bool remoteKnown(TCP_INSTANCEDATA_T * const instanceVar);

bool activeOpen(TCP_INSTANCEDATA_T * const instanceVar);

bool nothingQueued(TCP_INSTANCEDATA_T * const instanceVar);

/* end user defined functions */

/* Init function of the state machine. Must be called once before using any other function. */
void tcpInitMachine(TCP_INSTANCEDATA_T * const instanceVar, TCP_INST_ID_T instId);

/* Hand a timeout from the timer service to the machine; ignored unless the timer runs. */
void tcpSetTimeout(TCP_INSTANCEDATA_T * const instanceVar, uint16_t id);

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t tcpTimeoutPending(const TCP_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to reset history */
#define TCP_RESET_HISTORY_OPEN(instance) ((&(instance))->stateVarOpen=Listen)
#define TCP_RESET_HISTORY_CONNECTED(instance) ((&(instance))->stateVarConnected=SynRcvd)

/* Prototype of the state machine function */
TCP_EV_CONSUMED_FLAG_T tcp(TCP_INSTANCEDATA_T *instanceVar, const TCP_MSG_T *userData);


/* Prototype of the reset machine function */
void tcpResetMachine(TCP_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to reset history */
void tcpResetHistoryOpen(TCP_INSTANCEDATA_T * const instanceVar);
void tcpResetHistoryConnected(TCP_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to find out if the machine is in a certain state*/
uint8_t tcpIsInCloseWait(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInClosed(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInClosing(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInConnected(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInEstablished(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInFinWait1(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInFinWait2(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInLastAck(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInListen(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInOpen(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInSynRcvd(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInSynSent(const TCP_INSTANCEDATA_T * const instanceVar);
uint8_t tcpIsInTimeWait(const TCP_INSTANCEDATA_T * const instanceVar);


/* Macros to test if the machine is in a certain state. */
#define TCP_IS_IN_CLOSEWAIT(instance) ((((instance).stateVarConnected == CloseWait) && ((instance).stateVarOpen == Connected) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_CLOSED(instance) (((instance).stateVar == Closed) ? (1U) : (0U))
#define TCP_IS_IN_CLOSING(instance) ((((instance).stateVarOpen == Closing) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_CONNECTED(instance) ((((instance).stateVarOpen == Connected) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_ESTABLISHED(instance) ((((instance).stateVarConnected == Established) && ((instance).stateVarOpen == Connected) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_FINWAIT1(instance) ((((instance).stateVarConnected == FinWait1) && ((instance).stateVarOpen == Connected) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_FINWAIT2(instance) ((((instance).stateVarConnected == FinWait2) && ((instance).stateVarOpen == Connected) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_LASTACK(instance) ((((instance).stateVarOpen == LastAck) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_LISTEN(instance) ((((instance).stateVarOpen == Listen) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_OPEN(instance) (((instance).stateVar == Open) ? (1U) : (0U))
#define TCP_IS_IN_SYNRCVD(instance) ((((instance).stateVarConnected == SynRcvd) && ((instance).stateVarOpen == Connected) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_SYNSENT(instance) ((((instance).stateVarOpen == SynSent) && ((instance).stateVar == Open)) ? (1U) : (0U))
#define TCP_IS_IN_TIMEWAIT(instance) ((((instance).stateVarOpen == TimeWait) && ((instance).stateVar == Open)) ? (1U) : (0U))


/* Helper returning the innermost active state.*/
TCP_STATES_T tcpGetInnermostActiveState(const TCP_INSTANCEDATA_T * const instanceVar);

/* Helper returning the innermost active state of each active region: writes at most max
   of them to states and returns their number. TCP_MAX_ACTIVE_STATES is enough. */
#define TCP_MAX_ACTIVE_STATES 1U
uint8_t tcpGetInnermostActiveStates(const TCP_INSTANCEDATA_T * const instanceVar, TCP_STATES_T * const states, uint8_t max);


#endif // TCP_H
