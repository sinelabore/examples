/* The TCP connection state machine of RFC 9293 - a SinelaboreRT example */

/* Command line options: -p ssc -l cx -o ../generated/tcp tcp.xml   */
/* This file is generated from tcp.xml - do not edit manually */
/* Generated on: Wed Dec 23 11:25:36 CET 2026 / 8.6.1 */




#ifndef TCP_DBG_H
#define TCP_DBG_H

/* State names */
const char tcp_states[]=
	"CloseWait\0Closed\0Closing\0Connected\0Established\0FinWait1\0FinWait2\0LastAck\0Listen\0Open\0SynRcvd\0SynSent\0TimeWait\0__TCP_LAST_STATE__\0";


/* State values */
const unsigned short tcp_state_values[]={
	CloseWait,Closed,Closing,Connected,Established,FinWait1,FinWait2,LastAck,Listen,Open,SynRcvd,SynSent,TimeWait,__TCP_LAST_STATE__
};


#define InnermostStates "CloseWait,Closed,Closing,Established,FinWait1,FinWait2,LastAck,Listen,SynRcvd,SynSent,TimeWait;"
const unsigned short tcp_state_idx[]={
	0,10,17,25,35,47,56,65,73,80,85,93,101,110,129};

#define TCP_EVENT_START 0


/* Event names */
const char tcp_events[]=
	"evAbort\0evActiveOpen\0evClose\0evPassiveOpen\0evRcvAck\0evRcvAckOfFin\0evRcvAckOfSyn\0evRcvData\0evRcvFin\0evRcvRst\0evRcvSyn\0evRcvSynAck\0evSend\0evSendReady\0NO_MSG\0";


/* Event values */
const unsigned short tcp_event_values[]={
	evAbort,evActiveOpen,evClose,evPassiveOpen,evRcvAck,evRcvAckOfFin,evRcvAckOfSyn,evRcvData,evRcvFin,evRcvRst,evRcvSyn,evRcvSynAck,evSend,evSendReady,TCP_NO_MSG
};


/* Helper to map event enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short tcp_map_event_enum(unsigned short evt){
	unsigned short i;
	for(i=0; i<14;i++){
		if(tcp_event_values[i]==evt) return i;
	}
	return 14; /* should never be reached */
}


/* Helper to map state enum value to an index starting from 0 */
/* Needed if the event enum value is not just 0,1,2,... */
unsigned short tcp_map_state_enum(unsigned short state){
	unsigned short i;
	for(i=0; i<13;i++){
		if(tcp_state_values[i]==state) return i;
	}
	return 13; /* should never be reached */
}



const unsigned short tcp_evt_idx[]={
	0,8,21,29,43,52,66,80,90,99,108,117,129,136,148
};

const char* tcpGetNameByState(unsigned short state){
	unsigned short idx = tcp_map_state_enum(state);
	return tcp_states+tcp_state_idx[idx];
}

const char* tcpGetNameByEvent(TCP_EVENT_T evt){
	unsigned short idx = tcp_map_event_enum((unsigned short)evt);
	return tcp_events+tcp_evt_idx[idx];
}


#endif // TCP_DBG_H
