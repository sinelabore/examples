/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually  */
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */




#ifndef OPCUA_EXT_H
#define OPCUA_EXT_H

/*Events which can be sent to the state-machine  */
typedef enum
{
	evClose=0U,
	evClosed,
	evConnected,
	evDisplaced,
	evHello,
	evInvalid,
	evMessage,
	evOpen,
	OPCUA_NO_MSG
} OPCUA_EVENT_T;


#endif // OPCUA_EXT_H
