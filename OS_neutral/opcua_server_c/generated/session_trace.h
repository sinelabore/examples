/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from session_trace - do not edit manually  */
/* Generated on: 8.7 */ 


#ifndef SESSION_TRACE_H
#define SESSION_TRACE_H

#include <stdint.h> 

/*Simulation strings which can be sent to the state-machine statediagram.simulator via UDP */
/*or to print which event triggered a state change in trace code.  */
#define SESSION_TRACE_EVENT_LEN (9U)

extern const char* const sessionTraceEvents[SESSION_TRACE_EVENT_LEN];
void sessionTraceEvent(uint16_t inst_id, uint16_t evt);

/*The way through the activities: where one starts, the branches it takes, where it ends */
#define SESSION_TRACE_ACTIVITY_LEN (8U)
extern const char* const sessionTraceActivities[SESSION_TRACE_ACTIVITY_LEN];
void sessionTraceActivity(uint16_t inst_id, uint16_t id);


#endif // SESSION_TRACE_H
