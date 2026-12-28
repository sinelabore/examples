/*
 * What the state machine asks of the connection to its client; main.c has it, and so has the test.
 * Every client has its own instance of the machine; id is the inst_id of that instance.
 */
#ifndef CONNECTION_H
#define CONNECTION_H

#include <stdint.h>

#include "adu.h"

void sendReply(uint8_t id, const ADU_T *reply);
void closeConnection(uint8_t id);

#endif
