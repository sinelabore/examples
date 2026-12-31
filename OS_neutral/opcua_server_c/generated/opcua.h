/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually*/
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */


#ifndef OPCUA_H
#define OPCUA_H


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
#define OPCUA_TM_WAITFORHELLO_0 0U /* WaitForHello: after(10s) -> Disconnected */
#define OPCUA_TM_WAITFOROPEN_0 1U /* WaitForOpen: after(10s) -> Disconnected */
#define OPCUA_TM_OPEN_0 2U /* Open: after(channelLife ms) -> Disconnected */
#define OPCUA_TM_COUNT 3U

/* The model's literal durations must fit TS_TICKS_T: one that does not fails to
   compile here; see TS_TICKS_TYPE and TS_TICK_US in timer_service.h. */
typedef char OPCUA_TS_FITS_0[(TS_S_FITS(10U)) ? 1 : -1]; /* TS_S(10U) */

/* Defines and enums of the class (public), see the class in the model */
#define HEADER_SIZE 8U
#define BUFFER_SIZE_MIN 1024U
#define PROTOCOL_VERSION 0U
#define SEQUENCE_WRAP 4294966271U
#define LIFETIME_MIN 1000U
#define LIFETIME_MAX 3600000U
#define TOKEN_ISSUE 0U
#define TOKEN_RENEW 1U
#define MODE_NONE 1U
#define MODE_SIGN_AND_ENCRYPT 3U
#define NONCE_MIN 32U
#define NONCE_MAX 128U
#define NULL_LENGTH 0xFFFFFFFFU
#define SEQUENCE_AT 16U
#define LATER 0xFFFFFFFFU
#define RESULTS_AT 64U
#define SUBSCRIPTION_CALLS_MAX 100U

typedef enum {
	Accepted,
	Faulted,
	Refused,
	Ignored
} VERDICT_T;

/* State definitions */
typedef enum{
	Connected,
	Disconnected,
	Open,
	Ready,
	WaitForHello,
	WaitForOpen,
	__OPCUA_LAST_STATE__} OPCUA_STATES_T;






/* Predefined types required by the codegen. You can provide your own  */
/* definitions by setting the following define somewhere in your built env. */
#ifndef PROVIDE_OWN_OPCUA_STATEMACHINE_TYPES
	typedef uint8_t OPCUA_ENTRY_FLAG_T;
	typedef OPCUA_STATES_T OPCUA_STATEVAR_T;
	typedef uint8_t OPCUA_INST_ID_T;
	typedef uint8_t OPCUA_EV_CONSUMED_FLAG_T ;
#endif // PROVIDE_OWN_OPCUA_STATEMACHINE_TYPES

/* Instance data definition of state machine */
typedef struct {
	OPCUA_ENTRY_FLAG_T disconnectedEntry;
	OPCUA_STATEVAR_T stateVar;
	OPCUA_STATEVAR_T stateVarConnected;
	OPCUA_STATEVAR_T stateVarOpen;

	/* Start of user defined attributes */
	BUFFER_T request;
	BUFFER_T reply;
	uint32_t wanted;
	VERDICT_T verdict;
	uint32_t error;
	uint32_t clientVersion;
	uint32_t receiveSize;
	uint32_t sendSize;
	uint32_t channelId;
	uint32_t tokenId;
	uint32_t tokenExpires;
	uint32_t previousToken;
	uint32_t previousExpires;
	uint32_t lifetime;
	uint32_t channelLife;
	bool sequenceKnown;
	uint32_t receiveSequence;
	uint32_t sendSequence;
	uint32_t requestId;
	uint32_t requestHandle;
	uint32_t authToken;
	uint32_t patience;
	uint32_t service;
	BROWSE_T query;
	uint32_t login;
	bool pointUsed;
	uint32_t stamps;
	SECURITY_T security;
	/* End of user defined attributes */

	/* Timers (UseTimerService) */
	uint8_t timer[OPCUA_TM_COUNT]; /* TS_IDLE, TS_RUNNING, TS_EXPIRED */
	TS_SERVICE_T * timerService; /* set before the first call of the machine */

	OPCUA_INST_ID_T inst_id;
} OPCUA_INSTANCEDATA_T ;

/* Helper to initialize the machine's instance data */
#define OPCUA_INSTANCEDATA_INIT {\
	1,\
	(OPCUA_STATEVAR_T) Disconnected /* set init state of top state */,\
	(OPCUA_STATEVAR_T) WaitForHello /* set init state of Connected */,\
	(OPCUA_STATEVAR_T) Ready /* set init state of Open */,\
	{{0U}, 0U, 0U, 0U, false} /* init for user defined attribute request */,\
	{{0U}, 0U, 0U, 0U, false} /* init for user defined attribute reply */,\
	HEADER_SIZE /* init for user defined attribute wanted */,\
	Accepted /* init for user defined attribute verdict */,\
	Good /* init for user defined attribute error */,\
	0U /* init for user defined attribute clientVersion */,\
	BUFFER_SIZE /* init for user defined attribute receiveSize */,\
	BUFFER_SIZE /* init for user defined attribute sendSize */,\
	0U /* init for user defined attribute channelId */,\
	0U /* init for user defined attribute tokenId */,\
	0U /* init for user defined attribute tokenExpires */,\
	0U /* init for user defined attribute previousToken */,\
	0U /* init for user defined attribute previousExpires */,\
	0U /* init for user defined attribute lifetime */,\
	0U /* init for user defined attribute channelLife */,\
	false /* init for user defined attribute sequenceKnown */,\
	0U /* init for user defined attribute receiveSequence */,\
	0U /* init for user defined attribute sendSequence */,\
	0U /* init for user defined attribute requestId */,\
	0U /* init for user defined attribute requestHandle */,\
	0U /* init for user defined attribute authToken */,\
	0U /* init for user defined attribute patience */,\
	0U /* init for user defined attribute service */,\
	{0U, NULL, 0U, 0U, false, 0U, 0U, 0U, 0U} /* init for user defined attribute query */,\
	0U /* init for user defined attribute login */,\
	false /* init for user defined attribute pointUsed */,\
	0U /* init for user defined attribute stamps */,\
	{0} /* init for user defined attribute security */,\
	{0U} /* timers */,\
	NULL /* timerService */,\
	0 /* instance id */ } 


/* user defined functions */
void startConnection(OPCUA_INSTANCEDATA_T * const instanceVar);

VERDICT_T refuse(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t status);

VERDICT_T fault(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t status);

OPCUA_EVENT_T nextMessage(OPCUA_INSTANCEDATA_T * const instanceVar);

VERDICT_T checkHello(OPCUA_INSTANCEDATA_T * const instanceVar);

VERDICT_T checkOpen(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t unlockOpen(OPCUA_INSTANCEDATA_T * const instanceVar, const SECURITY_HEADER_T * header);

VERDICT_T checkMessage(OPCUA_INSTANCEDATA_T * const instanceVar);

bool checkToken(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t token);

bool checkSequence(OPCUA_INSTANCEDATA_T * const instanceVar);

void grantToken(OPCUA_INSTANCEDATA_T * const instanceVar);

void sendAcknowledge(OPCUA_INSTANCEDATA_T * const instanceVar);

void sendError(OPCUA_INSTANCEDATA_T * const instanceVar);

void beginOpenReply(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t type, uint32_t result);

void sendOpenResponse(OPCUA_INSTANCEDATA_T * const instanceVar);

void finishOpenReply(OPCUA_INSTANCEDATA_T * const instanceVar);

void sendOpenFault(OPCUA_INSTANCEDATA_T * const instanceVar);

void beginReply(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t type, uint32_t result);

void sendFault(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t status);

void finishReply(OPCUA_INSTANCEDATA_T * const instanceVar);

void handleService(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t getEndpoints(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t createSession(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t activateSession(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t closeSession(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t otherService(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t askSession(OPCUA_INSTANCEDATA_T * const instanceVar, SESSION_EVENT_T event);

uint32_t browse(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t checkQuery(OPCUA_INSTANCEDATA_T * const instanceVar);

void putReferences(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t left);

uint32_t browseNext(OPCUA_INSTANCEDATA_T * const instanceVar);

bool takePoint(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t releasePoints(OPCUA_INSTANCEDATA_T * const instanceVar, uint32_t left);

uint32_t readValues(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t readNode(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t writeValues(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t writeNode(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t findServers(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t registerNodes(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t unregisterNodes(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t translatePaths(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t translatePath(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t takeStep(OPCUA_INSTANCEDATA_T * const instanceVar, STEP_T * step, MATCHES_T * matches);

uint32_t createSubscription(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t modifySubscription(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t setPublishingMode(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t deleteSubscriptions(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t publish(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t republish(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t createItems(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t createItem(OPCUA_INSTANCEDATA_T * const instanceVar, uint8_t subscription, uint32_t publishing);

uint32_t modifyItems(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t modifyItem(OPCUA_INSTANCEDATA_T * const instanceVar, uint8_t subscription, uint32_t publishing);

uint32_t setMonitoringMode(OPCUA_INSTANCEDATA_T * const instanceVar);

uint32_t deleteItems(OPCUA_INSTANCEDATA_T * const instanceVar);

/* end user defined functions */

/* Init function of the state machine. Must be called once before using any other function. */
void opcuaInitMachine(OPCUA_INSTANCEDATA_T * const instanceVar, OPCUA_INST_ID_T instId);

/* Hand a timeout from the timer service to the machine; ignored unless the timer runs. */
void opcuaSetTimeout(OPCUA_INSTANCEDATA_T * const instanceVar, uint16_t id);

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t opcuaTimeoutPending(const OPCUA_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to reset history */
#define OPCUA_RESET_HISTORY_CONNECTED(instance) ((&(instance))->stateVarConnected=WaitForHello)
#define OPCUA_RESET_HISTORY_OPEN(instance) ((&(instance))->stateVarOpen=Ready)

/* Prototype of the state machine function */
void  opcua(OPCUA_INSTANCEDATA_T *instanceVar, OPCUA_EVENT_T  msg);


/* Prototype of the reset machine function */
void opcuaResetMachine(OPCUA_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to reset history */
void opcuaResetHistoryConnected(OPCUA_INSTANCEDATA_T * const instanceVar);
void opcuaResetHistoryOpen(OPCUA_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to find out if the machine is in a certain state*/
uint8_t opcuaIsInConnected(const OPCUA_INSTANCEDATA_T * const instanceVar);
uint8_t opcuaIsInDisconnected(const OPCUA_INSTANCEDATA_T * const instanceVar);
uint8_t opcuaIsInOpen(const OPCUA_INSTANCEDATA_T * const instanceVar);
uint8_t opcuaIsInReady(const OPCUA_INSTANCEDATA_T * const instanceVar);
uint8_t opcuaIsInWaitForHello(const OPCUA_INSTANCEDATA_T * const instanceVar);
uint8_t opcuaIsInWaitForOpen(const OPCUA_INSTANCEDATA_T * const instanceVar);


/* Macros to test if the machine is in a certain state. */
#define OPCUA_IS_IN_CONNECTED(instance) (((instance).stateVar == Connected) ? (1U) : (0U))
#define OPCUA_IS_IN_DISCONNECTED(instance) (((instance).stateVar == Disconnected) ? (1U) : (0U))
#define OPCUA_IS_IN_OPEN(instance) ((((instance).stateVarConnected == Open) && ((instance).stateVar == Connected)) ? (1U) : (0U))
#define OPCUA_IS_IN_READY(instance) ((((instance).stateVarOpen == Ready) && ((instance).stateVarConnected == Open) && ((instance).stateVar == Connected)) ? (1U) : (0U))
#define OPCUA_IS_IN_WAITFORHELLO(instance) ((((instance).stateVarConnected == WaitForHello) && ((instance).stateVar == Connected)) ? (1U) : (0U))
#define OPCUA_IS_IN_WAITFOROPEN(instance) ((((instance).stateVarConnected == WaitForOpen) && ((instance).stateVar == Connected)) ? (1U) : (0U))


/* Helper returning the innermost active state.*/
OPCUA_STATES_T opcuaGetInnermostActiveState(const OPCUA_INSTANCEDATA_T * const instanceVar);

/* Helper returning the innermost active state of each active region: writes at most max
   of them to states and returns their number. OPCUA_MAX_ACTIVE_STATES is enough. */
#define OPCUA_MAX_ACTIVE_STATES 1U
uint8_t opcuaGetInnermostActiveStates(const OPCUA_INSTANCEDATA_T * const instanceVar, OPCUA_STATES_T * const states, uint8_t max);


#endif // OPCUA_H
