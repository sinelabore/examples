/* A Modbus TCP server - a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/modbus modbus.xml   */
/* This file is generated from modbus.xml - do not edit manually */
/* Generated on: Sun Dec 27 14:23:00 CET 2026 / 8.6.1 */




#ifndef MODBUS_DBG_H
#define MODBUS_DBG_H

/* State names */
const char modbus_states[]=
	"Body\0Connected\0Disconnected\0Header\0Idle\0Receiving\0__MODBUS_LAST_STATE__\0";


/* State values */
const unsigned short modbus_state_values[]={
	Body,Connected,Disconnected,Header,Idle,Receiving,__MODBUS_LAST_STATE__
};


#define InnermostStates "Body,Disconnected,Header,Idle;"
const unsigned short modbus_state_idx[]={
	0,5,15,28,35,40,50,72};

#define MODBUS_EVENT_START 0


/* Event names */
const char modbus_events[]=
	"evClosed\0evConnected\0evData\0NO_MSG\0";


/* Event values */
const unsigned short modbus_event_values[]={
	evClosed,evConnected,evData,MODBUS_NO_MSG
};


/* Helper to map event enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short modbus_map_event_enum(unsigned short evt){
	unsigned short i;
	for(i=0; i<3;i++){
		if(modbus_event_values[i]==evt) return i;
	}
	return 3; /* should never be reached */
}


/* Helper to map state enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short modbus_map_state_enum(unsigned short state){
	unsigned short i;
	for(i=0; i<6;i++){
		if(modbus_state_values[i]==state) return i;
	}
	return 6; /* should never be reached */
}



const unsigned short modbus_evt_idx[]={
	0,9,21,28
};

const char* modbusGetNameByState(unsigned short state){
	unsigned short idx = modbus_map_state_enum(state);
	return modbus_states+modbus_state_idx[idx];
}

const char* modbusGetNameByEvent(MODBUS_EVENT_T evt){
	unsigned short idx = modbus_map_event_enum((unsigned short)evt);
	return modbus_events+modbus_evt_idx[idx];
}


#endif // MODBUS_DBG_H
