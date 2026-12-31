/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually */
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */




#ifndef OPCUA_DBG_H
#define OPCUA_DBG_H

/* State names */
const char opcua_states[]=
	"Connected\0Disconnected\0Open\0Ready\0WaitForHello\0WaitForOpen\0__OPCUA_LAST_STATE__\0";


/* State values */
const unsigned short opcua_state_values[]={
	Connected,Disconnected,Open,Ready,WaitForHello,WaitForOpen,__OPCUA_LAST_STATE__
};


#define InnermostStates "Disconnected,Ready,WaitForHello,WaitForOpen;"
const unsigned short opcua_state_idx[]={
	0,10,23,28,34,47,59,80};

#define OPCUA_EVENT_START 0


/* Event names */
const char opcua_events[]=
	"evClose\0evClosed\0evConnected\0evDisplaced\0evHello\0evInvalid\0evMessage\0evOpen\0NO_MSG\0";


/* Event values */
const unsigned short opcua_event_values[]={
	evClose,evClosed,evConnected,evDisplaced,evHello,evInvalid,evMessage,evOpen,OPCUA_NO_MSG
};


/* Helper to map event enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short opcua_map_event_enum(unsigned short evt){
	unsigned short i;
	for(i=0; i<8;i++){
		if(opcua_event_values[i]==evt) return i;
	}
	return 8; /* should never be reached */
}


/* Helper to map state enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short opcua_map_state_enum(unsigned short state){
	unsigned short i;
	for(i=0; i<6;i++){
		if(opcua_state_values[i]==state) return i;
	}
	return 6; /* should never be reached */
}



const unsigned short opcua_evt_idx[]={
	0,8,17,29,41,49,59,69,76
};

const char* opcuaGetNameByState(unsigned short state){
	unsigned short idx = opcua_map_state_enum(state);
	return opcua_states+opcua_state_idx[idx];
}

const char* opcuaGetNameByEvent(OPCUA_EVENT_T evt){
	unsigned short idx = opcua_map_event_enum((unsigned short)evt);
	return opcua_events+opcua_evt_idx[idx];
}


#endif // OPCUA_DBG_H
