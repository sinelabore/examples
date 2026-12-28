/* (C) Your company *//* Command line options: -p ssc -l cx -o gear_shifting gear_shifting.xml   */
/* This file is generated from gear_shifting.xml - do not edit manually  */
/* Generated on: Fri Dec 11 19:13:20 CET 2026 / 8.6 */


/* Include default headers (no header definition in UML state-chart provided) */
/* Define a header comment in your statediagram.model to define own includes here. */
#include "gear_shifting_ext.h"
#include "gear_shifting.h"


/* Refers to external var (no header definition in UML state-chart provided) */
/* Define a header comment in your statediagram.model to define own definitions here. */





GEAR_SHIFTING_EV_CONSUMED_FLAG_T gear_shifting(GEAR_SHIFTING_INSTANCEDATA_T *instanceVar, GEAR_SHIFTING_INPUT_T *userData){

	GEAR_SHIFTING_EV_CONSUMED_FLAG_T  evConsumed = 0U;


	

	switch (instanceVar->stateVar) {

		case FIRST:
			if(userData->speed > FIRST2SECOND){
				/* Transition from FIRST to SECOND */
				evConsumed=16U;

				/* OnEntry code of state SECOND */
				instanceVar->timer[GEAR_SHIFTING_TM_SECOND_0] = TS_RUNNING;
				(void)tsStart(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_SECOND_0, tsMs(GEAR_CH_DELAY), TS_ONCE); /* after(GEAR_CH_DELAY ms) */

				/* adjust state variables  */
				instanceVar->stateVar = SECOND;
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case FIRST  */

		case SECOND:
			if((userData->msg==(GEAR_SHIFTING_EVENT_T)GEAR_SHIFTING_NO_MSG)&&(instanceVar->timer[GEAR_SHIFTING_TM_SECOND_0]==TS_EXPIRED)){
				instanceVar->timer[GEAR_SHIFTING_TM_SECOND_0] = TS_IDLE; /* after(GEAR_CH_DELAY ms) taken */
				if(userData->speed < SECOND2FIRST){
					/* Transition from SECOND to FIRST */
					evConsumed=16U;
					/* OnExit code of state SECOND */
					tsStop(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_SECOND_0);
					instanceVar->timer[GEAR_SHIFTING_TM_SECOND_0] = TS_IDLE;


					/* adjust state variables  */
					instanceVar->stateVar = FIRST;
				}else{
					/* Transition from SECOND to SECOND */
					evConsumed=16U;
					/* OnExit code of state SECOND */
					tsStop(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_SECOND_0);
					instanceVar->timer[GEAR_SHIFTING_TM_SECOND_0] = TS_IDLE;

					/* OnEntry code of state SECOND */
					instanceVar->timer[GEAR_SHIFTING_TM_SECOND_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_SECOND_0, tsMs(GEAR_CH_DELAY), TS_ONCE); /* after(GEAR_CH_DELAY ms) */

					/* adjust state variables  */
					instanceVar->stateVar = SECOND;
				} /*end of event selection */
			}else if(userData->speed > SECOND2THIRD){
				/* Transition from SECOND to THIRD */
				evConsumed=16U;
				/* OnExit code of state SECOND */
				tsStop(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_SECOND_0);
				instanceVar->timer[GEAR_SHIFTING_TM_SECOND_0] = TS_IDLE;

				/* OnEntry code of state THIRD */
				instanceVar->timer[GEAR_SHIFTING_TM_THIRD_0] = TS_RUNNING;
				(void)tsStart(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_THIRD_0, tsMs(GEAR_CH_DELAY), TS_ONCE); /* after(GEAR_CH_DELAY ms) */

				/* adjust state variables  */
				instanceVar->stateVar = THIRD;
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case SECOND  */

		case THIRD:
			if((userData->msg==(GEAR_SHIFTING_EVENT_T)GEAR_SHIFTING_NO_MSG)&&(instanceVar->timer[GEAR_SHIFTING_TM_THIRD_0]==TS_EXPIRED)){
				instanceVar->timer[GEAR_SHIFTING_TM_THIRD_0] = TS_IDLE; /* after(GEAR_CH_DELAY ms) taken */
				if(userData->speed < THIRD2SECOND){
					/* Transition from THIRD to SECOND */
					evConsumed=16U;
					/* OnExit code of state THIRD */
					tsStop(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_THIRD_0);
					instanceVar->timer[GEAR_SHIFTING_TM_THIRD_0] = TS_IDLE;

					/* OnEntry code of state SECOND */
					instanceVar->timer[GEAR_SHIFTING_TM_SECOND_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_SECOND_0, tsMs(GEAR_CH_DELAY), TS_ONCE); /* after(GEAR_CH_DELAY ms) */

					/* adjust state variables  */
					instanceVar->stateVar = SECOND;
				}else{
					/* Transition from THIRD to THIRD */
					evConsumed=16U;
					/* OnExit code of state THIRD */
					tsStop(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_THIRD_0);
					instanceVar->timer[GEAR_SHIFTING_TM_THIRD_0] = TS_IDLE;

					/* OnEntry code of state THIRD */
					instanceVar->timer[GEAR_SHIFTING_TM_THIRD_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_THIRD_0, tsMs(GEAR_CH_DELAY), TS_ONCE); /* after(GEAR_CH_DELAY ms) */

					/* adjust state variables  */
					instanceVar->stateVar = THIRD;
				} /*end of event selection */
			}else if(userData->speed > THIRD2FORTH){
				/* Transition from THIRD to FORTH */
				evConsumed=16U;
				/* OnExit code of state THIRD */
				tsStop(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_THIRD_0);
				instanceVar->timer[GEAR_SHIFTING_TM_THIRD_0] = TS_IDLE;

				/* OnEntry code of state FORTH */
				instanceVar->timer[GEAR_SHIFTING_TM_FORTH_0] = TS_RUNNING;
				(void)tsStart(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_FORTH_0, tsMs(GEAR_CH_DELAY), TS_ONCE); /* after(GEAR_CH_DELAY ms) */

				/* adjust state variables  */
				instanceVar->stateVar = FORTH;
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case THIRD  */

		case FORTH:
			if((userData->msg==(GEAR_SHIFTING_EVENT_T)GEAR_SHIFTING_NO_MSG)&&(instanceVar->timer[GEAR_SHIFTING_TM_FORTH_0]==TS_EXPIRED)){
				instanceVar->timer[GEAR_SHIFTING_TM_FORTH_0] = TS_IDLE; /* after(GEAR_CH_DELAY ms) taken */
				if(userData->speed < FORTH2THIRD){
					/* Transition from FORTH to THIRD */
					evConsumed=16U;
					/* OnExit code of state FORTH */
					tsStop(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_FORTH_0);
					instanceVar->timer[GEAR_SHIFTING_TM_FORTH_0] = TS_IDLE;

					/* OnEntry code of state THIRD */
					instanceVar->timer[GEAR_SHIFTING_TM_THIRD_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_THIRD_0, tsMs(GEAR_CH_DELAY), TS_ONCE); /* after(GEAR_CH_DELAY ms) */

					/* adjust state variables  */
					instanceVar->stateVar = THIRD;
				}else{
					/* Transition from FORTH to FORTH */
					evConsumed=16U;
					/* OnExit code of state FORTH */
					tsStop(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_FORTH_0);
					instanceVar->timer[GEAR_SHIFTING_TM_FORTH_0] = TS_IDLE;

					/* OnEntry code of state FORTH */
					instanceVar->timer[GEAR_SHIFTING_TM_FORTH_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, GEAR_SHIFTING_TM_FORTH_0, tsMs(GEAR_CH_DELAY), TS_ONCE); /* after(GEAR_CH_DELAY ms) */

					/* adjust state variables  */
					instanceVar->stateVar = FORTH;
				} /*end of event selection */
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case FORTH  */

		default:
			/* Intentionally left blank */
		break;
	} /* end switch stateVar_root */

	/* Return flag if an event was processed */
	return evConsumed;
}

/* Initialize state machine */
void gear_shiftingInitMachine(GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar, GEAR_SHIFTING_INST_ID_T instId) {
	instanceVar->firstEntry = 1U;
	instanceVar->stateVar = FIRST;
	
	instanceVar->inst_id = instId;
	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		for(timerId=0U; timerId<(uint16_t)GEAR_SHIFTING_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
	}

}

/* Implementation of the reset machine function */
void gear_shiftingResetMachine(GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar) {
	instanceVar->firstEntry = 1U;
	instanceVar->stateVar = FIRST;
	
	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		tsStopAll(instanceVar->timerService, instanceVar);
		for(timerId=0U; timerId<(uint16_t)GEAR_SHIFTING_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
	}
}

/* Hand a timeout from the timer service to the machine. Ignored unless the timer runs,
   so a timeout of a timer the machine has stopped in the meantime has no effect. */
void gear_shiftingSetTimeout(GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar, uint16_t id) {
	if((id < (uint16_t)GEAR_SHIFTING_TM_COUNT) && (instanceVar->timer[id] == TS_RUNNING)){
		instanceVar->timer[id] = TS_EXPIRED;
	}
}

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t gear_shiftingTimeoutPending(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar) {
	uint16_t timerId;
	for(timerId=0U; timerId<(uint16_t)GEAR_SHIFTING_TM_COUNT; timerId++){
		if(instanceVar->timer[timerId] == TS_EXPIRED){
			return 1U;
		}
	}
	return 0U;
}

/* Helper(s) to find out if the machine is in a certain state */

uint8_t gear_shiftingIsInFIRST(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == FIRST) ? (1U) : (0U));
}

uint8_t gear_shiftingIsInFORTH(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == FORTH) ? (1U) : (0U));
}

uint8_t gear_shiftingIsInSECOND(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == SECOND) ? (1U) : (0U));
}

uint8_t gear_shiftingIsInTHIRD(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == THIRD) ? (1U) : (0U));
}


/* Helper to get id of innermost active state */
GEAR_SHIFTING_STATES_T gear_shiftingGetInnermostActiveState(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar) {
    	GEAR_SHIFTING_STATES_T innermost;

	if(gear_shiftingIsInTHIRD(instanceVar) == 1U) {
    		innermost = THIRD;
	} else if(gear_shiftingIsInSECOND(instanceVar) == 1U) {
    		innermost = SECOND;
	} else if(gear_shiftingIsInFORTH(instanceVar) == 1U) {
    		innermost = FORTH;
	} else if(gear_shiftingIsInFIRST(instanceVar) == 1U) {
    		innermost = FIRST;
	} else {
    		innermost = __GEAR_SHIFTING_LAST_STATE__;
	}
	return innermost;
}

/* Helper to get the innermost active state of each active region */
uint8_t gear_shiftingGetInnermostActiveStates(const GEAR_SHIFTING_INSTANCEDATA_T * const instanceVar, GEAR_SHIFTING_STATES_T * const states, uint8_t max) {
	uint8_t n = 0U;
	if((n < max) && (gear_shiftingIsInFIRST(instanceVar) == 1U)) {
		states[n] = FIRST;
		n++;
	}
	if((n < max) && (gear_shiftingIsInFORTH(instanceVar) == 1U)) {
		states[n] = FORTH;
		n++;
	}
	if((n < max) && (gear_shiftingIsInSECOND(instanceVar) == 1U)) {
		states[n] = SECOND;
		n++;
	}
	if((n < max) && (gear_shiftingIsInTHIRD(instanceVar) == 1U)) {
		states[n] = THIRD;
		n++;
	}
	return n;
}


