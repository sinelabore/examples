/* A Modbus TCP server - a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/modbus modbus.xml   */
/* This file is generated from modbus.xml - do not edit manually*/
/* Generated on: Sun Dec 27 14:23:00 CET 2026 / 8.6.1 */


#ifndef MODBUS_H
#define MODBUS_H


/* Header to define simple data types. See 'AdditionalMachineInclude' */
#include <stdint.h>
#include <stdbool.h>
#include "adu.h"
#include "modbus_trace.h"

/* Timer service, see UseTimerService */
#include "timer_service.h"

/* Timer ids, one per timed transition */
#define MODBUS_TM_RECEIVING_0 0U /* Receiving: after(2s) -> Disconnected */
#define MODBUS_TM_COUNT 1U

/* The model's literal durations must fit TS_TICKS_T: one that does not fails to
   compile here; see TS_TICKS_TYPE and TS_TICK_US in timer_service.h. */
typedef char MODBUS_TS_FITS_0[(TS_S_FITS(2U)) ? 1 : -1]; /* TS_S(2U) */

/* Defines and enums of the class (public), see the class in the model */
#define MBAP_SIZE 7U
#define LENGTH_MAX 254U
#define REGISTER_COUNT 100U
#define INPUT_REGISTER_COUNT 2U
#define COIL_COUNT 100U
#define DISCRETE_INPUT_COUNT 2U
#define COIL_ON 0xFF00U
#define COIL_OFF 0U

typedef enum {
	NoProblem = 0,
	IllegalFunction = 1,
	IllegalAddress = 2,
	IllegalValue = 3
} PROBLEM_T;
typedef enum {
	HoldingRegisters,
	InputRegisters
} REGISTER_KIND_T;
typedef enum {
	Coils,
	DiscreteInputs
} BIT_KIND_T;

/* State definitions */
typedef enum{
	Body,
	Connected,
	Disconnected,
	Header,
	Idle,
	Receiving,
	__MODBUS_LAST_STATE__} MODBUS_STATES_T;






/* Predefined types required by the codegen. You can provide your own  */
/* definitions by setting the following define somewhere in your built env. */
#ifndef PROVIDE_OWN_MODBUS_STATEMACHINE_TYPES
	typedef uint8_t MODBUS_ENTRY_FLAG_T;
	typedef MODBUS_STATES_T MODBUS_STATEVAR_T;
	typedef uint8_t MODBUS_INST_ID_T;
	typedef uint8_t MODBUS_EV_CONSUMED_FLAG_T ;
#endif // PROVIDE_OWN_MODBUS_STATEMACHINE_TYPES

/* Instance data definition of state machine */
typedef struct {
	MODBUS_ENTRY_FLAG_T disconnectedEntry;
	MODBUS_STATEVAR_T stateVar;
	MODBUS_STATEVAR_T stateVarConnected;
	MODBUS_STATEVAR_T stateVarReceiving;

	/* Start of user defined attributes */
	ADU_T request;
	ADU_T reply;
	uint16_t received;
	uint16_t wanted;
	uint16_t protocolId;
	uint16_t length;
	uint8_t functionCode;
	/* End of user defined attributes */

	/* Timers (UseTimerService) */
	uint8_t timer[MODBUS_TM_COUNT]; /* TS_IDLE, TS_RUNNING, TS_EXPIRED */
	TS_SERVICE_T * timerService; /* set before the first call of the machine */

	MODBUS_INST_ID_T inst_id;
} MODBUS_INSTANCEDATA_T ;

/* Helper to initialize the machine's instance data */
#define MODBUS_INSTANCEDATA_INIT {\
	1,\
	(MODBUS_STATEVAR_T) Disconnected /* set init state of top state */,\
	(MODBUS_STATEVAR_T) Idle /* set init state of Connected */,\
	(MODBUS_STATEVAR_T) Header /* set init state of Receiving */,\
	{{0U}, 0U} /* init for user defined attribute request */,\
	{{0U}, 0U} /* init for user defined attribute reply */,\
	0U /* init for user defined attribute received */,\
	1U /* init for user defined attribute wanted */,\
	0U /* init for user defined attribute protocolId */,\
	0U /* init for user defined attribute length */,\
	0U /* init for user defined attribute functionCode */,\
	{0U} /* timers */,\
	NULL /* timerService */,\
	0 /* instance id */ } 


/* user defined functions */
void readHeader(MODBUS_INSTANCEDATA_T * const instanceVar);

void handleRequest(MODBUS_INSTANCEDATA_T * const instanceVar);

PROBLEM_T readRegisters(MODBUS_INSTANCEDATA_T * const instanceVar, REGISTER_KIND_T kind);

PROBLEM_T writeRegister(MODBUS_INSTANCEDATA_T * const instanceVar);

PROBLEM_T writeRegisters(MODBUS_INSTANCEDATA_T * const instanceVar);

PROBLEM_T readBits(MODBUS_INSTANCEDATA_T * const instanceVar, BIT_KIND_T kind);

PROBLEM_T writeCoil(MODBUS_INSTANCEDATA_T * const instanceVar);

PROBLEM_T writeCoils(MODBUS_INSTANCEDATA_T * const instanceVar);

/* end user defined functions */

/* Init function of the state machine. Must be called once before using any other function. */
void modbusInitMachine(MODBUS_INSTANCEDATA_T * const instanceVar, MODBUS_INST_ID_T instId);

/* Hand a timeout from the timer service to the machine; ignored unless the timer runs. */
void modbusSetTimeout(MODBUS_INSTANCEDATA_T * const instanceVar, uint16_t id);

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t modbusTimeoutPending(const MODBUS_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to reset history */
#define MODBUS_RESET_HISTORY_CONNECTED(instance) ((&(instance))->stateVarConnected=Idle)
#define MODBUS_RESET_HISTORY_RECEIVING(instance) ((&(instance))->stateVarReceiving=Header)

/* Prototype of the state machine function */
void  modbus(MODBUS_INSTANCEDATA_T *instanceVar, MODBUS_EVENT_T  msg);


/* Prototype of the reset machine function */
void modbusResetMachine(MODBUS_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to reset history */
void modbusResetHistoryConnected(MODBUS_INSTANCEDATA_T * const instanceVar);
void modbusResetHistoryReceiving(MODBUS_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to find out if the machine is in a certain state*/
uint8_t modbusIsInBody(const MODBUS_INSTANCEDATA_T * const instanceVar);
uint8_t modbusIsInConnected(const MODBUS_INSTANCEDATA_T * const instanceVar);
uint8_t modbusIsInDisconnected(const MODBUS_INSTANCEDATA_T * const instanceVar);
uint8_t modbusIsInHeader(const MODBUS_INSTANCEDATA_T * const instanceVar);
uint8_t modbusIsInIdle(const MODBUS_INSTANCEDATA_T * const instanceVar);
uint8_t modbusIsInReceiving(const MODBUS_INSTANCEDATA_T * const instanceVar);


/* Macros to test if the machine is in a certain state. */
#define MODBUS_IS_IN_BODY(instance) ((((instance).stateVarReceiving == Body) && ((instance).stateVarConnected == Receiving) && ((instance).stateVar == Connected)) ? (1U) : (0U))
#define MODBUS_IS_IN_CONNECTED(instance) (((instance).stateVar == Connected) ? (1U) : (0U))
#define MODBUS_IS_IN_DISCONNECTED(instance) (((instance).stateVar == Disconnected) ? (1U) : (0U))
#define MODBUS_IS_IN_HEADER(instance) ((((instance).stateVarReceiving == Header) && ((instance).stateVarConnected == Receiving) && ((instance).stateVar == Connected)) ? (1U) : (0U))
#define MODBUS_IS_IN_IDLE(instance) ((((instance).stateVarConnected == Idle) && ((instance).stateVar == Connected)) ? (1U) : (0U))
#define MODBUS_IS_IN_RECEIVING(instance) ((((instance).stateVarConnected == Receiving) && ((instance).stateVar == Connected)) ? (1U) : (0U))


/* Helper returning the innermost active state.*/
MODBUS_STATES_T modbusGetInnermostActiveState(const MODBUS_INSTANCEDATA_T * const instanceVar);

/* Helper returning the innermost active state of each active region: writes at most max
   of them to states and returns their number. MODBUS_MAX_ACTIVE_STATES is enough. */
#define MODBUS_MAX_ACTIVE_STATES 1U
uint8_t modbusGetInnermostActiveStates(const MODBUS_INSTANCEDATA_T * const instanceVar, MODBUS_STATES_T * const states, uint8_t max);


#endif // MODBUS_H
