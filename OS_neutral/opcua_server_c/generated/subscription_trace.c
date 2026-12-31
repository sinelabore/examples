/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from subscription_trace - do not edit manually  */
/* Generated on: 8.7 */ 


#include "subscription_trace.h"

const char* const subscriptionTraceEvents[SUBSCRIPTION_TRACE_EVENT_LEN] = {
	"evStart",
	"evPublish",
	"evStop",
	"evModify",
	"publishingTimer: after()->NormalDue[requested && hasNews(instanceVar)]",
	"publishingTimer: after()->NormalDue[requested && !messageSent && !hasNews(instanceVar)]",
	"publishingTimer: after()->NormalDue[!requested && (!messageSent || hasNews(instanceVar))]",
	"publishingTimer: after()->NormalDue[else]",
	"publishingTimer: after()->LateDue[lifetimeLeft == 0U]",
	"publishingTimer: after()->LateDue[else]",
	"publishingTimer: after()->KeepAliveDue[lifetimeLeft == 0U]",
	"publishingTimer: after()->KeepAliveDue[lifetimeLeft > 0U && requested && hasNews(instanceVar)]",
	"publishingTimer: after()->KeepAliveDue[lifetimeLeft > 0U && !hasNews(instanceVar) && keepAliveLeft > 1U]",
	"publishingTimer: after()->KeepAliveDue[lifetimeLeft > 0U && requested && !hasNews(instanceVar) && keepAliveLeft <= 1U]",
	"publishingTimer: after()->KeepAliveDue[else]",
	"evPublish[more && hasNews(instanceVar)]",
	"evPublish[hasNews(instanceVar)]",
	"evPublish[!hasNews(instanceVar)]",
	"__INIT__"
};

const char* const subscriptionTraceActivities[SUBSCRIPTION_TRACE_ACTIVITY_LEN] = {
	"startCycle",
	"startCycle: is one waiting?[requested]",
	"startCycle: is one waiting?[else]",
	"startCycle: end",
	"sampleItems",
	"sampleItems: is there one?[item == NULL]",
	"sampleItems: is there one?[else]",
	"sampleItems: another one than the last?[changed]",
	"sampleItems: another one than the last?[else]",
	"sampleItems: end",
	"sendValues",
	"sendValues: as many as wanted?[most != 0U && count == most]",
	"sendValues: as many as wanted?[else]",
	"sendValues: is there one?[item == NULL]",
	"sendValues: is there one?[else]",
	"sendValues: did it fit?[written]",
	"sendValues: did it fit?[else]",
	"sendValues: end"
};
