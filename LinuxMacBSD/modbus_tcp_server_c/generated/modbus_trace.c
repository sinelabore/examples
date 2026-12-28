/* A Modbus TCP server - a SinelaboreRT example */

/* Command line options: -Trace -p ssc -l cx -o ../generated/modbus modbus.xml   */
/* This file is generated from modbus_trace - do not edit manually  */
/* Generated on: 8.6.1 */ 


#include "modbus_trace.h"

const char* const modbusTraceEvents[MODBUS_TRACE_EVENT_LEN] = {
	"evConnected",
	"evClosed",
	"evData",
	"after(2s)",
	"evData[received == wanted]->CheckHeader[protocolId == 0U && length >= 2U && length <= LENGTH_MAX]",
	"evData[received == wanted]->CheckHeader[else]",
	"evData[received == wanted]",
	"__INIT__"
};

const char* const modbusTraceActivities[MODBUS_TRACE_ACTIVITY_LEN] = {
	"handleRequest",
	"handleRequest: which function?[functionCode == 1U]",
	"handleRequest: which function?[functionCode == 2U]",
	"handleRequest: which function?[functionCode == 3U]",
	"handleRequest: which function?[functionCode == 4U]",
	"handleRequest: which function?[functionCode == 5U]",
	"handleRequest: which function?[functionCode == 6U]",
	"handleRequest: which function?[functionCode == 15U]",
	"handleRequest: which function?[functionCode == 16U]",
	"handleRequest: which function?[else]",
	"handleRequest: done?[problem != NoProblem]",
	"handleRequest: done?[else]",
	"handleRequest: end",
	"readRegisters",
	"readRegisters: valid?[length != 6U || quantity < 1U || quantity > 125U]",
	"readRegisters: valid?[else]",
	"readRegisters: in range?[address + quantity > count]",
	"readRegisters: in range?[else]",
	"readRegisters: more?[i < quantity]",
	"readRegisters: more?[else]",
	"readRegisters: end",
	"writeRegister",
	"writeRegister: valid?[length != 6U]",
	"writeRegister: valid?[else]",
	"writeRegister: in range?[address >= REGISTER_COUNT]",
	"writeRegister: in range?[else]",
	"writeRegister: end",
	"writeRegisters",
	"writeRegisters: valid?[quantity < 1U || quantity > 123U || length != 7U + 2U * quantity || byteCount != 2U * quantity]",
	"writeRegisters: valid?[else]",
	"writeRegisters: in range?[address + quantity > REGISTER_COUNT]",
	"writeRegisters: in range?[else]",
	"writeRegisters: more?[i < quantity]",
	"writeRegisters: more?[else]",
	"writeRegisters: end",
	"readBits",
	"readBits: valid?[length != 6U || quantity < 1U || quantity > 2000U]",
	"readBits: valid?[else]",
	"readBits: in range?[address + quantity > count]",
	"readBits: in range?[else]",
	"readBits: more?[i < quantity]",
	"readBits: more?[else]",
	"readBits: is it on?[on]",
	"readBits: is it on?[else]",
	"readBits: byte complete?[i % 8U == 0U || i == quantity]",
	"readBits: byte complete?[else]",
	"readBits: end",
	"writeCoil",
	"writeCoil: valid?[length != 6U || (value != COIL_ON && value != COIL_OFF)]",
	"writeCoil: valid?[else]",
	"writeCoil: in range?[address >= COIL_COUNT]",
	"writeCoil: in range?[else]",
	"writeCoil: end",
	"writeCoils",
	"writeCoils: valid?[quantity < 1U || quantity > 1968U || byteCount != (quantity + 7U) / 8U || length != 7U + byteCount]",
	"writeCoils: valid?[else]",
	"writeCoils: in range?[address + quantity > COIL_COUNT]",
	"writeCoils: in range?[else]",
	"writeCoils: more?[i < quantity]",
	"writeCoils: more?[else]",
	"writeCoils: end"
};
