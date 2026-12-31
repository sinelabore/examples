/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from session_trace - do not edit manually  */
/* Generated on: 8.7 */ 


#include "session_trace.h"

const char* const sessionTraceEvents[SESSION_TRACE_EVENT_LEN] = {
	"evCreate",
	"evDiscard",
	"after(timeout ms)",
	"evActivate[asking == channel]",
	"evRequest[asking == channel]",
	"evCloseSession[asking == channel]",
	"evActivate[asking == channel || login == user]",
	"evActivate[asking != channel && login != user]",
	"__INIT__"
};

const char* const sessionTraceActivities[SESSION_TRACE_ACTIVITY_LEN] = {
	"servePublish",
	"servePublish: another request?[requests.count > 0U]",
	"servePublish: another request?[else]",
	"servePublish: anybody?[next != NULL]",
	"servePublish: anybody?[else]",
	"servePublish: any subscription at all?[!hasSubscription(token)]",
	"servePublish: any subscription at all?[else]",
	"servePublish: end"
};
