/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually*/
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */


#ifndef SUBSCRIPTION_H
#define SUBSCRIPTION_H


/* Header to define simple data types. See 'AdditionalMachineInclude' */
#include <stdint.h>
#include <stdbool.h>
#include "ids.h"
#include "coding.h"
#include "security.h"
#include "nodes.h"
#include "publishing.h"
#include "session_ext.h"

/* Timer service, see UseTimerService */
#include "timer_service.h"

/* Timer ids: the named timers, then one per timed transition without a name */
#define SUBSCRIPTION_TM_PUBLISHINGTIMER 0U /* publishingTimer: Normal: after() -> NormalDue, Late: after() -> LateDue, KeepAlive: after() -> KeepAliveDue */
#define SUBSCRIPTION_TM_COUNT 1U
#define SUBSCRIPTION_TM_NAMED_COUNT 1U

/* Timer names as the model writes them, for calls of the timer service in the
   application's own code. Keep them unique in the project. */
#define publishingTimer SUBSCRIPTION_TM_PUBLISHINGTIMER

/* Defines and enums of the class (public), see the class in the model */
#define MORE_BACK 17U

/* State definitions */
typedef enum{
	Closed,
	Expired,
	KeepAlive,
	Late,
	Normal,
	Running,
	__SUBSCRIPTION_LAST_STATE__} SUBSCRIPTION_STATES_T;






/* Predefined types required by the codegen. You can provide your own  */
/* definitions by setting the following define somewhere in your built env. */
#ifndef PROVIDE_OWN_SUBSCRIPTION_STATEMACHINE_TYPES
	typedef uint8_t SUBSCRIPTION_ENTRY_FLAG_T;
	typedef SUBSCRIPTION_STATES_T SUBSCRIPTION_STATEVAR_T;
	typedef uint8_t SUBSCRIPTION_INST_ID_T;
	typedef uint8_t SUBSCRIPTION_EV_CONSUMED_FLAG_T ;
#endif // PROVIDE_OWN_SUBSCRIPTION_STATEMACHINE_TYPES

/* Instance data definition of state machine */
typedef struct {
	SUBSCRIPTION_ENTRY_FLAG_T closedEntry;
	SUBSCRIPTION_STATEVAR_T stateVar;
	SUBSCRIPTION_STATEVAR_T stateVarRunning;

	/* Start of user defined attributes */
	uint32_t id;
	uint32_t owner;
	uint32_t interval;
	uint32_t due;
	uint32_t wait;
	uint32_t lifetime;
	uint32_t keepAlive;
	uint32_t most;
	uint8_t priority;
	bool enabled;
	uint32_t lifetimeLeft;
	uint32_t keepAliveLeft;
	uint32_t sequence;
	bool messageSent;
	bool more;
	bool requested;
	uint32_t turn;
	uint32_t served;
	/* End of user defined attributes */

	/* Timers (UseTimerService) */
	uint8_t timer[SUBSCRIPTION_TM_COUNT]; /* TS_IDLE, TS_RUNNING, TS_EXPIRED */
	TS_TICKS_T timerTime[SUBSCRIPTION_TM_NAMED_COUNT]; /* a named timer's time while it does not run */
	TS_SERVICE_T * timerService; /* set before the first call of the machine */

	SUBSCRIPTION_INST_ID_T inst_id;
} SUBSCRIPTION_INSTANCEDATA_T ;

/* Helper to initialize the machine's instance data */
#define SUBSCRIPTION_INSTANCEDATA_INIT {\
	1,\
	(SUBSCRIPTION_STATEVAR_T) Closed /* set init state of top state */,\
	(SUBSCRIPTION_STATEVAR_T) Normal /* set init state of Running */,\
	0U /* init for user defined attribute id */,\
	0U /* init for user defined attribute owner */,\
	1000U /* init for user defined attribute interval */,\
	0U /* init for user defined attribute due */,\
	1000U /* init for user defined attribute wait */,\
	30U /* init for user defined attribute lifetime */,\
	10U /* init for user defined attribute keepAlive */,\
	0U /* init for user defined attribute most */,\
	0U /* init for user defined attribute priority */,\
	false /* init for user defined attribute enabled */,\
	30U /* init for user defined attribute lifetimeLeft */,\
	10U /* init for user defined attribute keepAliveLeft */,\
	1U /* init for user defined attribute sequence */,\
	false /* init for user defined attribute messageSent */,\
	false /* init for user defined attribute more */,\
	false /* init for user defined attribute requested */,\
	0U /* init for user defined attribute turn */,\
	0U /* init for user defined attribute served */,\
	{0U} /* timers */,\
	{0U} /* timer times */,\
	NULL /* timerService */,\
	0 /* instance id */ } 


/* user defined functions */
void startCounting(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

void beginCycle(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

bool hasNews(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

void startCycle(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

void sampleItems(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

void putMessageHead(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar, BUFFER_T * b, uint32_t elements);

void sendValues(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

void sendKeepAlive(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

void sendFarewell(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

/* end user defined functions */

/* Init function of the state machine. Must be called once before using any other function. */
void subscriptionInitMachine(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar, SUBSCRIPTION_INST_ID_T instId);

/* Hand a timeout from the timer service to the machine; ignored unless the timer runs. */
void subscriptionSetTimeout(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar, uint16_t id);

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t subscriptionTimeoutPending(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to reset history */
#define SUBSCRIPTION_RESET_HISTORY_RUNNING(instance) ((&(instance))->stateVarRunning=Normal)

/* Prototype of the state machine function */
void  subscription(SUBSCRIPTION_INSTANCEDATA_T *instanceVar, SUBSCRIPTION_EVENT_T  msg);


/* Prototype of the reset machine function */
void subscriptionResetMachine(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to reset history */
void subscriptionResetHistoryRunning(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to find out if the machine is in a certain state*/
uint8_t subscriptionIsInClosed(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);
uint8_t subscriptionIsInExpired(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);
uint8_t subscriptionIsInKeepAlive(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);
uint8_t subscriptionIsInLate(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);
uint8_t subscriptionIsInNormal(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);
uint8_t subscriptionIsInRunning(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);


/* Macros to test if the machine is in a certain state. */
#define SUBSCRIPTION_IS_IN_CLOSED(instance) (((instance).stateVar == Closed) ? (1U) : (0U))
#define SUBSCRIPTION_IS_IN_EXPIRED(instance) (((instance).stateVar == Expired) ? (1U) : (0U))
#define SUBSCRIPTION_IS_IN_KEEPALIVE(instance) ((((instance).stateVarRunning == KeepAlive) && ((instance).stateVar == Running)) ? (1U) : (0U))
#define SUBSCRIPTION_IS_IN_LATE(instance) ((((instance).stateVarRunning == Late) && ((instance).stateVar == Running)) ? (1U) : (0U))
#define SUBSCRIPTION_IS_IN_NORMAL(instance) ((((instance).stateVarRunning == Normal) && ((instance).stateVar == Running)) ? (1U) : (0U))
#define SUBSCRIPTION_IS_IN_RUNNING(instance) (((instance).stateVar == Running) ? (1U) : (0U))


/* Helper returning the innermost active state.*/
SUBSCRIPTION_STATES_T subscriptionGetInnermostActiveState(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar);

/* Helper returning the innermost active state of each active region: writes at most max
   of them to states and returns their number. SUBSCRIPTION_MAX_ACTIVE_STATES is enough. */
#define SUBSCRIPTION_MAX_ACTIVE_STATES 1U
uint8_t subscriptionGetInnermostActiveStates(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar, SUBSCRIPTION_STATES_T * const states, uint8_t max);


#endif // SUBSCRIPTION_H
