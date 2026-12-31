/* An OPC UA server, a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/ opcua_server.xml   */
/* This file is generated from opcua_server.xml - do not edit manually  */
/* Generated on: Thu Dec 31 07:51:23 CET 2026 / 8.7 */




#ifndef SUBSCRIPTION_EXT_H
#define SUBSCRIPTION_EXT_H

/*Events which can be sent to the state-machine  */
typedef enum
{
	evModify=0U,
	evPublish,
	evStart,
	evStop,
	SUBSCRIPTION_NO_MSG
} SUBSCRIPTION_EVENT_T;


#endif // SUBSCRIPTION_EXT_H
