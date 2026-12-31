/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually */
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */




#ifndef SESSION_DBG_H
#define SESSION_DBG_H

/* State names */
const char session_states[]=
	"Active\0Created\0Free\0__SESSION_LAST_STATE__\0";


/* State values */
const unsigned short session_state_values[]={
	Active,Created,Free,__SESSION_LAST_STATE__
};


#define InnermostStates "Active,Created,Free;"
const unsigned short session_state_idx[]={
	0,7,15,20,43};

#define SESSION_EVENT_START 0


/* Event names */
const char session_events[]=
	"evActivate\0evCloseSession\0evCreate\0evDiscard\0evRequest\0NO_MSG\0";


/* Event values */
const unsigned short session_event_values[]={
	evActivate,evCloseSession,evCreate,evDiscard,evRequest,SESSION_NO_MSG
};


/* Helper to map event enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short session_map_event_enum(unsigned short evt){
	unsigned short i;
	for(i=0; i<5;i++){
		if(session_event_values[i]==evt) return i;
	}
	return 5; /* should never be reached */
}


/* Helper to map state enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short session_map_state_enum(unsigned short state){
	unsigned short i;
	for(i=0; i<3;i++){
		if(session_state_values[i]==state) return i;
	}
	return 3; /* should never be reached */
}



const unsigned short session_evt_idx[]={
	0,11,26,35,45,55
};

const char* sessionGetNameByState(unsigned short state){
	unsigned short idx = session_map_state_enum(state);
	return session_states+session_state_idx[idx];
}

const char* sessionGetNameByEvent(SESSION_EVENT_T evt){
	unsigned short idx = session_map_event_enum((unsigned short)evt);
	return session_events+session_evt_idx[idx];
}


#endif // SESSION_DBG_H
