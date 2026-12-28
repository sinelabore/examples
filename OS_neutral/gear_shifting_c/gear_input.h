/*
 * The argument of the state machine function: the event, and the speed the
 * machine chooses the gear from. The guards of gear_shifting.xml read it as
 * userData->speed. Named in codegen.cfg (HsmFunctionUserDefinedEventParameter).
 */
#ifndef GEAR_INPUT_H
#define GEAR_INPUT_H

#include <stdint.h>
#include "gear_shifting_ext.h"

typedef struct {
    GEAR_SHIFTING_EVENT_T msg;   /* the event; GEAR_SHIFTING_NO_MSG for a cyclic call */
    uint32_t speed;              /* km/h */
} GEAR_SHIFTING_INPUT_T;

#endif
