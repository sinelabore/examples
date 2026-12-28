/* A Modbus TCP server - a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/modbus modbus.xml   */
/* This file is generated from modbus_trace - do not edit manually  */
/* Generated on: 8.6.1 */ 


#ifndef MODBUS_TRACE_H
#define MODBUS_TRACE_H

#include <stdint.h> 

/*Simulation strings which can be sent to the state-machine statediagram.simulator via UDP */
/*or to print which event triggered a state change in trace code.  */
#define MODBUS_TRACE_EVENT_LEN (8U)

extern const char* const modbusTraceEvents[MODBUS_TRACE_EVENT_LEN];
void modbusTraceEvent(uint16_t inst_id, uint16_t evt);

/*The way through the activities: where one starts, the branches it takes, where it ends */
#define MODBUS_TRACE_ACTIVITY_LEN (61U)
extern const char* const modbusTraceActivities[MODBUS_TRACE_ACTIVITY_LEN];
void modbusTraceActivity(uint16_t inst_id, uint16_t id);


#endif // MODBUS_TRACE_H
