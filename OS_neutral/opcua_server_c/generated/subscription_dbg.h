/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually */
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */




#ifndef SUBSCRIPTION_DBG_H
#define SUBSCRIPTION_DBG_H

/* State names */
const char subscription_states[]=
	"Closed\0Expired\0KeepAlive\0Late\0Normal\0Running\0__SUBSCRIPTION_LAST_STATE__\0";


/* State values */
const unsigned short subscription_state_values[]={
	Closed,Expired,KeepAlive,Late,Normal,Running,__SUBSCRIPTION_LAST_STATE__
};


#define InnermostStates "Closed,Expired,KeepAlive,Late,Normal;"
const unsigned short subscription_state_idx[]={
	0,7,15,25,30,37,45,73};

#define SUBSCRIPTION_EVENT_START 0


/* Event names */
const char subscription_events[]=
	"evModify\0evPublish\0evStart\0evStop\0NO_MSG\0";


/* Event values */
const unsigned short subscription_event_values[]={
	evModify,evPublish,evStart,evStop,SUBSCRIPTION_NO_MSG
};


/* Helper to map event enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short subscription_map_event_enum(unsigned short evt){
	unsigned short i;
	for(i=0; i<4;i++){
		if(subscription_event_values[i]==evt) return i;
	}
	return 4; /* should never be reached */
}


/* Helper to map state enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short subscription_map_state_enum(unsigned short state){
	unsigned short i;
	for(i=0; i<6;i++){
		if(subscription_state_values[i]==state) return i;
	}
	return 6; /* should never be reached */
}



const unsigned short subscription_evt_idx[]={
	0,9,19,27,34
};

const char* subscriptionGetNameByState(unsigned short state){
	unsigned short idx = subscription_map_state_enum(state);
	return subscription_states+subscription_state_idx[idx];
}

const char* subscriptionGetNameByEvent(SUBSCRIPTION_EVENT_T evt){
	unsigned short idx = subscription_map_event_enum((unsigned short)evt);
	return subscription_events+subscription_evt_idx[idx];
}


#endif // SUBSCRIPTION_DBG_H
