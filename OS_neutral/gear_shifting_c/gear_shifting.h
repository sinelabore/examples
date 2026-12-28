/* (C) Your company *//* Command line options: -p ssc -l cx -o gear_shifting gear_shifting.xml   */
/* This file is generated from gear_shifting.xml - do not edit manually*/
/* Generated on: Fri Dec 11 19:13:20 CET 2026 / 8.6 */


#ifndef GEAR_SHIFTING_H
#define GEAR_SHIFTING_H


/* Header to define simple data types. See 'AdditionalMachineInclude' */
#include <stdint.h>
#include "gear_input.h"

/* Timer service, see UseTimerService */
#include "timer_service.h"

/* Timer ids, one per timed transition */
#define GEAR_SHIFTING_TM_SECOND_0 0U /* SECOND: after(GEAR_CH_DELAY ms) -> C_SECOND */
#define GEAR_SHIFTING_TM_THIRD_0 1U /* THIRD: after(GEAR_CH_DELAY ms) -> C_THIRD */
#define GEAR_SHIFTING_TM_FORTH_0 2U /* FORTH: after(GEAR_CH_DELAY ms) -> C_FORTH */
#define GEAR_SHIFTING_TM_COUNT 3U

/* Defines and enums of the class (public), see the class in the model */
#define GEAR_CH_DELAY 2000
#define FIRST2SECOND 10
#define SECOND2THIRD 20
#define THIRD2FORTH 50
#define SECOND2FIRST 8
#define THIRD2SECOND 15
#define FORTH2THIRD 30

/* State definitions */
typedef enum{
	FIRST,
	FORTH,
	SECOND,
	THIRD,
	__GEAR_SHIFTING_LAST_STATE__} GEAR_SHIFTING_STATES_T;






/* Predefined types required by the codegen. You can provide your own  */
/* definitions by setting the following define somewhere in your built env. */
#ifndef PROVIDE_OWN_GEAR_SHIFTING_STATEMACHINE_TYPES
	typedef uint8_t GEAR_SHIFTING_ENTRY_FLAG_T;
	typedef GEAR_SHIFTING_STATES_T GEAR_SHIFTING_STATEVAR_T;
	typedef uint8_t GEAR_SHIFTING_INST_ID_T;
	typedef uint8_t GEAR_SHIFTING_EV_CONSUMED_FLAG_T ;
#endif // PROVIDE_OWN_GEAR_SHIFTING_STATEMACHINE_TYPES

/* Instance data definition of state machine */
typedef struct {
	GEAR_SHIFTING_ENTRY_FLAG_T firstEntry;
	GEAR_SHIFTING_STATEVAR_T stateVar;
	
	/* Start of user defined attributes */
	/* End of user defined attributes */

	/* Timers (UseTimerService) */
	uint8_t timer[GEAR_SHIFTING_TM_COUNT]; /* TS_IDLE, TS_RUNNING, TS_EXPIRED */
	TS_SERVICE_T * timerService; /* set before the first call of the machine */

	GEAR_SHIFTING_INST_ID_T inst_id;
} GEAR_SHIFTING_INSTANCEDATA_T ;

/* Helper to initialize the machine's instance data */
#define GEAR_SHIFTING_INSTANCEDATA_INIT {\
	1,\
	(GEAR_SHIFTING_STATEVAR_T) FIRST /* set init state of top state */,\
	{0U} /* timers */,\
	NULL /* timerService */,\
	0 /* instance id */ } 



/* Init function of the state machine. Must be called once before using any other function. */
void gear_shiftingInitMachine(GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar, GEAR_SHIFTING_INST_ID_T instId);

/* Hand a timeout from the timer service to the machine; ignored unless the timer runs. */
void gear_shiftingSetTimeout(GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar, uint16_t id);

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t gear_shiftingTimeoutPending(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar);


/* Prototype of the state machine function */
GEAR_SHIFTING_EV_CONSUMED_FLAG_T gear_shifting(GEAR_SHIFTING_INSTANCEDATA_T *instanceVar, GEAR_SHIFTING_INPUT_T *userData);


/* Prototype of the reset machine function */
void gear_shiftingResetMachine(GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar);

/* Helper(s) to find out if the machine is in a certain state*/
uint8_t gear_shiftingIsInFIRST(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar);
uint8_t gear_shiftingIsInFORTH(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar);
uint8_t gear_shiftingIsInSECOND(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar);
uint8_t gear_shiftingIsInTHIRD(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar);


/* Macros to test if the machine is in a certain state. */
#define GEAR_SHIFTING_IS_IN_FIRST(instance) (((instance).stateVar == FIRST) ? (1U) : (0U))
#define GEAR_SHIFTING_IS_IN_FORTH(instance) (((instance).stateVar == FORTH) ? (1U) : (0U))
#define GEAR_SHIFTING_IS_IN_SECOND(instance) (((instance).stateVar == SECOND) ? (1U) : (0U))
#define GEAR_SHIFTING_IS_IN_THIRD(instance) (((instance).stateVar == THIRD) ? (1U) : (0U))


/* Helper returning the innermost active state.*/
GEAR_SHIFTING_STATES_T gear_shiftingGetInnermostActiveState(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar);

/* Helper returning the innermost active state of each active region: writes at most max
   of them to states and returns their number. GEAR_SHIFTING_MAX_ACTIVE_STATES is enough. */
#define GEAR_SHIFTING_MAX_ACTIVE_STATES 1U
uint8_t gear_shiftingGetInnermostActiveStates(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar, GEAR_SHIFTING_STATES_T * const states, uint8_t max);


#endif // GEAR_SHIFTING_H
