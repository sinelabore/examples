/* A Modbus TCP server - a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/modbus modbus.xml   */
/* This file is generated from modbus.xml - do not edit manually  */
/* Generated on: Sun Dec 27 14:23:00 CET 2026 / 8.6.1 */




#ifndef MODBUS_EXT_H
#define MODBUS_EXT_H

/*Events which can be sent to the state-machine  */
typedef enum
{
	evClosed=0U,
	evConnected,
	evData,
	MODBUS_NO_MSG
} MODBUS_EVENT_T;


#endif // MODBUS_EXT_H
