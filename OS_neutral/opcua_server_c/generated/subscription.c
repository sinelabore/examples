/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually  */
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */


#include "subscription_ext.h"
#include "subscription.h"
#include "subscription_trace.h"
#include "channels.h"
#include "connection.h"
#include "monitoring.h"
#include "sessions.h"


/* user defined functions */
void startCounting(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar)
 {
		instanceVar->sequence = 1U;
	instanceVar->messageSent = false;
	instanceVar->more = false;
	instanceVar->turn = 0U;
	instanceVar->served = 0U;
	instanceVar->lifetimeLeft = instanceVar->lifetime;
	instanceVar->keepAliveLeft = instanceVar->keepAlive;
	beginCycle(instanceVar);
}


void beginCycle(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar)
 {
		instanceVar->due = clockMs() + instanceVar->interval;
	instanceVar->wait = instanceVar->interval;
}


bool hasNews(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar)
 {
		return instanceVar->enabled && hasNotification(instanceVar->inst_id);
}


void startCycle(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar)
{
	SESSION_INSTANCEDATA_T *s = findSession(instanceVar->owner);

	subscriptionTraceActivity(instanceVar->inst_id, 0U);
	instanceVar->due += instanceVar->interval; /* not from now on: a late cycle must not delay the next ones */
	if (isOver(instanceVar->due)) {
		instanceVar->due = clockMs() + instanceVar->interval;
	}
	instanceVar->wait = instanceVar->due - clockMs();
	cleanQueue(&s->requests, s->channel);
	instanceVar->requested = s->requests.count > 0U;
	if (instanceVar->requested) {
		subscriptionTraceActivity(instanceVar->inst_id, 1U);
		instanceVar->lifetimeLeft = instanceVar->lifetime;
	} else {
		subscriptionTraceActivity(instanceVar->inst_id, 2U);
		instanceVar->lifetimeLeft--;
	}
	subscriptionTraceActivity(instanceVar->inst_id, 3U);
}


void sampleItems(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar)
{
	ITEM_T *item = NULL;
	bool changed = false;

	subscriptionTraceActivity(instanceVar->inst_id, 4U);
	for (;;) {
		item = nextDue(instanceVar->inst_id);
		if (item == NULL) {
			break;
		}
		subscriptionTraceActivity(instanceVar->inst_id, 6U);
		changed = takeSample(item);
		if (changed) {
			subscriptionTraceActivity(instanceVar->inst_id, 7U);
			queueSample(item);
		} else {
			subscriptionTraceActivity(instanceVar->inst_id, 8U);
		}
	}
	subscriptionTraceActivity(instanceVar->inst_id, 5U);
	subscriptionTraceActivity(instanceVar->inst_id, 9U);
}


void putMessageHead(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar, BUFFER_T * b, uint32_t elements)
 {
		putU32(b, instanceVar->id);
	putU32(b, 0U); /* no messages are kept to be sent again */
	putU8(b, instanceVar->more ? 1U : 0U);
	putU32(b, instanceVar->sequence);
	putNow(b);
	putU32(b, elements);
}


void sendValues(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar)
{
	PUBLISH_T p;
	OPCUA_INSTANCEDATA_T *c = NULL;
	ITEM_T *item = NULL;
	uint32_t moreAt = 0U;
	uint32_t start = 0U;
	uint32_t countAt = 0U;
	uint32_t count = 0U;
	uint32_t limit = 0U;
	bool written = false;

	subscriptionTraceActivity(instanceVar->inst_id, 10U);
	c = beginPublish(&findSession(instanceVar->owner)->requests, &p);
	putMessageHead(instanceVar, &c->reply, 1U);
	moreAt = c->reply.count - MORE_BACK;
	start = beginStructure(&c->reply, DATA_CHANGE_NOTIFICATION);
	countAt = c->reply.count;
	putU32(&c->reply, 0U);
	limit = c->sendSize - 4U * p.ackCount - 12U; /* room for the end */
	for (;;) {
		if (instanceVar->most != 0U && count == instanceVar->most) {
			subscriptionTraceActivity(instanceVar->inst_id, 11U);
			break;
		}
		subscriptionTraceActivity(instanceVar->inst_id, 12U);
		item = nextNotification(instanceVar->inst_id, &instanceVar->turn);
		if (item == NULL) {
			subscriptionTraceActivity(instanceVar->inst_id, 13U);
			break;
		}
		subscriptionTraceActivity(instanceVar->inst_id, 14U);
		written = putNotification(&c->reply, item, limit);
		if (written) {
			subscriptionTraceActivity(instanceVar->inst_id, 15U);
			count++;
		} else {
			subscriptionTraceActivity(instanceVar->inst_id, 16U);
			break;
		}
	}
	instanceVar->more = hasNotification(instanceVar->inst_id);
	c->reply.bytes[moreAt] = instanceVar->more ? 1U : 0U;
	setU32(&c->reply, countAt, count);
	putNullString(&c->reply); /* no diagnostics */
	endStructure(&c->reply, start);
	endPublish(c, &p);
	instanceVar->lifetimeLeft = instanceVar->lifetime; /* there was a request */
	instanceVar->messageSent = true;
	instanceVar->sequence = instanceVar->sequence == 0xFFFFFFFFU ? 1U : instanceVar->sequence + 1U; /* never 0 */
	subscriptionTraceActivity(instanceVar->inst_id, 17U);
}


void sendKeepAlive(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar)
 {
		PUBLISH_T p;
	OPCUA_INSTANCEDATA_T *c;
	instanceVar->more = false;
	c = beginPublish(&findSession(instanceVar->owner)->requests, &p);
	putMessageHead(instanceVar, &c->reply, 0U); /* the number of the next message, not yet used */
	endPublish(c, &p);
	instanceVar->lifetimeLeft = instanceVar->lifetime; /* there was a request */
	instanceVar->messageSent = true;
	instanceVar->keepAliveLeft = instanceVar->keepAlive;
}


void sendFarewell(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar)
 {
		PUBLISH_T p;
	OPCUA_INSTANCEDATA_T *c;
	uint32_t start;
	instanceVar->more = false;
	c = beginPublish(&findSession(instanceVar->owner)->requests, &p);
	putMessageHead(instanceVar, &c->reply, 1U);
	start = beginStructure(&c->reply, STATUS_CHANGE_NOTIFICATION);
	putU32(&c->reply, BadTimeout);
	putU8(&c->reply, 0U); /* no diagnostics */
	endStructure(&c->reply, start);
	endPublish(c, &p);
}


/* end user defined functions */


void  subscription(SUBSCRIPTION_INSTANCEDATA_T *instanceVar, SUBSCRIPTION_EVENT_T  msg){

	SUBSCRIPTION_EV_CONSUMED_FLAG_T  evConsumed = 0U;


	
	/*execute entry code of default state once to init machine */
	if(instanceVar->closedEntry==1U) {

		subscriptionTraceEvent(instanceVar->inst_id, 18U);

		
		instanceVar->closedEntry=0U;
	}



	switch (instanceVar->stateVar) {

		case Closed:
			if(msg==(SUBSCRIPTION_EVENT_T)evStart){
				/* Transition from Closed to Running */
				evConsumed=1U;

				/* Action code for transition  */
				startCounting(instanceVar);
				/* publishingTimer: set(wait ms) */
				{
					const TS_TICKS_T smTicks = tsMs(instanceVar->wait);
					if(!tsSetTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, smTicks)){ /* does not run: the time it keeps */
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = smTicks;
					}
				}


				instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
				(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */
				instanceVar->stateVar = Running; /* Default in entry chain  */
				instanceVar->stateVarRunning = Normal; /* Default in entry chain  */

				subscriptionTraceEvent(instanceVar->inst_id, 0U);
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case Closed  */

		case Expired:
			if(msg==(SUBSCRIPTION_EVENT_T)evPublish){
				/* Transition from Expired to Closed */
				evConsumed=1U;

				/* Action code for transition  */
				sendFarewell(instanceVar);



				/* adjust state variables  */
				instanceVar->stateVar = Closed;
				subscriptionTraceEvent(instanceVar->inst_id, 1U);
			}else if(msg==(SUBSCRIPTION_EVENT_T)evStop){
				/* Transition from Expired to Closed */
				evConsumed=1U;


				/* adjust state variables  */
				instanceVar->stateVar = Closed;
				subscriptionTraceEvent(instanceVar->inst_id, 2U);
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case Expired  */

		case Running:

			switch (instanceVar->stateVarRunning) {

				case Normal:
					if((msg==(SUBSCRIPTION_EVENT_T)SUBSCRIPTION_NO_MSG)&&(instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER]==TS_EXPIRED)){
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE; /* publishingTimer: timeout taken */
						evConsumed=16U;
						/* OnExit code of state Normal */
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

						/* Action code for transition  */
						startCycle(instanceVar);
						/* publishingTimer: set(wait ms) */
						{
							const TS_TICKS_T smTicks = tsMs(instanceVar->wait);
							if(!tsSetTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, smTicks)){ /* does not run: the time it keeps */
								instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = smTicks;
							}
						}


						if(!instanceVar->requested && (!instanceVar->messageSent || hasNews(instanceVar))){
							/* Transition from Normal to Late */
							/* OnEntry code of state Late */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = Late;
							subscriptionTraceEvent(instanceVar->inst_id, 6U);
						}else if(instanceVar->requested && !instanceVar->messageSent && !hasNews(instanceVar)){
							/* Transition from Normal to Normal */
							/* Action code for transition  */
							sendKeepAlive(instanceVar);


							/* OnEntry code of state Normal */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = Normal;
							subscriptionTraceEvent(instanceVar->inst_id, 5U);
						}else if(instanceVar->requested && hasNews(instanceVar)){
							/* Transition from Normal to Normal */
							/* Action code for transition  */
							sendValues(instanceVar);


							/* OnEntry code of state Normal */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = Normal;
							subscriptionTraceEvent(instanceVar->inst_id, 4U);
						}else{
							/* Transition from Normal to KeepAlive */
							/* Action code for transition  */
							instanceVar->keepAliveLeft = instanceVar->keepAlive - 1U;


							/* OnEntry code of state KeepAlive */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = KeepAlive;
							subscriptionTraceEvent(instanceVar->inst_id, 7U);
						} /*end of event selection */
					}else if(msg==(SUBSCRIPTION_EVENT_T)evModify){
						/* Transition from Normal to Normal */
						evConsumed=1U;
						/* OnExit code of state Normal */
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

						/* Action code for transition  */
						beginCycle(instanceVar);
						/* publishingTimer: set(wait ms) */
						{
							const TS_TICKS_T smTicks = tsMs(instanceVar->wait);
							if(!tsSetTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, smTicks)){ /* does not run: the time it keeps */
								instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = smTicks;
							}
						}


						/* OnEntry code of state Normal */
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

						/* adjust state variables  */
						instanceVar->stateVarRunning = Normal;
						subscriptionTraceEvent(instanceVar->inst_id, 3U);
					}else if(msg==(SUBSCRIPTION_EVENT_T)evPublish){
						if(instanceVar->more && hasNews(instanceVar)){
							/* Transition from Normal to Normal */
							evConsumed=1U;
							/* OnExit code of state Normal */
							instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

							/* Action code for transition  */
							sendValues(instanceVar);


							/* OnEntry code of state Normal */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = Normal;
							subscriptionTraceEvent(instanceVar->inst_id, 15U);
						}else{
							/* Intentionally left blank */
						} /*end of event selection */
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case Normal  */

				case Late:
					if((msg==(SUBSCRIPTION_EVENT_T)SUBSCRIPTION_NO_MSG)&&(instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER]==TS_EXPIRED)){
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE; /* publishingTimer: timeout taken */
						evConsumed=16U;
						/* OnExit code of state Late */
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

						/* Action code for transition  */
						startCycle(instanceVar);
						/* publishingTimer: set(wait ms) */
						{
							const TS_TICKS_T smTicks = tsMs(instanceVar->wait);
							if(!tsSetTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, smTicks)){ /* does not run: the time it keeps */
								instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = smTicks;
							}
						}


						if(instanceVar->lifetimeLeft == 0U){
							/* Transition from Late to Expired */
							/* OnExit code of state Running */
							removeItems(instanceVar->inst_id);


							/* adjust state variables  */
							instanceVar->stateVar = Expired;
							instanceVar->stateVarRunning = Normal;
							subscriptionTraceEvent(instanceVar->inst_id, 8U);
						}else{
							/* Transition from Late to Late */
							/* OnEntry code of state Late */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = Late;
							subscriptionTraceEvent(instanceVar->inst_id, 9U);
						} /*end of event selection */
					}else if(msg==(SUBSCRIPTION_EVENT_T)evModify){
						/* Transition from Late to Late */
						evConsumed=1U;
						/* OnExit code of state Late */
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

						/* Action code for transition  */
						beginCycle(instanceVar);
						/* publishingTimer: set(wait ms) */
						{
							const TS_TICKS_T smTicks = tsMs(instanceVar->wait);
							if(!tsSetTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, smTicks)){ /* does not run: the time it keeps */
								instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = smTicks;
							}
						}


						/* OnEntry code of state Late */
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

						/* adjust state variables  */
						instanceVar->stateVarRunning = Late;
						subscriptionTraceEvent(instanceVar->inst_id, 3U);
					}else if(msg==(SUBSCRIPTION_EVENT_T)evPublish){
						if(!hasNews(instanceVar)){
							/* Transition from Late to KeepAlive */
							evConsumed=1U;
							/* OnExit code of state Late */
							instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

							/* Action code for transition  */
							sendKeepAlive(instanceVar);


							/* OnEntry code of state KeepAlive */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = KeepAlive;
							subscriptionTraceEvent(instanceVar->inst_id, 17U);
						}else if(hasNews(instanceVar)){
							/* Transition from Late to Normal */
							evConsumed=1U;
							/* OnExit code of state Late */
							instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

							/* Action code for transition  */
							sendValues(instanceVar);


							/* OnEntry code of state Normal */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = Normal;
							subscriptionTraceEvent(instanceVar->inst_id, 16U);
						}else{
							/* Intentionally left blank */
						} /*end of event selection */
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case Late  */

				case KeepAlive:
					if((msg==(SUBSCRIPTION_EVENT_T)SUBSCRIPTION_NO_MSG)&&(instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER]==TS_EXPIRED)){
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE; /* publishingTimer: timeout taken */
						evConsumed=16U;
						/* OnExit code of state KeepAlive */
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

						/* Action code for transition  */
						startCycle(instanceVar);
						/* publishingTimer: set(wait ms) */
						{
							const TS_TICKS_T smTicks = tsMs(instanceVar->wait);
							if(!tsSetTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, smTicks)){ /* does not run: the time it keeps */
								instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = smTicks;
							}
						}


						if(instanceVar->lifetimeLeft == 0U){
							/* Transition from KeepAlive to Expired */
							/* OnExit code of state Running */
							removeItems(instanceVar->inst_id);


							/* adjust state variables  */
							instanceVar->stateVar = Expired;
							instanceVar->stateVarRunning = Normal;
							subscriptionTraceEvent(instanceVar->inst_id, 10U);
						}else if(instanceVar->lifetimeLeft > 0U && !hasNews(instanceVar) && instanceVar->keepAliveLeft > 1U){
							/* Transition from KeepAlive to KeepAlive */
							/* Action code for transition  */
							instanceVar->keepAliveLeft--;


							/* OnEntry code of state KeepAlive */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = KeepAlive;
							subscriptionTraceEvent(instanceVar->inst_id, 12U);
						}else if(instanceVar->lifetimeLeft > 0U && instanceVar->requested && !hasNews(instanceVar) && instanceVar->keepAliveLeft <= 1U){
							/* Transition from KeepAlive to KeepAlive */
							/* Action code for transition  */
							sendKeepAlive(instanceVar);


							/* OnEntry code of state KeepAlive */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = KeepAlive;
							subscriptionTraceEvent(instanceVar->inst_id, 13U);
						}else if(instanceVar->lifetimeLeft > 0U && instanceVar->requested && hasNews(instanceVar)){
							/* Transition from KeepAlive to Normal */
							/* Action code for transition  */
							sendValues(instanceVar);


							/* OnEntry code of state Normal */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = Normal;
							subscriptionTraceEvent(instanceVar->inst_id, 11U);
						}else{
							/* Transition from KeepAlive to Late */
							/* OnEntry code of state Late */
							instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

							/* adjust state variables  */
							instanceVar->stateVarRunning = Late;
							subscriptionTraceEvent(instanceVar->inst_id, 14U);
						} /*end of event selection */
					}else if(msg==(SUBSCRIPTION_EVENT_T)evModify){
						/* Transition from KeepAlive to KeepAlive */
						evConsumed=1U;
						/* OnExit code of state KeepAlive */
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

						/* Action code for transition  */
						beginCycle(instanceVar);
						/* publishingTimer: set(wait ms) */
						{
							const TS_TICKS_T smTicks = tsMs(instanceVar->wait);
							if(!tsSetTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, smTicks)){ /* does not run: the time it keeps */
								instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = smTicks;
							}
						}


						/* OnEntry code of state KeepAlive */
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER, instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER], TS_ONCE); /* publishingTimer: after() */

						/* adjust state variables  */
						instanceVar->stateVarRunning = KeepAlive;
						subscriptionTraceEvent(instanceVar->inst_id, 3U);
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case KeepAlive  */

				default:
					/* Intentionally left blank */
				break;
			} /* end switch Running */

			/* Check if event was already processed  */
			if(evConsumed==0U){

				if(msg==(SUBSCRIPTION_EVENT_T)evStop){
					/* Transition from Running to Closed */
					evConsumed=1U;
					
					if(instanceVar->stateVarRunning==Normal){
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;


					}else if(instanceVar->stateVarRunning==Late){
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;


					}else if(instanceVar->stateVarRunning==KeepAlive){
						instanceVar->timerTime[SUBSCRIPTION_TM_PUBLISHINGTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER); /* publishingTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, SUBSCRIPTION_TM_PUBLISHINGTIMER);
						instanceVar->timer[SUBSCRIPTION_TM_PUBLISHINGTIMER] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					removeItems(instanceVar->inst_id);


					/* adjust state variables  */
					instanceVar->stateVar = Closed;
					instanceVar->stateVarRunning = Normal;
					subscriptionTraceEvent(instanceVar->inst_id, 2U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}
		break; /* end of case Running  */

		default:
			/* Intentionally left blank */
		break;
	} /* end switch stateVar_root */
}

/* Initialize state machine */
void subscriptionInitMachine(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar, SUBSCRIPTION_INST_ID_T instId) {
	instanceVar->closedEntry = 1U;
	instanceVar->stateVar = Closed;
	instanceVar->stateVarRunning = Normal;

	instanceVar->inst_id = instId;
	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		for(timerId=0U; timerId<(uint16_t)SUBSCRIPTION_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
		for(timerId=0U; timerId<(uint16_t)SUBSCRIPTION_TM_NAMED_COUNT; timerId++){
			instanceVar->timerTime[timerId] = 0U;
		}
	}
	/* There are user defined instance variables. Intialization must be done by user code separately. */

}

/* Implementation of the reset machine function */
void subscriptionResetMachine(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
	instanceVar->closedEntry = 1U;
	instanceVar->stateVar = Closed;
	instanceVar->stateVarRunning = Normal;

	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		tsStopAll(instanceVar->timerService, instanceVar);
		for(timerId=0U; timerId<(uint16_t)SUBSCRIPTION_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
		for(timerId=0U; timerId<(uint16_t)SUBSCRIPTION_TM_NAMED_COUNT; timerId++){
			instanceVar->timerTime[timerId] = 0U;
		}
	}
}

/* Hand a timeout from the timer service to the machine. Ignored unless the timer runs,
   so a timeout of a timer the machine has stopped in the meantime has no effect. */
void subscriptionSetTimeout(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar, uint16_t id) {
	if((id < (uint16_t)SUBSCRIPTION_TM_COUNT) && (instanceVar->timer[id] == TS_RUNNING)){
		instanceVar->timer[id] = TS_EXPIRED;
	}
}

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t subscriptionTimeoutPending(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
	uint16_t timerId;
	for(timerId=0U; timerId<(uint16_t)SUBSCRIPTION_TM_COUNT; timerId++){
		if(instanceVar->timer[timerId] == TS_EXPIRED){
			return 1U;
		}
	}
	return 0U;
}
/* Helper(s) to reset history */
void subscriptionResetHistoryRunning(SUBSCRIPTION_INSTANCEDATA_T * const instanceVar){
	instanceVar->stateVarRunning=Normal;
}

/* Helper(s) to find out if the machine is in a certain state */

uint8_t subscriptionIsInClosed(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Closed) ? (1U) : (0U));
}

uint8_t subscriptionIsInExpired(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Expired) ? (1U) : (0U));
}

uint8_t subscriptionIsInKeepAlive(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarRunning == KeepAlive) && (instanceVar->stateVar == Running)) ? (1U) : (0U));
}

uint8_t subscriptionIsInLate(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarRunning == Late) && (instanceVar->stateVar == Running)) ? (1U) : (0U));
}

uint8_t subscriptionIsInNormal(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarRunning == Normal) && (instanceVar->stateVar == Running)) ? (1U) : (0U));
}

uint8_t subscriptionIsInRunning(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Running) ? (1U) : (0U));
}


/* Helper to get id of innermost active state */
SUBSCRIPTION_STATES_T subscriptionGetInnermostActiveState(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar) {
    	SUBSCRIPTION_STATES_T innermost;

	if(subscriptionIsInNormal(instanceVar) == 1U) {
    		innermost = Normal;
	} else if(subscriptionIsInLate(instanceVar) == 1U) {
    		innermost = Late;
	} else if(subscriptionIsInKeepAlive(instanceVar) == 1U) {
    		innermost = KeepAlive;
	} else if(subscriptionIsInExpired(instanceVar) == 1U) {
    		innermost = Expired;
	} else if(subscriptionIsInClosed(instanceVar) == 1U) {
    		innermost = Closed;
	} else {
    		innermost = __SUBSCRIPTION_LAST_STATE__;
	}
	return innermost;
}

/* Helper to get the innermost active state of each active region */
uint8_t subscriptionGetInnermostActiveStates(const SUBSCRIPTION_INSTANCEDATA_T * const instanceVar, SUBSCRIPTION_STATES_T * const states, uint8_t max) {
	uint8_t n = 0U;
	if((n < max) && (subscriptionIsInClosed(instanceVar) == 1U)) {
		states[n] = Closed;
		n++;
	}
	if((n < max) && (subscriptionIsInExpired(instanceVar) == 1U)) {
		states[n] = Expired;
		n++;
	}
	if((n < max) && (subscriptionIsInKeepAlive(instanceVar) == 1U)) {
		states[n] = KeepAlive;
		n++;
	}
	if((n < max) && (subscriptionIsInLate(instanceVar) == 1U)) {
		states[n] = Late;
		n++;
	}
	if((n < max) && (subscriptionIsInNormal(instanceVar) == 1U)) {
		states[n] = Normal;
		n++;
	}
	return n;
}


