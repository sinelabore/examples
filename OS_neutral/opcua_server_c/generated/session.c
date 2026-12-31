/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually  */
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */


#include "session_ext.h"
#include "session.h"
#include "session_trace.h"
#include "subscriptions.h"
#include "userhandling.h"


/* user defined functions */
void endSession(SESSION_INSTANCEDATA_T * const instanceVar)
 {
		logEnd(instanceVar);
	instanceVar->user = NOBODY;
	stopSubscriptions(instanceVar->token);
	emptyQueue(&instanceVar->requests, BadSessionClosed);
}


void servePublish(SESSION_INSTANCEDATA_T * const instanceVar)
{
	SUBSCRIPTION_INSTANCEDATA_T *next = NULL;

	sessionTraceActivity(instanceVar->inst_id, 0U);
	cleanQueue(&instanceVar->requests, instanceVar->channel);
	for (;;) {
		if (instanceVar->requests.count > 0U) {
			sessionTraceActivity(instanceVar->inst_id, 1U);
			next = nextToServe(instanceVar->token);
			if (next != NULL) {
				sessionTraceActivity(instanceVar->inst_id, 3U);
				dispatchSubscription(next, evPublish);
			} else {
				sessionTraceActivity(instanceVar->inst_id, 4U);
				if (!hasSubscription(instanceVar->token)) {
					sessionTraceActivity(instanceVar->inst_id, 5U);
					emptyQueue(&instanceVar->requests, BadNoSubscription);
					break;
				}
				sessionTraceActivity(instanceVar->inst_id, 6U);
				break;
			}
		} else {
			sessionTraceActivity(instanceVar->inst_id, 2U);
			break;
		}
	}
	sessionTraceActivity(instanceVar->inst_id, 7U);
}


/* end user defined functions */


void  session(SESSION_INSTANCEDATA_T *instanceVar, SESSION_EVENT_T  msg){
	
	/*execute entry code of default state once to init machine */
	if(instanceVar->freeEntry==1U) {

		sessionTraceEvent(instanceVar->inst_id, 8U);

		endSession(instanceVar);
		

		instanceVar->freeEntry=0U;
	}



	switch (instanceVar->stateVar) {

		case Free:
			if(msg==(SESSION_EVENT_T)evCreate){
				/* Transition from Free to Created */

				/* Action code for transition  */
				instanceVar->paused.number = 0U;


				/* OnEntry code of state Created */
				instanceVar->timer[SESSION_TM_CREATED_0] = TS_RUNNING;
				(void)tsStart(instanceVar->timerService, instanceVar, SESSION_TM_CREATED_0, tsMs(instanceVar->timeout), TS_ONCE); /* after(timeout ms) */

				/* adjust state variables  */
				instanceVar->stateVar = Created;
				sessionTraceEvent(instanceVar->inst_id, 0U);
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case Free  */

		case Created:
			if((msg==(SESSION_EVENT_T)SESSION_NO_MSG)&&(instanceVar->timer[SESSION_TM_CREATED_0]==TS_EXPIRED)){
				instanceVar->timer[SESSION_TM_CREATED_0] = TS_IDLE; /* after(timeout ms) taken */
				/* Transition from Created to Free */
				/* OnExit code of state Created */
				tsStop(instanceVar->timerService, instanceVar, SESSION_TM_CREATED_0);
				instanceVar->timer[SESSION_TM_CREATED_0] = TS_IDLE;

				/* OnEntry code of state Free */
				endSession(instanceVar);

				/* adjust state variables  */
				instanceVar->stateVar = Free;
				sessionTraceEvent(instanceVar->inst_id, 2U);
			}else if(msg==(SESSION_EVENT_T)evActivate){
				if(instanceVar->asking == instanceVar->channel){
					/* Transition from Created to Active */
					/* OnExit code of state Created */
					tsStop(instanceVar->timerService, instanceVar, SESSION_TM_CREATED_0);
					instanceVar->timer[SESSION_TM_CREATED_0] = TS_IDLE;

					/* Action code for transition  */
					instanceVar->user = instanceVar->login;
					instanceVar->result = Good;


					/* OnEntry code of state Active */
					instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0, tsMs(instanceVar->timeout), TS_ONCE); /* after(timeout ms) */

					/* adjust state variables  */
					instanceVar->stateVar = Active;
					sessionTraceEvent(instanceVar->inst_id, 3U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}else if(msg==(SESSION_EVENT_T)evCloseSession){
				if(instanceVar->asking == instanceVar->channel){
					/* Transition from Created to Free */
					/* OnExit code of state Created */
					tsStop(instanceVar->timerService, instanceVar, SESSION_TM_CREATED_0);
					instanceVar->timer[SESSION_TM_CREATED_0] = TS_IDLE;

					/* Action code for transition  */
					instanceVar->result = Good;


					/* OnEntry code of state Free */
					endSession(instanceVar);

					/* adjust state variables  */
					instanceVar->stateVar = Free;
					sessionTraceEvent(instanceVar->inst_id, 5U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}else if(msg==(SESSION_EVENT_T)evDiscard){
				/* Transition from Created to Free */
				/* OnExit code of state Created */
				tsStop(instanceVar->timerService, instanceVar, SESSION_TM_CREATED_0);
				instanceVar->timer[SESSION_TM_CREATED_0] = TS_IDLE;

				/* OnEntry code of state Free */
				endSession(instanceVar);

				/* adjust state variables  */
				instanceVar->stateVar = Free;
				sessionTraceEvent(instanceVar->inst_id, 1U);
			}else if(msg==(SESSION_EVENT_T)evRequest){
				if(instanceVar->asking == instanceVar->channel){
					/* Transition from Created to Free */
					/* OnExit code of state Created */
					tsStop(instanceVar->timerService, instanceVar, SESSION_TM_CREATED_0);
					instanceVar->timer[SESSION_TM_CREATED_0] = TS_IDLE;

					/* Action code for transition  */
					instanceVar->result = BadSessionNotActivated;


					/* OnEntry code of state Free */
					endSession(instanceVar);

					/* adjust state variables  */
					instanceVar->stateVar = Free;
					sessionTraceEvent(instanceVar->inst_id, 4U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case Created  */

		case Active:
			if((msg==(SESSION_EVENT_T)SESSION_NO_MSG)&&(instanceVar->timer[SESSION_TM_ACTIVE_0]==TS_EXPIRED)){
				instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_IDLE; /* after(timeout ms) taken */
				/* Transition from Active to Free */
				/* OnExit code of state Active */
				tsStop(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0);
				instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_IDLE;

				/* OnEntry code of state Free */
				endSession(instanceVar);

				/* adjust state variables  */
				instanceVar->stateVar = Free;
				sessionTraceEvent(instanceVar->inst_id, 2U);
			}else if(msg==(SESSION_EVENT_T)evActivate){
				if(instanceVar->asking != instanceVar->channel && instanceVar->login != instanceVar->user){
					/* Transition from Active to Active */
					/* OnExit code of state Active */
					tsStop(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0);
					instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_IDLE;

					/* Action code for transition  */
					instanceVar->result = BadIdentityTokenRejected;


					/* OnEntry code of state Active */
					instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0, tsMs(instanceVar->timeout), TS_ONCE); /* after(timeout ms) */

					/* adjust state variables  */
					instanceVar->stateVar = Active;
					sessionTraceEvent(instanceVar->inst_id, 7U);
				}else if(instanceVar->asking == instanceVar->channel || instanceVar->login == instanceVar->user){
					/* Transition from Active to Active */
					/* OnExit code of state Active */
					tsStop(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0);
					instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_IDLE;

					/* Action code for transition  */
					instanceVar->channel = instanceVar->asking;
					instanceVar->user = instanceVar->login;
					instanceVar->result = Good;


					/* OnEntry code of state Active */
					instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0, tsMs(instanceVar->timeout), TS_ONCE); /* after(timeout ms) */

					/* adjust state variables  */
					instanceVar->stateVar = Active;
					sessionTraceEvent(instanceVar->inst_id, 6U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}else if(msg==(SESSION_EVENT_T)evCloseSession){
				if(instanceVar->asking == instanceVar->channel){
					/* Transition from Active to Free */
					/* OnExit code of state Active */
					tsStop(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0);
					instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_IDLE;

					/* Action code for transition  */
					instanceVar->result = Good;


					/* OnEntry code of state Free */
					endSession(instanceVar);

					/* adjust state variables  */
					instanceVar->stateVar = Free;
					sessionTraceEvent(instanceVar->inst_id, 5U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}else if(msg==(SESSION_EVENT_T)evRequest){
				if(instanceVar->asking == instanceVar->channel){
					/* Transition from Active to Active */
					/* OnExit code of state Active */
					tsStop(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0);
					instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_IDLE;

					/* Action code for transition  */
					instanceVar->result = Good;


					/* OnEntry code of state Active */
					instanceVar->timer[SESSION_TM_ACTIVE_0] = TS_RUNNING;
					(void)tsStart(instanceVar->timerService, instanceVar, SESSION_TM_ACTIVE_0, tsMs(instanceVar->timeout), TS_ONCE); /* after(timeout ms) */

					/* adjust state variables  */
					instanceVar->stateVar = Active;
					sessionTraceEvent(instanceVar->inst_id, 4U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case Active  */

		default:
			/* Intentionally left blank */
		break;
	} /* end switch stateVar_root */
}

/* Initialize state machine */
void sessionInitMachine(SESSION_INSTANCEDATA_T * const instanceVar, SESSION_INST_ID_T instId) {
	instanceVar->freeEntry = 1U;
	instanceVar->stateVar = Free;
	
	instanceVar->inst_id = instId;
	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		for(timerId=0U; timerId<(uint16_t)SESSION_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
	}
	/* There are user defined instance variables. Intialization must be done by user code separately. */

}

/* Implementation of the reset machine function */
void sessionResetMachine(SESSION_INSTANCEDATA_T * const instanceVar) {
	instanceVar->freeEntry = 1U;
	instanceVar->stateVar = Free;
	
	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		tsStopAll(instanceVar->timerService, instanceVar);
		for(timerId=0U; timerId<(uint16_t)SESSION_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
	}
}

/* Hand a timeout from the timer service to the machine. Ignored unless the timer runs,
   so a timeout of a timer the machine has stopped in the meantime has no effect. */
void sessionSetTimeout(SESSION_INSTANCEDATA_T * const instanceVar, uint16_t id) {
	if((id < (uint16_t)SESSION_TM_COUNT) && (instanceVar->timer[id] == TS_RUNNING)){
		instanceVar->timer[id] = TS_EXPIRED;
	}
}

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t sessionTimeoutPending(const SESSION_INSTANCEDATA_T * const instanceVar) {
	uint16_t timerId;
	for(timerId=0U; timerId<(uint16_t)SESSION_TM_COUNT; timerId++){
		if(instanceVar->timer[timerId] == TS_EXPIRED){
			return 1U;
		}
	}
	return 0U;
}

/* Helper(s) to find out if the machine is in a certain state */

uint8_t sessionIsInActive(const SESSION_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Active) ? (1U) : (0U));
}

uint8_t sessionIsInCreated(const SESSION_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Created) ? (1U) : (0U));
}

uint8_t sessionIsInFree(const SESSION_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Free) ? (1U) : (0U));
}


/* Helper to get id of innermost active state */
SESSION_STATES_T sessionGetInnermostActiveState(const SESSION_INSTANCEDATA_T * const instanceVar) {
    	SESSION_STATES_T innermost;

	if(sessionIsInFree(instanceVar) == 1U) {
    		innermost = Free;
	} else if(sessionIsInCreated(instanceVar) == 1U) {
    		innermost = Created;
	} else if(sessionIsInActive(instanceVar) == 1U) {
    		innermost = Active;
	} else {
    		innermost = __SESSION_LAST_STATE__;
	}
	return innermost;
}

/* Helper to get the innermost active state of each active region */
uint8_t sessionGetInnermostActiveStates(const SESSION_INSTANCEDATA_T * const instanceVar, SESSION_STATES_T * const states, uint8_t max) {
	uint8_t n = 0U;
	if((n < max) && (sessionIsInActive(instanceVar) == 1U)) {
		states[n] = Active;
		n++;
	}
	if((n < max) && (sessionIsInCreated(instanceVar) == 1U)) {
		states[n] = Created;
		n++;
	}
	if((n < max) && (sessionIsInFree(instanceVar) == 1U)) {
		states[n] = Free;
		n++;
	}
	return n;
}


