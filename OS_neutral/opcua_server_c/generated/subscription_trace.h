/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from subscription_trace - do not edit manually  */
/* Generated on: 8.7 */ 


#ifndef SUBSCRIPTION_TRACE_H
#define SUBSCRIPTION_TRACE_H

#include <stdint.h> 

/*Simulation strings which can be sent to the state-machine statediagram.simulator via UDP */
/*or to print which event triggered a state change in trace code.  */
#define SUBSCRIPTION_TRACE_EVENT_LEN (19U)

extern const char* const subscriptionTraceEvents[SUBSCRIPTION_TRACE_EVENT_LEN];
void subscriptionTraceEvent(uint16_t inst_id, uint16_t evt);

/*The way through the activities: where one starts, the branches it takes, where it ends */
#define SUBSCRIPTION_TRACE_ACTIVITY_LEN (18U)
extern const char* const subscriptionTraceActivities[SUBSCRIPTION_TRACE_ACTIVITY_LEN];
void subscriptionTraceActivity(uint16_t inst_id, uint16_t id);


#endif // SUBSCRIPTION_TRACE_H
