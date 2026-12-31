/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually*/
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */


#ifndef SESSION_H
#define SESSION_H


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

/* Timer ids, one per timed transition */
#define SESSION_TM_CREATED_0 0U /* Created: after(timeout ms) -> Free */
#define SESSION_TM_ACTIVE_0 1U /* Active: after(timeout ms) -> Free */
#define SESSION_TM_COUNT 2U

/* State definitions */
typedef enum{
	Active,
	Created,
	Free,
	__SESSION_LAST_STATE__} SESSION_STATES_T;






/* Predefined types required by the codegen. You can provide your own  */
/* definitions by setting the following define somewhere in your built env. */
#ifndef PROVIDE_OWN_SESSION_STATEMACHINE_TYPES
	typedef uint8_t SESSION_ENTRY_FLAG_T;
	typedef SESSION_STATES_T SESSION_STATEVAR_T;
	typedef uint8_t SESSION_INST_ID_T;
	typedef uint8_t SESSION_EV_CONSUMED_FLAG_T ;
#endif // PROVIDE_OWN_SESSION_STATEMACHINE_TYPES

/* Instance data definition of state machine */
typedef struct {
	SESSION_ENTRY_FLAG_T freeEntry;
	SESSION_STATEVAR_T stateVar;
	
	/* Start of user defined attributes */
	uint32_t number;
	uint32_t token;
	uint32_t channel;
	uint32_t timeout;
	uint32_t asking;
	uint32_t user;
	uint32_t login;
	PRINT_T client;
	NONCE_T nonce;
	BROWSE_T paused;
	PUBLISH_QUEUE_T requests;
	uint32_t result;
	/* End of user defined attributes */

	/* Timers (UseTimerService) */
	uint8_t timer[SESSION_TM_COUNT]; /* TS_IDLE, TS_RUNNING, TS_EXPIRED */
	TS_SERVICE_T * timerService; /* set before the first call of the machine */

	SESSION_INST_ID_T inst_id;
} SESSION_INSTANCEDATA_T ;

/* Helper to initialize the machine's instance data */
#define SESSION_INSTANCEDATA_INIT {\
	1,\
	(SESSION_STATEVAR_T) Free /* set init state of top state */,\
	0U /* init for user defined attribute number */,\
	0U /* init for user defined attribute token */,\
	0U /* init for user defined attribute channel */,\
	0U /* init for user defined attribute timeout */,\
	0U /* init for user defined attribute asking */,\
	0U /* init for user defined attribute user */,\
	0U /* init for user defined attribute login */,\
	{{0U}} /* init for user defined attribute client */,\
	{{0U}} /* init for user defined attribute nonce */,\
	{0U, NULL, 0U, 0U, false, 0U, 0U, 0U, 0U} /* init for user defined attribute paused */,\
	{0U} /* init for user defined attribute requests */,\
	Good /* init for user defined attribute result */,\
	{0U} /* timers */,\
	NULL /* timerService */,\
	0 /* instance id */ } 


/* user defined functions */
void endSession(SESSION_INSTANCEDATA_T * const instanceVar);

void servePublish(SESSION_INSTANCEDATA_T * const instanceVar);

/* end user defined functions */

/* Init function of the state machine. Must be called once before using any other function. */
void sessionInitMachine(SESSION_INSTANCEDATA_T * const instanceVar, SESSION_INST_ID_T instId);

/* Hand a timeout from the timer service to the machine; ignored unless the timer runs. */
void sessionSetTimeout(SESSION_INSTANCEDATA_T * const instanceVar, uint16_t id);

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t sessionTimeoutPending(const SESSION_INSTANCEDATA_T * const instanceVar);


/* Prototype of the state machine function */
void  session(SESSION_INSTANCEDATA_T *instanceVar, SESSION_EVENT_T  msg);


/* Prototype of the reset machine function */
void sessionResetMachine(SESSION_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to find out if the machine is in a certain state*/
uint8_t sessionIsInActive(const SESSION_INSTANCEDATA_T * const instanceVar);
uint8_t sessionIsInCreated(const SESSION_INSTANCEDATA_T * const instanceVar);
uint8_t sessionIsInFree(const SESSION_INSTANCEDATA_T * const instanceVar);


/* Macros to test if the machine is in a certain state. */
#define SESSION_IS_IN_ACTIVE(instance) (((instance).stateVar == Active) ? (1U) : (0U))
#define SESSION_IS_IN_CREATED(instance) (((instance).stateVar == Created) ? (1U) : (0U))
#define SESSION_IS_IN_FREE(instance) (((instance).stateVar == Free) ? (1U) : (0U))


/* Helper returning the innermost active state.*/
SESSION_STATES_T sessionGetInnermostActiveState(const SESSION_INSTANCEDATA_T * const instanceVar);

/* Helper returning the innermost active state of each active region: writes at most max
   of them to states and returns their number. SESSION_MAX_ACTIVE_STATES is enough. */
#define SESSION_MAX_ACTIVE_STATES 1U
uint8_t sessionGetInnermostActiveStates(const SESSION_INSTANCEDATA_T * const instanceVar, SESSION_STATES_T * const states, uint8_t max);


#endif // SESSION_H
