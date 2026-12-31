/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_trace - do not edit manually  */
/* Generated on: 8.7 */ 


#ifndef OPCUA_TRACE_H
#define OPCUA_TRACE_H

#include <stdint.h> 

/*Simulation strings which can be sent to the state-machine statediagram.simulator via UDP */
/*or to print which event triggered a state change in trace code.  */
#define OPCUA_TRACE_EVENT_LEN (23U)

extern const char* const opcuaTraceEvents[OPCUA_TRACE_EVENT_LEN];
void opcuaTraceEvent(uint16_t inst_id, uint16_t evt);

/*The way through the activities: where one starts, the branches it takes, where it ends */
#define OPCUA_TRACE_ACTIVITY_LEN (544U)
extern const char* const opcuaTraceActivities[OPCUA_TRACE_ACTIVITY_LEN];
void opcuaTraceActivity(uint16_t inst_id, uint16_t id);


#endif // OPCUA_TRACE_H
