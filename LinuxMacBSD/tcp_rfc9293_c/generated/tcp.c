/* The TCP connection state machine of RFC 9293 - a SinelaboreRT example */

/* Command line options: -p ssc -l cx -o ../generated/tcp tcp.xml   */
/* This file is generated from tcp.xml - do not edit manually  */
/* Generated on: Wed Dec 23 11:25:35 CET 2026 / 8.6.1 */


#include <stdint.h>
#include "tcp_ext.h"
#include "tcp.h"
#include "tcb.h"

/* TCB: the TCB of this machine's connection. It is part of the instance data (Attributes:
   TCB_T tcb), and inside the generated tcp() the instance is instanceVar. The actions get
   it as their parameter - sndSyn(TCB) - and the timers read it - after(TCB->rto ms). The
   guards ask the queries (Operations), which get the instance: unacked(instanceVar). */
#define TCB (&instanceVar->tcb)
/* Defines and enums of the class (private), see the class in the model */
#define UNACKED unacked(instanceVar)
#define UNSENT unsent(instanceVar)
#define RETRIES_LEFT retriesLeft(instanceVar)
#define REMOTE_KNOWN remoteKnown(instanceVar)
#define ACTIVE_OPEN activeOpen(instanceVar)
#define NOTHING_QUEUED nothingQueued(instanceVar)



/* user defined functions */
/* end user defined functions */


TCP_EV_CONSUMED_FLAG_T tcp(TCP_INSTANCEDATA_T *instanceVar, const TCP_MSG_T *userData){

	TCP_EV_CONSUMED_FLAG_T  evConsumed = 0U;


	
	/*execute entry code of default state once to init machine */
	if(instanceVar->closedEntry==1U) {

		deleteTcb(TCB);
		

		instanceVar->closedEntry=0U;
	}



	switch (instanceVar->stateVar) {

		case Closed:
			if(userData->msg==(TCP_EVENT_T)evActiveOpen){
				uint32_t const localIp = userData->data.evActiveOpen.localIp;
				uint16_t const localPort = userData->data.evActiveOpen.localPort;
				uint32_t const remoteIp = userData->data.evActiveOpen.remoteIp;
				uint16_t const remotePort = userData->data.evActiveOpen.remotePort;
				/* Transition from Closed to SynSent */
				evConsumed=1U;

				/* Action code for transition  */
				createTcb(TCB, localIp, localPort, remoteIp, remotePort);
				sndSyn(TCB);



				/* OnEntry code of state SynSent */
				instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
				(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

				/* adjust state variables  */
				instanceVar->stateVar = Open;
				instanceVar->stateVarOpen = SynSent;
			}else if(userData->msg==(TCP_EVENT_T)evPassiveOpen){
				uint32_t const localIp = userData->data.evPassiveOpen.localIp;
				uint16_t const localPort = userData->data.evPassiveOpen.localPort;
				/* Transition from Closed to Open */
				evConsumed=1U;

				/* Action code for transition  */
				createTcb(TCB, localIp, localPort, 0U, 0U);


				instanceVar->stateVar = Open; /* Default in entry chain  */
				instanceVar->stateVarOpen = Listen; /* Default in entry chain  */

			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case Closed  */

		case Open:

			switch (instanceVar->stateVarOpen) {

				case Listen:
					if(userData->msg==(TCP_EVENT_T)evClose){
						/* Transition from Listen to Closed */
						evConsumed=1U;


						/* OnEntry code of state Closed */
						deleteTcb(TCB);

						/* adjust state variables  */
						instanceVar->stateVar = Closed;
						instanceVar->stateVarOpen = Listen;
					}else if(userData->msg==(TCP_EVENT_T)evRcvRst){
						evConsumed=1U;
					}else if(userData->msg==(TCP_EVENT_T)evRcvSyn){
						/* Transition from Listen to SynRcvd */
						evConsumed=1U;

						/* Action code for transition  */
						preparePassiveSyn(TCB);
						sndSynAck(TCB);



						/* OnEntry code of state SynRcvd */
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

						/* adjust state variables  */
						instanceVar->stateVarConnected = SynRcvd;
						instanceVar->stateVarOpen = Connected;
					}else if(userData->msg==(TCP_EVENT_T)evSend){
						if(REMOTE_KNOWN){
							/* Transition from Listen to SynSent */
							evConsumed=1U;

							/* Action code for transition  */
							sndSyn(TCB);


							/* OnEntry code of state SynSent */
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

							/* adjust state variables  */
							instanceVar->stateVarOpen = SynSent;
						}else{
							/* Intentionally left blank */
						} /*end of event selection */
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case Listen  */

				case SynSent:
					if((userData->msg==(TCP_EVENT_T)TCP_NO_MSG)&&(instanceVar->timer[TCP_TM_RTOTIMER]==TS_EXPIRED)){
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE; /* rtoTimer: timeout taken */
						if(RETRIES_LEFT){
							/* Transition from SynSent to SynSent */
							evConsumed=16U;
							/* OnExit code of state SynSent */
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

							/* Action code for transition  */
							retransmit(TCB);


							/* OnEntry code of state SynSent */
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

							/* adjust state variables  */
							instanceVar->stateVarOpen = SynSent;
						}else{
							/* Transition from SynSent to Closed */
							evConsumed=16U;
							/* OnExit code of state SynSent */
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


							/* Action code for transition  */
							retransmissionLimit(TCB);


							/* OnEntry code of state Closed */
							deleteTcb(TCB);

							/* adjust state variables  */
							instanceVar->stateVar = Closed;
							instanceVar->stateVarOpen = Listen;
						} /*end of event selection */
					}else if(userData->msg==(TCP_EVENT_T)evClose){
						/* Transition from SynSent to Closed */
						evConsumed=1U;
						/* OnExit code of state SynSent */
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


						/* OnEntry code of state Closed */
						deleteTcb(TCB);

						/* adjust state variables  */
						instanceVar->stateVar = Closed;
						instanceVar->stateVarOpen = Listen;
					}else if(userData->msg==(TCP_EVENT_T)evRcvSyn){
						/* Transition from SynSent to SynRcvd */
						evConsumed=1U;
						/* OnExit code of state SynSent */
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

						/* Action code for transition  */
						sndSynAck(TCB);



						/* OnEntry code of state SynRcvd */
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

						/* adjust state variables  */
						instanceVar->stateVarConnected = SynRcvd;
						instanceVar->stateVarOpen = Connected;
					}else if(userData->msg==(TCP_EVENT_T)evRcvSynAck){
						/* Transition from SynSent to Established */
						evConsumed=1U;
						/* OnExit code of state SynSent */
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

						/* Action code for transition  */
						sndAck(TCB);



						/* OnEntry code of state Established */
						sndData(TCB);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

						/* adjust state variables  */
						instanceVar->stateVarConnected = Established;
						instanceVar->stateVarOpen = Connected;
					}else if(userData->msg==(TCP_EVENT_T)evSend){
						evConsumed=1U;
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case SynSent  */

				case Connected:

					switch (instanceVar->stateVarConnected) {

						case SynRcvd:
							if((userData->msg==(TCP_EVENT_T)TCP_NO_MSG)&&(instanceVar->timer[TCP_TM_RTOTIMER]==TS_EXPIRED)){
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE; /* rtoTimer: timeout taken */
								if(RETRIES_LEFT){
									/* Transition from SynRcvd to SynRcvd */
									evConsumed=16U;
									/* OnExit code of state SynRcvd */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* Action code for transition  */
									retransmit(TCB);


									/* OnEntry code of state SynRcvd */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = SynRcvd;
								}else{
									/* Transition from SynRcvd to Closed */
									evConsumed=16U;
									/* OnExit code of state SynRcvd */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;



									/* Action code for transition  */
									retransmissionLimit(TCB);


									/* OnEntry code of state Closed */
									deleteTcb(TCB);

									/* adjust state variables  */
									instanceVar->stateVar = Closed;
									instanceVar->stateVarConnected = SynRcvd;
									instanceVar->stateVarOpen = Listen;
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evClose){
								if(NOTHING_QUEUED){
									/* Transition from SynRcvd to FinWait1 */
									evConsumed=1U;
									/* OnExit code of state SynRcvd */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* Action code for transition  */
									sndFin(TCB);


									/* OnEntry code of state FinWait1 */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = FinWait1;
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evRcvAckOfSyn){
								/* Transition from SynRcvd to Established */
								evConsumed=1U;
								/* OnExit code of state SynRcvd */
								instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
								tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

								/* OnEntry code of state Established */
								sndData(TCB);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
								(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

								/* adjust state variables  */
								instanceVar->stateVarConnected = Established;
							}else if(userData->msg==(TCP_EVENT_T)evRcvRst){
								if(!ACTIVE_OPEN){
									/* Transition from SynRcvd to Listen */
									evConsumed=1U;
									/* OnExit code of state SynRcvd */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;



									/* adjust state variables  */
									instanceVar->stateVarConnected = SynRcvd;
									instanceVar->stateVarOpen = Listen;
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evSend){
								evConsumed=1U;
							}else{
								/* Intentionally left blank */
							} /*end of event selection */
						break; /* end of case SynRcvd  */

						case Established:
							if((userData->msg==(TCP_EVENT_T)TCP_NO_MSG)&&(instanceVar->timer[TCP_TM_RTOTIMER]==TS_EXPIRED)){
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE; /* rtoTimer: timeout taken */
								if(!UNACKED){
									/* Transition from Established to Established */
									evConsumed=16U;
									/* OnExit code of state Established */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* OnEntry code of state Established */
									sndData(TCB);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = Established;
								}else if(UNACKED && RETRIES_LEFT){
									/* Transition from Established to Established */
									evConsumed=16U;
									/* OnExit code of state Established */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* Action code for transition  */
									retransmit(TCB);


									/* OnEntry code of state Established */
									sndData(TCB);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = Established;
								}else{
									/* Transition from Established to Closed */
									evConsumed=16U;
									/* OnExit code of state Established */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;



									/* Action code for transition  */
									retransmissionLimit(TCB);


									/* OnEntry code of state Closed */
									deleteTcb(TCB);

									/* adjust state variables  */
									instanceVar->stateVar = Closed;
									instanceVar->stateVarConnected = SynRcvd;
									instanceVar->stateVarOpen = Listen;
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evClose){
								if(UNSENT){
									evConsumed=1U;
									/* Action code for inner transition  */
									deferClose(TCB);


								}else if(!UNSENT){
									/* Transition from Established to FinWait1 */
									evConsumed=1U;
									/* OnExit code of state Established */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* Action code for transition  */
									sndFin(TCB);


									/* OnEntry code of state FinWait1 */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = FinWait1;
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evRcvData){
								evConsumed=1U;
								/* Action code for inner transition  */
								deliverData(TCB);
								sndAck(TCB);


							}else if(userData->msg==(TCP_EVENT_T)evRcvFin){
								/* Transition from Established to CloseWait */
								evConsumed=1U;
								/* OnExit code of state Established */
								instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
								tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

								/* Action code for transition  */
								sndAck(TCB);


								/* OnEntry code of state CloseWait */
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
								(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

								/* adjust state variables  */
								instanceVar->stateVarConnected = CloseWait;
							}else if(userData->msg==(TCP_EVENT_T)evSend){
								if(UNACKED){
									evConsumed=1U;
									/* Action code for inner transition  */
									sndData(TCB);


								}else if(!UNACKED){
									/* Transition from Established to Established */
									evConsumed=1U;
									/* OnExit code of state Established */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* OnEntry code of state Established */
									sndData(TCB);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = Established;
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evSendReady){
								if(UNACKED){
									evConsumed=1U;
									/* Action code for inner transition  */
									sndData(TCB);


								}else if(!UNACKED){
									/* Transition from Established to Established */
									evConsumed=1U;
									/* OnExit code of state Established */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* OnEntry code of state Established */
									sndData(TCB);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = Established;
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else{
								/* Intentionally left blank */
							} /*end of event selection */
						break; /* end of case Established  */

						case FinWait1:
							if((userData->msg==(TCP_EVENT_T)TCP_NO_MSG)&&(instanceVar->timer[TCP_TM_RTOTIMER]==TS_EXPIRED)){
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE; /* rtoTimer: timeout taken */
								if(RETRIES_LEFT){
									/* Transition from FinWait1 to FinWait1 */
									evConsumed=16U;
									/* OnExit code of state FinWait1 */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* Action code for transition  */
									retransmit(TCB);


									/* OnEntry code of state FinWait1 */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = FinWait1;
								}else{
									/* Transition from FinWait1 to Closed */
									evConsumed=16U;
									/* OnExit code of state FinWait1 */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;



									/* Action code for transition  */
									retransmissionLimit(TCB);


									/* OnEntry code of state Closed */
									deleteTcb(TCB);

									/* adjust state variables  */
									instanceVar->stateVar = Closed;
									instanceVar->stateVarConnected = SynRcvd;
									instanceVar->stateVarOpen = Listen;
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evRcvAckOfFin){
								/* Transition from FinWait1 to FinWait2 */
								evConsumed=1U;
								/* OnExit code of state FinWait1 */
								instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
								tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


								/* adjust state variables  */
								instanceVar->stateVarConnected = FinWait2;
							}else if(userData->msg==(TCP_EVENT_T)evRcvData){
								evConsumed=1U;
								/* Action code for inner transition  */
								deliverData(TCB);
								sndAck(TCB);


							}else if(userData->msg==(TCP_EVENT_T)evRcvFin){
								/* Transition from FinWait1 to Closing */
								evConsumed=1U;
								/* OnExit code of state FinWait1 */
								instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
								tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


								/* Action code for transition  */
								sndAck(TCB);


								/* OnEntry code of state Closing */
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
								(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

								/* adjust state variables  */
								instanceVar->stateVarConnected = SynRcvd;
								instanceVar->stateVarOpen = Closing;
							}else{
								/* Intentionally left blank */
							} /*end of event selection */
						break; /* end of case FinWait1  */

						case FinWait2:
							if(userData->msg==(TCP_EVENT_T)evRcvData){
								evConsumed=1U;
								/* Action code for inner transition  */
								deliverData(TCB);
								sndAck(TCB);


							}else if(userData->msg==(TCP_EVENT_T)evRcvFin){
								/* Transition from FinWait2 to TimeWait */
								evConsumed=1U;


								/* Action code for transition  */
								sndAck(TCB);


								/* OnEntry code of state TimeWait */
								instanceVar->timer[TCP_TM_TIMEWAIT_0] = TS_RUNNING;
								(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_TIMEWAIT_0, TS_S(240U), TS_ONCE); /* after(240s) */

								/* adjust state variables  */
								instanceVar->stateVarConnected = SynRcvd;
								instanceVar->stateVarOpen = TimeWait;
							}else{
								/* Intentionally left blank */
							} /*end of event selection */
						break; /* end of case FinWait2  */

						case CloseWait:
							if((userData->msg==(TCP_EVENT_T)TCP_NO_MSG)&&(instanceVar->timer[TCP_TM_RTOTIMER]==TS_EXPIRED)){
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE; /* rtoTimer: timeout taken */
								if(!UNACKED){
									/* Transition from CloseWait to CloseWait */
									evConsumed=16U;
									/* OnExit code of state CloseWait */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* OnEntry code of state CloseWait */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = CloseWait;
								}else if(UNACKED && RETRIES_LEFT){
									/* Transition from CloseWait to CloseWait */
									evConsumed=16U;
									/* OnExit code of state CloseWait */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* Action code for transition  */
									retransmit(TCB);


									/* OnEntry code of state CloseWait */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = CloseWait;
								}else{
									/* Transition from CloseWait to Closed */
									evConsumed=16U;
									/* OnExit code of state CloseWait */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;



									/* Action code for transition  */
									retransmissionLimit(TCB);


									/* OnEntry code of state Closed */
									deleteTcb(TCB);

									/* adjust state variables  */
									instanceVar->stateVar = Closed;
									instanceVar->stateVarConnected = SynRcvd;
									instanceVar->stateVarOpen = Listen;
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evClose){
								if(UNSENT){
									evConsumed=1U;
									/* Action code for inner transition  */
									deferClose(TCB);


								}else if(!UNSENT){
									/* Transition from CloseWait to LastAck */
									evConsumed=1U;
									/* OnExit code of state CloseWait */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


									/* Action code for transition  */
									sndFin(TCB);


									/* OnEntry code of state LastAck */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = SynRcvd;
									instanceVar->stateVarOpen = LastAck;
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evSend){
								if(UNACKED){
									evConsumed=1U;
									/* Action code for inner transition  */
									sndData(TCB);


								}else if(!UNACKED){
									/* Transition from CloseWait to CloseWait */
									evConsumed=1U;
									/* OnExit code of state CloseWait */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* Action code for transition  */
									sndData(TCB);


									/* OnEntry code of state CloseWait */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = CloseWait;
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else if(userData->msg==(TCP_EVENT_T)evSendReady){
								if(UNACKED){
									evConsumed=1U;
									/* Action code for inner transition  */
									sndData(TCB);


								}else if(!UNACKED){
									/* Transition from CloseWait to CloseWait */
									evConsumed=1U;
									/* OnExit code of state CloseWait */
									instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
									tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

									/* Action code for transition  */
									sndData(TCB);


									/* OnEntry code of state CloseWait */
									instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
									(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

									/* adjust state variables  */
									instanceVar->stateVarConnected = CloseWait;
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else{
								/* Intentionally left blank */
							} /*end of event selection */
						break; /* end of case CloseWait  */

						default:
							/* Intentionally left blank */
						break;
					} /* end switch Connected */

					/* Check if event was already processed  */
					if(evConsumed==0U){

						if(userData->msg==(TCP_EVENT_T)evAbort){
							/* Transition from Connected to Closed */
							evConsumed=1U;
							
							if(instanceVar->stateVarConnected==SynRcvd){
								instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
								tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


							}else if(instanceVar->stateVarConnected==Established){
								instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
								tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


							}else if(instanceVar->stateVarConnected==FinWait1){
								instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
								tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


							}else if(instanceVar->stateVarConnected==CloseWait){
								instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
								tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
								instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

							}else {
								/* Intentionally left blank */
							};



							/* Action code for transition  */
							sndRst(TCB);


							/* OnEntry code of state Closed */
							deleteTcb(TCB);

							/* adjust state variables  */
							instanceVar->stateVar = Closed;
							instanceVar->stateVarConnected = SynRcvd;
						}else{
							/* Intentionally left blank */
						} /*end of event selection */
					}
				break; /* end of case Connected  */

				case Closing:
					if((userData->msg==(TCP_EVENT_T)TCP_NO_MSG)&&(instanceVar->timer[TCP_TM_RTOTIMER]==TS_EXPIRED)){
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE; /* rtoTimer: timeout taken */
						if(RETRIES_LEFT){
							/* Transition from Closing to Closing */
							evConsumed=16U;
							/* OnExit code of state Closing */
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

							/* Action code for transition  */
							retransmit(TCB);


							/* OnEntry code of state Closing */
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

							/* adjust state variables  */
							instanceVar->stateVarOpen = Closing;
						}else{
							/* Transition from Closing to Closed */
							evConsumed=16U;
							/* OnExit code of state Closing */
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


							/* Action code for transition  */
							retransmissionLimit(TCB);


							/* OnEntry code of state Closed */
							deleteTcb(TCB);

							/* adjust state variables  */
							instanceVar->stateVar = Closed;
							instanceVar->stateVarOpen = Listen;
						} /*end of event selection */
					}else if(userData->msg==(TCP_EVENT_T)evRcvAckOfFin){
						/* Transition from Closing to TimeWait */
						evConsumed=1U;
						/* OnExit code of state Closing */
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

						/* OnEntry code of state TimeWait */
						instanceVar->timer[TCP_TM_TIMEWAIT_0] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_TIMEWAIT_0, TS_S(240U), TS_ONCE); /* after(240s) */

						/* adjust state variables  */
						instanceVar->stateVarOpen = TimeWait;
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case Closing  */

				case LastAck:
					if((userData->msg==(TCP_EVENT_T)TCP_NO_MSG)&&(instanceVar->timer[TCP_TM_RTOTIMER]==TS_EXPIRED)){
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE; /* rtoTimer: timeout taken */
						if(RETRIES_LEFT){
							/* Transition from LastAck to LastAck */
							evConsumed=16U;
							/* OnExit code of state LastAck */
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

							/* Action code for transition  */
							retransmit(TCB);


							/* OnEntry code of state LastAck */
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_RUNNING;
							(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, tsMs(TCB->rto), TS_ONCE); /* rtoTimer: after(TCB->rto ms) */

							/* adjust state variables  */
							instanceVar->stateVarOpen = LastAck;
						}else{
							/* Transition from LastAck to Closed */
							evConsumed=16U;
							/* OnExit code of state LastAck */
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


							/* Action code for transition  */
							retransmissionLimit(TCB);


							/* OnEntry code of state Closed */
							deleteTcb(TCB);

							/* adjust state variables  */
							instanceVar->stateVar = Closed;
							instanceVar->stateVarOpen = Listen;
						} /*end of event selection */
					}else if(userData->msg==(TCP_EVENT_T)evRcvAckOfFin){
						/* Transition from LastAck to Closed */
						evConsumed=1U;
						/* OnExit code of state LastAck */
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


						/* OnEntry code of state Closed */
						deleteTcb(TCB);

						/* adjust state variables  */
						instanceVar->stateVar = Closed;
						instanceVar->stateVarOpen = Listen;
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case LastAck  */

				case TimeWait:
					if((userData->msg==(TCP_EVENT_T)TCP_NO_MSG)&&(instanceVar->timer[TCP_TM_TIMEWAIT_0]==TS_EXPIRED)){
						instanceVar->timer[TCP_TM_TIMEWAIT_0] = TS_IDLE; /* after(240s) taken */
						/* Transition from TimeWait to Closed */
						evConsumed=16U;
						/* OnExit code of state TimeWait */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_TIMEWAIT_0);
						instanceVar->timer[TCP_TM_TIMEWAIT_0] = TS_IDLE;


						/* OnEntry code of state Closed */
						deleteTcb(TCB);

						/* adjust state variables  */
						instanceVar->stateVar = Closed;
						instanceVar->stateVarOpen = Listen;
					}else if(userData->msg==(TCP_EVENT_T)evRcvFin){
						/* Transition from TimeWait to TimeWait */
						evConsumed=1U;
						/* OnExit code of state TimeWait */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_TIMEWAIT_0);
						instanceVar->timer[TCP_TM_TIMEWAIT_0] = TS_IDLE;

						/* Action code for transition  */
						sndAck(TCB);


						/* OnEntry code of state TimeWait */
						instanceVar->timer[TCP_TM_TIMEWAIT_0] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, TCP_TM_TIMEWAIT_0, TS_S(240U), TS_ONCE); /* after(240s) */

						/* adjust state variables  */
						instanceVar->stateVarOpen = TimeWait;
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case TimeWait  */

				default:
					/* Intentionally left blank */
				break;
			} /* end switch Open */

			/* Check if event was already processed  */
			if(evConsumed==0U){

				if(userData->msg==(TCP_EVENT_T)evAbort){
					/* Transition from Open to Closed */
					evConsumed=1U;
					
					if(instanceVar->stateVarOpen==SynSent){
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


					}else if(instanceVar->stateVarOpen==Connected){

						if(instanceVar->stateVarConnected==SynRcvd){
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


						}else if(instanceVar->stateVarConnected==Established){
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


						}else if(instanceVar->stateVarConnected==FinWait1){
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


						}else if(instanceVar->stateVarConnected==CloseWait){
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

						}else {
							/* Intentionally left blank */
						};

						

					}else if(instanceVar->stateVarOpen==Closing){
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


					}else if(instanceVar->stateVarOpen==LastAck){
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


					}else if(instanceVar->stateVarOpen==TimeWait){
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_TIMEWAIT_0);
						instanceVar->timer[TCP_TM_TIMEWAIT_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* OnEntry code of state Closed */
					deleteTcb(TCB);

					/* adjust state variables  */
					instanceVar->stateVar = Closed;
					instanceVar->stateVarConnected = SynRcvd;
					instanceVar->stateVarOpen = Listen;
				}else if(userData->msg==(TCP_EVENT_T)evRcvAck){
					if(!UNACKED){
						evConsumed=1U;
						/* Action code for inner transition  */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer: stop */
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;
						instanceVar->timerTime[TCP_TM_RTOTIMER] = 0U;


					}else if(UNACKED){
						evConsumed=1U;
						/* Action code for inner transition  */
						/* rtoTimer: set(TCB->rto ms) */
						{
							const TS_TICKS_T smTicks = tsMs(TCB->rto);
							if(!tsSetTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER, smTicks)){ /* does not run: the time it keeps */
								instanceVar->timerTime[TCP_TM_RTOTIMER] = smTicks;
							}
						}


					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				}else if(userData->msg==(TCP_EVENT_T)evRcvRst){
					/* Transition from Open to Closed */
					evConsumed=1U;
					
					if(instanceVar->stateVarOpen==SynSent){
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


					}else if(instanceVar->stateVarOpen==Connected){

						if(instanceVar->stateVarConnected==SynRcvd){
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


						}else if(instanceVar->stateVarConnected==Established){
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


						}else if(instanceVar->stateVarConnected==FinWait1){
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


						}else if(instanceVar->stateVarConnected==CloseWait){
							instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
							tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
							instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;

						}else {
							/* Intentionally left blank */
						};

						

					}else if(instanceVar->stateVarOpen==Closing){
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


					}else if(instanceVar->stateVarOpen==LastAck){
						instanceVar->timerTime[TCP_TM_RTOTIMER] = tsTimeLeft(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER); /* rtoTimer keeps its time left */
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_RTOTIMER);
						instanceVar->timer[TCP_TM_RTOTIMER] = TS_IDLE;


					}else if(instanceVar->stateVarOpen==TimeWait){
						tsStop(instanceVar->timerService, instanceVar, TCP_TM_TIMEWAIT_0);
						instanceVar->timer[TCP_TM_TIMEWAIT_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					/* OnEntry code of state Closed */
					deleteTcb(TCB);

					/* adjust state variables  */
					instanceVar->stateVar = Closed;
					instanceVar->stateVarConnected = SynRcvd;
					instanceVar->stateVarOpen = Listen;
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}
		break; /* end of case Open  */

		default:
			/* Intentionally left blank */
		break;
	} /* end switch stateVar_root */

	/* Return flag if an event was processed */
	return evConsumed;
}

/* Initialize state machine */
void tcpInitMachine(TCP_INSTANCEDATA_T * const instanceVar, TCP_INST_ID_T instId) {
	instanceVar->closedEntry = 1U;
	instanceVar->stateVar = Closed;
	instanceVar->stateVarOpen = Listen;
	instanceVar->stateVarConnected = SynRcvd;

	instanceVar->inst_id = instId;
	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		for(timerId=0U; timerId<(uint16_t)TCP_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
		for(timerId=0U; timerId<(uint16_t)TCP_TM_NAMED_COUNT; timerId++){
			instanceVar->timerTime[timerId] = 0U;
		}
	}
	/* There are user defined instance variables. Intialization must be done by user code separately. */

}

/* Implementation of the reset machine function */
void tcpResetMachine(TCP_INSTANCEDATA_T * const instanceVar) {
	instanceVar->closedEntry = 1U;
	instanceVar->stateVar = Closed;
	instanceVar->stateVarOpen = Listen;
	instanceVar->stateVarConnected = SynRcvd;

	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		tsStopAll(instanceVar->timerService, instanceVar);
		for(timerId=0U; timerId<(uint16_t)TCP_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
		for(timerId=0U; timerId<(uint16_t)TCP_TM_NAMED_COUNT; timerId++){
			instanceVar->timerTime[timerId] = 0U;
		}
	}
}

/* Hand a timeout from the timer service to the machine. Ignored unless the timer runs,
   so a timeout of a timer the machine has stopped in the meantime has no effect. */
void tcpSetTimeout(TCP_INSTANCEDATA_T * const instanceVar, uint16_t id) {
	if((id < (uint16_t)TCP_TM_COUNT) && (instanceVar->timer[id] == TS_RUNNING)){
		instanceVar->timer[id] = TS_EXPIRED;
	}
}

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t tcpTimeoutPending(const TCP_INSTANCEDATA_T * const instanceVar) {
	uint16_t timerId;
	for(timerId=0U; timerId<(uint16_t)TCP_TM_COUNT; timerId++){
		if(instanceVar->timer[timerId] == TS_EXPIRED){
			return 1U;
		}
	}
	return 0U;
}
/* Helper(s) to reset history */
void tcpResetHistoryOpen(TCP_INSTANCEDATA_T * const instanceVar){
	instanceVar->stateVarOpen=Listen;
}
void tcpResetHistoryConnected(TCP_INSTANCEDATA_T * const instanceVar){
	instanceVar->stateVarConnected=SynRcvd;
}

/* Helper(s) to find out if the machine is in a certain state */

uint8_t tcpIsInCloseWait(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == CloseWait) && (instanceVar->stateVarOpen == Connected) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInClosed(const TCP_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Closed) ? (1U) : (0U));
}

uint8_t tcpIsInClosing(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarOpen == Closing) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInConnected(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarOpen == Connected) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInEstablished(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == Established) && (instanceVar->stateVarOpen == Connected) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInFinWait1(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == FinWait1) && (instanceVar->stateVarOpen == Connected) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInFinWait2(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == FinWait2) && (instanceVar->stateVarOpen == Connected) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInLastAck(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarOpen == LastAck) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInListen(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarOpen == Listen) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInOpen(const TCP_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Open) ? (1U) : (0U));
}

uint8_t tcpIsInSynRcvd(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == SynRcvd) && (instanceVar->stateVarOpen == Connected) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInSynSent(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarOpen == SynSent) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}

uint8_t tcpIsInTimeWait(const TCP_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarOpen == TimeWait) && (instanceVar->stateVar == Open)) ? (1U) : (0U));
}


/* Helper to get id of innermost active state */
TCP_STATES_T tcpGetInnermostActiveState(const TCP_INSTANCEDATA_T * const instanceVar) {
    	TCP_STATES_T innermost;

	if(tcpIsInSynRcvd(instanceVar) == 1U) {
    		innermost = SynRcvd;
	} else if(tcpIsInFinWait2(instanceVar) == 1U) {
    		innermost = FinWait2;
	} else if(tcpIsInFinWait1(instanceVar) == 1U) {
    		innermost = FinWait1;
	} else if(tcpIsInEstablished(instanceVar) == 1U) {
    		innermost = Established;
	} else if(tcpIsInCloseWait(instanceVar) == 1U) {
    		innermost = CloseWait;
	} else if(tcpIsInTimeWait(instanceVar) == 1U) {
    		innermost = TimeWait;
	} else if(tcpIsInSynSent(instanceVar) == 1U) {
    		innermost = SynSent;
	} else if(tcpIsInListen(instanceVar) == 1U) {
    		innermost = Listen;
	} else if(tcpIsInLastAck(instanceVar) == 1U) {
    		innermost = LastAck;
	} else if(tcpIsInClosing(instanceVar) == 1U) {
    		innermost = Closing;
	} else if(tcpIsInClosed(instanceVar) == 1U) {
    		innermost = Closed;
	} else {
    		innermost = __TCP_LAST_STATE__;
	}
	return innermost;
}

/* Helper to get the innermost active state of each active region */
uint8_t tcpGetInnermostActiveStates(const TCP_INSTANCEDATA_T * const instanceVar, TCP_STATES_T * const states, uint8_t max) {
	uint8_t n = 0U;
	if((n < max) && (tcpIsInCloseWait(instanceVar) == 1U)) {
		states[n] = CloseWait;
		n++;
	}
	if((n < max) && (tcpIsInClosed(instanceVar) == 1U)) {
		states[n] = Closed;
		n++;
	}
	if((n < max) && (tcpIsInClosing(instanceVar) == 1U)) {
		states[n] = Closing;
		n++;
	}
	if((n < max) && (tcpIsInEstablished(instanceVar) == 1U)) {
		states[n] = Established;
		n++;
	}
	if((n < max) && (tcpIsInFinWait1(instanceVar) == 1U)) {
		states[n] = FinWait1;
		n++;
	}
	if((n < max) && (tcpIsInFinWait2(instanceVar) == 1U)) {
		states[n] = FinWait2;
		n++;
	}
	if((n < max) && (tcpIsInLastAck(instanceVar) == 1U)) {
		states[n] = LastAck;
		n++;
	}
	if((n < max) && (tcpIsInListen(instanceVar) == 1U)) {
		states[n] = Listen;
		n++;
	}
	if((n < max) && (tcpIsInSynRcvd(instanceVar) == 1U)) {
		states[n] = SynRcvd;
		n++;
	}
	if((n < max) && (tcpIsInSynSent(instanceVar) == 1U)) {
		states[n] = SynSent;
		n++;
	}
	if((n < max) && (tcpIsInTimeWait(instanceVar) == 1U)) {
		states[n] = TimeWait;
		n++;
	}
	return n;
}


