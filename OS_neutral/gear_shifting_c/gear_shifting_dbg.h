/* (C) Your company *//* Command line options: -p ssc -l cx -o gear_shifting gear_shifting.xml   */
/* This file is generated from gear_shifting.xml - do not edit manually */
/* Generated on: Fri Dec 11 19:13:20 CET 2026 / 8.6 */




#ifndef GEAR_SHIFTING_DBG_H
#define GEAR_SHIFTING_DBG_H

/* State names */
const char gear_shifting_states[]=
	"FIRST\0FORTH\0SECOND\0THIRD\0__GEAR_SHIFTING_LAST_STATE__\0";


/* State values */
const unsigned short gear_shifting_state_values[]={
	FIRST,FORTH,SECOND,THIRD,__GEAR_SHIFTING_LAST_STATE__
};


#define InnermostStates "FIRST,FORTH,SECOND,THIRD;"
const unsigned short gear_shifting_state_idx[]={
	0,6,12,19,25,54};

#define GEAR_SHIFTING_EVENT_START 0


/* Event names */
const char gear_shifting_events[]=
	"NO_MSG\0";


/* Event values */
const unsigned short gear_shifting_event_values[]={
	GEAR_SHIFTING_NO_MSG
};


/* Helper to map event enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short gear_shifting_map_event_enum(unsigned short evt){
	unsigned short i;
	for(i=0; i<0;i++){
		if(gear_shifting_event_values[i]==evt) return i;
	}
	return 0; /* should never be reached */
}


/* Helper to map state enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short gear_shifting_map_state_enum(unsigned short state){
	unsigned short i;
	for(i=0; i<4;i++){
		if(gear_shifting_state_values[i]==state) return i;
	}
	return 4; /* should never be reached */
}



const unsigned short gear_shifting_evt_idx[]={
	0,
};

const char* gear_shiftingGetNameByState(unsigned short state){
	unsigned short idx = gear_shifting_map_state_enum(state);
	return gear_shifting_states+gear_shifting_state_idx[idx];
}

const char* gear_shiftingGetNameByEvent(GEAR_SHIFTING_EVENT_T evt){
	unsigned short idx = gear_shifting_map_event_enum((unsigned short)evt);
	return gear_shifting_events+gear_shifting_evt_idx[idx];
}


#endif // GEAR_SHIFTING_DBG_H
