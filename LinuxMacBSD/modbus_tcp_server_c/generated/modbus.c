/* A Modbus TCP server - a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/modbus modbus.xml   */
/* This file is generated from modbus.xml - do not edit manually  */
/* Generated on: Sun Dec 27 14:23:00 CET 2026 / 8.6.1 */


#include "modbus_ext.h"
#include "modbus.h"
#include "connection.h"
#include "registers.h"


/* user defined functions */
void readHeader(MODBUS_INSTANCEDATA_T * const instanceVar)
 {
		instanceVar->protocolId = getU16(&instanceVar->request, 2U);
	instanceVar->length = getU16(&instanceVar->request, 4U);
}


void handleRequest(MODBUS_INSTANCEDATA_T * const instanceVar)
{
	PROBLEM_T problem = NoProblem;

	modbusTraceActivity(instanceVar->inst_id, 0U);
	instanceVar->functionCode = instanceVar->request.bytes[7];
	instanceVar->reply.count = MBAP_SIZE;
	putU8(&instanceVar->reply, instanceVar->functionCode);
	if (instanceVar->functionCode == 1U) {
		modbusTraceActivity(instanceVar->inst_id, 1U);
		problem = readBits(instanceVar, Coils);
	} else if (instanceVar->functionCode == 2U) {
		modbusTraceActivity(instanceVar->inst_id, 2U);
		problem = readBits(instanceVar, DiscreteInputs);
	} else if (instanceVar->functionCode == 3U) {
		modbusTraceActivity(instanceVar->inst_id, 3U);
		problem = readRegisters(instanceVar, HoldingRegisters);
	} else if (instanceVar->functionCode == 4U) {
		modbusTraceActivity(instanceVar->inst_id, 4U);
		problem = readRegisters(instanceVar, InputRegisters);
	} else if (instanceVar->functionCode == 5U) {
		modbusTraceActivity(instanceVar->inst_id, 5U);
		problem = writeCoil(instanceVar);
	} else if (instanceVar->functionCode == 6U) {
		modbusTraceActivity(instanceVar->inst_id, 6U);
		problem = writeRegister(instanceVar);
	} else if (instanceVar->functionCode == 15U) {
		modbusTraceActivity(instanceVar->inst_id, 7U);
		problem = writeCoils(instanceVar);
	} else if (instanceVar->functionCode == 16U) {
		modbusTraceActivity(instanceVar->inst_id, 8U);
		problem = writeRegisters(instanceVar);
	} else {
		modbusTraceActivity(instanceVar->inst_id, 9U);
		problem = IllegalFunction;
	}
	if (problem != NoProblem) {
		modbusTraceActivity(instanceVar->inst_id, 10U);
		instanceVar->reply.count = MBAP_SIZE;
		putU8(&instanceVar->reply, instanceVar->functionCode | 0x80U);
		putU8(&instanceVar->reply, (uint8_t)problem);
	} else {
		modbusTraceActivity(instanceVar->inst_id, 11U);
	}
	putHeader(&instanceVar->reply, &instanceVar->request);
	sendReply(instanceVar->inst_id, &instanceVar->reply);
	modbusTraceActivity(instanceVar->inst_id, 12U);
}


PROBLEM_T readRegisters(MODBUS_INSTANCEDATA_T * const instanceVar, REGISTER_KIND_T kind)
{
	uint16_t i = 0U;
	uint16_t address = getU16(&instanceVar->request, 8U);
	uint16_t quantity = getU16(&instanceVar->request, 10U);
	uint16_t count = kind == InputRegisters ? INPUT_REGISTER_COUNT : REGISTER_COUNT;

	PROBLEM_T readRegisters_result;

	modbusTraceActivity(instanceVar->inst_id, 13U);
	if (instanceVar->length != 6U || quantity < 1U || quantity > 125U) {
		modbusTraceActivity(instanceVar->inst_id, 14U);
		modbusTraceActivity(instanceVar->inst_id, 20U);
		readRegisters_result = IllegalValue;
	} else {
		modbusTraceActivity(instanceVar->inst_id, 15U);
		if (address + quantity > count) {
			modbusTraceActivity(instanceVar->inst_id, 16U);
			modbusTraceActivity(instanceVar->inst_id, 20U);
			readRegisters_result = IllegalAddress;
		} else {
			modbusTraceActivity(instanceVar->inst_id, 17U);
			putU8(&instanceVar->reply, (uint8_t)(2U * quantity));
			while (i < quantity) {
				modbusTraceActivity(instanceVar->inst_id, 18U);
				putU16(&instanceVar->reply, kind == InputRegisters ? readInputRegister(address + i) : readRegister(address + i));
				i++;
			}
			modbusTraceActivity(instanceVar->inst_id, 19U);
			modbusTraceActivity(instanceVar->inst_id, 20U);
			readRegisters_result = NoProblem;
		}
	}
	return readRegisters_result;
}


PROBLEM_T writeRegister(MODBUS_INSTANCEDATA_T * const instanceVar)
{
	uint16_t address = getU16(&instanceVar->request, 8U);
	uint16_t value = getU16(&instanceVar->request, 10U);

	PROBLEM_T writeRegister_result;

	modbusTraceActivity(instanceVar->inst_id, 21U);
	if (instanceVar->length != 6U) {
		modbusTraceActivity(instanceVar->inst_id, 22U);
		modbusTraceActivity(instanceVar->inst_id, 26U);
		writeRegister_result = IllegalValue;
	} else {
		modbusTraceActivity(instanceVar->inst_id, 23U);
		if (address >= REGISTER_COUNT) {
			modbusTraceActivity(instanceVar->inst_id, 24U);
			modbusTraceActivity(instanceVar->inst_id, 26U);
			writeRegister_result = IllegalAddress;
		} else {
			modbusTraceActivity(instanceVar->inst_id, 25U);
			storeRegister(address, value);
			putU16(&instanceVar->reply, address);
			putU16(&instanceVar->reply, value);
			modbusTraceActivity(instanceVar->inst_id, 26U);
			writeRegister_result = NoProblem;
		}
	}
	return writeRegister_result;
}


PROBLEM_T writeRegisters(MODBUS_INSTANCEDATA_T * const instanceVar)
{
	uint16_t i = 0U;
	uint16_t address = getU16(&instanceVar->request, 8U);
	uint16_t quantity = getU16(&instanceVar->request, 10U);
	uint16_t byteCount = instanceVar->request.bytes[12];

	PROBLEM_T writeRegisters_result;

	modbusTraceActivity(instanceVar->inst_id, 27U);
	if (quantity < 1U || quantity > 123U || instanceVar->length != 7U + 2U * quantity || byteCount != 2U * quantity) {
		modbusTraceActivity(instanceVar->inst_id, 28U);
		modbusTraceActivity(instanceVar->inst_id, 34U);
		writeRegisters_result = IllegalValue;
	} else {
		modbusTraceActivity(instanceVar->inst_id, 29U);
		if (address + quantity > REGISTER_COUNT) {
			modbusTraceActivity(instanceVar->inst_id, 30U);
			modbusTraceActivity(instanceVar->inst_id, 34U);
			writeRegisters_result = IllegalAddress;
		} else {
			modbusTraceActivity(instanceVar->inst_id, 31U);
			while (i < quantity) {
				modbusTraceActivity(instanceVar->inst_id, 32U);
				storeRegister(address + i, getU16(&instanceVar->request, 13U + 2U * i));
				i++;
			}
			modbusTraceActivity(instanceVar->inst_id, 33U);
			putU16(&instanceVar->reply, address);
			putU16(&instanceVar->reply, quantity);
			modbusTraceActivity(instanceVar->inst_id, 34U);
			writeRegisters_result = NoProblem;
		}
	}
	return writeRegisters_result;
}


PROBLEM_T readBits(MODBUS_INSTANCEDATA_T * const instanceVar, BIT_KIND_T kind)
{
	uint16_t i = 0U;
	uint16_t address = getU16(&instanceVar->request, 8U);
	uint16_t quantity = getU16(&instanceVar->request, 10U);
	uint16_t count = kind == DiscreteInputs ? DISCRETE_INPUT_COUNT : COIL_COUNT;
	uint8_t bits = 0U;
	bool on = false;

	PROBLEM_T readBits_result;

	modbusTraceActivity(instanceVar->inst_id, 35U);
	if (instanceVar->length != 6U || quantity < 1U || quantity > 2000U) {
		modbusTraceActivity(instanceVar->inst_id, 36U);
		modbusTraceActivity(instanceVar->inst_id, 46U);
		readBits_result = IllegalValue;
	} else {
		modbusTraceActivity(instanceVar->inst_id, 37U);
		if (address + quantity > count) {
			modbusTraceActivity(instanceVar->inst_id, 38U);
			modbusTraceActivity(instanceVar->inst_id, 46U);
			readBits_result = IllegalAddress;
		} else {
			modbusTraceActivity(instanceVar->inst_id, 39U);
			putU8(&instanceVar->reply, (uint8_t)((quantity + 7U) / 8U));
			while (i < quantity) {
				modbusTraceActivity(instanceVar->inst_id, 40U);
				on = kind == DiscreteInputs ? readDiscreteInput(address + i) : readCoil(address + i);
				if (on) {
					modbusTraceActivity(instanceVar->inst_id, 42U);
					bits |= (uint8_t)(1U << (i % 8U));
				} else {
					modbusTraceActivity(instanceVar->inst_id, 43U);
				}
				i++;
				if (i % 8U == 0U || i == quantity) {
					modbusTraceActivity(instanceVar->inst_id, 44U);
					putU8(&instanceVar->reply, bits);
					bits = 0U;
				} else {
					modbusTraceActivity(instanceVar->inst_id, 45U);
				}
			}
			modbusTraceActivity(instanceVar->inst_id, 41U);
			modbusTraceActivity(instanceVar->inst_id, 46U);
			readBits_result = NoProblem;
		}
	}
	return readBits_result;
}


PROBLEM_T writeCoil(MODBUS_INSTANCEDATA_T * const instanceVar)
{
	uint16_t address = getU16(&instanceVar->request, 8U);
	uint16_t value = getU16(&instanceVar->request, 10U);

	PROBLEM_T writeCoil_result;

	modbusTraceActivity(instanceVar->inst_id, 47U);
	if (instanceVar->length != 6U || (value != COIL_ON && value != COIL_OFF)) {
		modbusTraceActivity(instanceVar->inst_id, 48U);
		modbusTraceActivity(instanceVar->inst_id, 52U);
		writeCoil_result = IllegalValue;
	} else {
		modbusTraceActivity(instanceVar->inst_id, 49U);
		if (address >= COIL_COUNT) {
			modbusTraceActivity(instanceVar->inst_id, 50U);
			modbusTraceActivity(instanceVar->inst_id, 52U);
			writeCoil_result = IllegalAddress;
		} else {
			modbusTraceActivity(instanceVar->inst_id, 51U);
			storeCoil(address, value == COIL_ON);
			putU16(&instanceVar->reply, address);
			putU16(&instanceVar->reply, value);
			modbusTraceActivity(instanceVar->inst_id, 52U);
			writeCoil_result = NoProblem;
		}
	}
	return writeCoil_result;
}


PROBLEM_T writeCoils(MODBUS_INSTANCEDATA_T * const instanceVar)
{
	uint16_t i = 0U;
	uint16_t address = getU16(&instanceVar->request, 8U);
	uint16_t quantity = getU16(&instanceVar->request, 10U);
	uint16_t byteCount = instanceVar->request.bytes[12];

	PROBLEM_T writeCoils_result;

	modbusTraceActivity(instanceVar->inst_id, 53U);
	if (quantity < 1U || quantity > 1968U || byteCount != (quantity + 7U) / 8U || instanceVar->length != 7U + byteCount) {
		modbusTraceActivity(instanceVar->inst_id, 54U);
		modbusTraceActivity(instanceVar->inst_id, 60U);
		writeCoils_result = IllegalValue;
	} else {
		modbusTraceActivity(instanceVar->inst_id, 55U);
		if (address + quantity > COIL_COUNT) {
			modbusTraceActivity(instanceVar->inst_id, 56U);
			modbusTraceActivity(instanceVar->inst_id, 60U);
			writeCoils_result = IllegalAddress;
		} else {
			modbusTraceActivity(instanceVar->inst_id, 57U);
			while (i < quantity) {
				modbusTraceActivity(instanceVar->inst_id, 58U);
				storeCoil(address + i, ((instanceVar->request.bytes[13U + i / 8U] >> (i % 8U)) & 1U) != 0U);
				i++;
			}
			modbusTraceActivity(instanceVar->inst_id, 59U);
			putU16(&instanceVar->reply, address);
			putU16(&instanceVar->reply, quantity);
			modbusTraceActivity(instanceVar->inst_id, 60U);
			writeCoils_result = NoProblem;
		}
	}
	return writeCoils_result;
}


/* end user defined functions */


void  modbus(MODBUS_INSTANCEDATA_T *instanceVar, MODBUS_EVENT_T  msg){

	MODBUS_EV_CONSUMED_FLAG_T  evConsumed = 0U;


	
	/*execute entry code of default state once to init machine */
	if(instanceVar->disconnectedEntry==1U) {

		modbusTraceEvent(instanceVar->inst_id, 7U);

		
		instanceVar->disconnectedEntry=0U;
	}



	switch (instanceVar->stateVar) {

		case Disconnected:
			if(msg==(MODBUS_EVENT_T)evConnected){
				/* Transition from Disconnected to Connected */
				evConsumed=1U;

				instanceVar->received = 0U;
				instanceVar->wanted = 1U;
				instanceVar->stateVar = Connected; /* Default in entry chain  */
				instanceVar->stateVarConnected = Idle; /* Default in entry chain  */

				modbusTraceEvent(instanceVar->inst_id, 0U);
			}else{
				/* Intentionally left blank */
			} /*end of event selection */
		break; /* end of case Disconnected  */

		case Connected:

			switch (instanceVar->stateVarConnected) {

				case Idle:
					if(msg==(MODBUS_EVENT_T)evData){
						/* Transition from Idle to Receiving */
						evConsumed=1U;

						/* Action code for transition  */
						instanceVar->wanted = MBAP_SIZE;


						/* OnEntry code of state Receiving */
						instanceVar->timer[MODBUS_TM_RECEIVING_0] = TS_RUNNING;
						(void)tsStart(instanceVar->timerService, instanceVar, MODBUS_TM_RECEIVING_0, TS_S(2U), TS_ONCE); /* after(2s) */
						instanceVar->stateVarConnected = Receiving; /* Default in entry chain  */
						instanceVar->stateVarReceiving = Header; /* Default in entry chain  */

						modbusTraceEvent(instanceVar->inst_id, 2U);
					}else{
						/* Intentionally left blank */
					} /*end of event selection */
				break; /* end of case Idle  */

				case Receiving:

					switch (instanceVar->stateVarReceiving) {

						case Header:
							if(msg==(MODBUS_EVENT_T)evData){
								if(instanceVar->received == instanceVar->wanted){
									evConsumed=1U;

									/* Action code for transition  */
									readHeader(instanceVar);


									if(instanceVar->protocolId == 0U && instanceVar->length >= 2U && instanceVar->length <= LENGTH_MAX){
										/* Transition from Header to Body */
										/* Action code for transition  */
										instanceVar->wanted = 6U + instanceVar->length;



										/* adjust state variables  */
										instanceVar->stateVarReceiving = Body;
										modbusTraceEvent(instanceVar->inst_id, 4U);
									}else{
										/* Transition from Header to Disconnected */
										/* OnExit code of state Receiving */
										tsStop(instanceVar->timerService, instanceVar, MODBUS_TM_RECEIVING_0);
										instanceVar->timer[MODBUS_TM_RECEIVING_0] = TS_IDLE;

										/* OnExit code of state Connected */
										closeConnection(instanceVar->inst_id);


										/* adjust state variables  */
										instanceVar->stateVar = Disconnected;
										instanceVar->stateVarConnected = Idle;
										instanceVar->stateVarReceiving = Header;
										modbusTraceEvent(instanceVar->inst_id, 5U);
									} /*end of event selection */
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else{
								/* Intentionally left blank */
							} /*end of event selection */
						break; /* end of case Header  */

						case Body:
							if(msg==(MODBUS_EVENT_T)evData){
								if(instanceVar->received == instanceVar->wanted){
									/* Transition from Body to Idle */
									evConsumed=1U;

									/* OnExit code of state Receiving */
									tsStop(instanceVar->timerService, instanceVar, MODBUS_TM_RECEIVING_0);
									instanceVar->timer[MODBUS_TM_RECEIVING_0] = TS_IDLE;

									/* Action code for transition  */
									handleRequest(instanceVar);


									/* OnEntry code of state Idle */
									instanceVar->received = 0U;
									instanceVar->wanted = 1U;

									/* adjust state variables  */
									instanceVar->stateVarConnected = Idle;
									instanceVar->stateVarReceiving = Header;
									modbusTraceEvent(instanceVar->inst_id, 6U);
								}else{
									/* Intentionally left blank */
								} /*end of event selection */
							}else{
								/* Intentionally left blank */
							} /*end of event selection */
						break; /* end of case Body  */

						default:
							/* Intentionally left blank */
						break;
					} /* end switch Receiving */

					/* Check if event was already processed  */
					if(evConsumed==0U){

						if((msg==(MODBUS_EVENT_T)MODBUS_NO_MSG)&&(instanceVar->timer[MODBUS_TM_RECEIVING_0]==TS_EXPIRED)){
							instanceVar->timer[MODBUS_TM_RECEIVING_0] = TS_IDLE; /* after(2s) taken */
							/* Transition from Receiving to Disconnected */
							evConsumed=16U;
							
							tsStop(instanceVar->timerService, instanceVar, MODBUS_TM_RECEIVING_0);
							instanceVar->timer[MODBUS_TM_RECEIVING_0] = TS_IDLE;

							/* OnExit code of state Connected */
							closeConnection(instanceVar->inst_id);


							/* adjust state variables  */
							instanceVar->stateVar = Disconnected;
							modbusTraceEvent(instanceVar->inst_id, 3U);
						}else{
							/* Intentionally left blank */
						} /*end of event selection */
					}
				break; /* end of case Receiving  */

				default:
					/* Intentionally left blank */
				break;
			} /* end switch Connected */

			/* Check if event was already processed  */
			if(evConsumed==0U){

				if(msg==(MODBUS_EVENT_T)evClosed){
					/* Transition from Connected to Disconnected */
					evConsumed=1U;
					
					if(instanceVar->stateVarConnected==Receiving){
						tsStop(instanceVar->timerService, instanceVar, MODBUS_TM_RECEIVING_0);
						instanceVar->timer[MODBUS_TM_RECEIVING_0] = TS_IDLE;

					}else {
						/* Intentionally left blank */
					};


					closeConnection(instanceVar->inst_id);


					/* adjust state variables  */
					instanceVar->stateVar = Disconnected;
					instanceVar->stateVarConnected = Idle;
					modbusTraceEvent(instanceVar->inst_id, 1U);
				}else{
					/* Intentionally left blank */
				} /*end of event selection */
			}
		break; /* end of case Connected  */

		default:
			/* Intentionally left blank */
		break;
	} /* end switch stateVar_root */
}

/* Initialize state machine */
void modbusInitMachine(MODBUS_INSTANCEDATA_T * const instanceVar, MODBUS_INST_ID_T instId) {
	instanceVar->disconnectedEntry = 1U;
	instanceVar->stateVar = Disconnected;
	instanceVar->stateVarConnected = Idle;
	instanceVar->stateVarReceiving = Header;

	instanceVar->inst_id = instId;
	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		for(timerId=0U; timerId<(uint16_t)MODBUS_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
	}
	/* There are user defined instance variables. Intialization must be done by user code separately. */

}

/* Implementation of the reset machine function */
void modbusResetMachine(MODBUS_INSTANCEDATA_T * const instanceVar) {
	instanceVar->disconnectedEntry = 1U;
	instanceVar->stateVar = Disconnected;
	instanceVar->stateVarConnected = Idle;
	instanceVar->stateVarReceiving = Header;

	/* Timers (UseTimerService) */
	{
		uint16_t timerId;
		tsStopAll(instanceVar->timerService, instanceVar);
		for(timerId=0U; timerId<(uint16_t)MODBUS_TM_COUNT; timerId++){
			instanceVar->timer[timerId] = TS_IDLE;
		}
	}
}

/* Hand a timeout from the timer service to the machine. Ignored unless the timer runs,
   so a timeout of a timer the machine has stopped in the meantime has no effect. */
void modbusSetTimeout(MODBUS_INSTANCEDATA_T * const instanceVar, uint16_t id) {
	if((id < (uint16_t)MODBUS_TM_COUNT) && (instanceVar->timer[id] == TS_RUNNING)){
		instanceVar->timer[id] = TS_EXPIRED;
	}
}

/* 1 while a timeout waits for a call of the machine without event (NO_MSG). */
uint8_t modbusTimeoutPending(const MODBUS_INSTANCEDATA_T * const instanceVar) {
	uint16_t timerId;
	for(timerId=0U; timerId<(uint16_t)MODBUS_TM_COUNT; timerId++){
		if(instanceVar->timer[timerId] == TS_EXPIRED){
			return 1U;
		}
	}
	return 0U;
}
/* Helper(s) to reset history */
void modbusResetHistoryConnected(MODBUS_INSTANCEDATA_T * const instanceVar){
	instanceVar->stateVarConnected=Idle;
}
void modbusResetHistoryReceiving(MODBUS_INSTANCEDATA_T * const instanceVar){
	instanceVar->stateVarReceiving=Header;
}

/* Helper(s) to find out if the machine is in a certain state */

uint8_t modbusIsInBody(const MODBUS_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarReceiving == Body) && (instanceVar->stateVarConnected == Receiving) && (instanceVar->stateVar == Connected)) ? (1U) : (0U));
}

uint8_t modbusIsInConnected(const MODBUS_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Connected) ? (1U) : (0U));
}

uint8_t modbusIsInDisconnected(const MODBUS_INSTANCEDATA_T * const instanceVar) {
	return ((instanceVar->stateVar == Disconnected) ? (1U) : (0U));
}

uint8_t modbusIsInHeader(const MODBUS_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarReceiving == Header) && (instanceVar->stateVarConnected == Receiving) && (instanceVar->stateVar == Connected)) ? (1U) : (0U));
}

uint8_t modbusIsInIdle(const MODBUS_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == Idle) && (instanceVar->stateVar == Connected)) ? (1U) : (0U));
}

uint8_t modbusIsInReceiving(const MODBUS_INSTANCEDATA_T * const instanceVar) {
	return (((instanceVar->stateVarConnected == Receiving) && (instanceVar->stateVar == Connected)) ? (1U) : (0U));
}


/* Helper to get id of innermost active state */
MODBUS_STATES_T modbusGetInnermostActiveState(const MODBUS_INSTANCEDATA_T * const instanceVar) {
    	MODBUS_STATES_T innermost;

	if(modbusIsInHeader(instanceVar) == 1U) {
    		innermost = Header;
	} else if(modbusIsInBody(instanceVar) == 1U) {
    		innermost = Body;
	} else if(modbusIsInIdle(instanceVar) == 1U) {
    		innermost = Idle;
	} else if(modbusIsInDisconnected(instanceVar) == 1U) {
    		innermost = Disconnected;
	} else {
    		innermost = __MODBUS_LAST_STATE__;
	}
	return innermost;
}

/* Helper to get the innermost active state of each active region */
uint8_t modbusGetInnermostActiveStates(const MODBUS_INSTANCEDATA_T * const instanceVar, MODBUS_STATES_T * const states, uint8_t max) {
	uint8_t n = 0U;
	if((n < max) && (modbusIsInBody(instanceVar) == 1U)) {
		states[n] = Body;
		n++;
	}
	if((n < max) && (modbusIsInDisconnected(instanceVar) == 1U)) {
		states[n] = Disconnected;
		n++;
	}
	if((n < max) && (modbusIsInHeader(instanceVar) == 1U)) {
		states[n] = Header;
		n++;
	}
	if((n < max) && (modbusIsInIdle(instanceVar) == 1U)) {
		states[n] = Idle;
		n++;
	}
	return n;
}


