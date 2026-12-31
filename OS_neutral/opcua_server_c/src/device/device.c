/*
 * The device: its variables, how they get their values, and how clients see them.
 * This example is a tank that a pump keeps filled, simulated from the clock. Replace it by yours:
 *
 *   1. declare a variable for each value,
 *   2. fill them in updateDevice(); for a value clients may write, add a function if something has
 *      to happen at once or the value may have to be refused,
 *   3. give each one a line in deviceNodes.
 *
 * nodes.h lists the lines there are. The server checks the table when it starts.
 */
#include "device.h"

#include "connection.h"
#include "ids.h"

/* 1. The variables */
static double level = 20.0;             /* in litres */
static float temperature;               /* in degrees Celsius */
static uint32_t temperatureStatus = Good;
static bool pumpOn;
static uint32_t pumpStarts;
static int16_t rawInputs[4];

static double levelWanted = 50.0;       /* these three are written by clients */
static bool resetStarts;
static char place[32] = "Hall 3";

/* 2. Their values */
void updateDevice(void) {
    static uint32_t last;
    uint32_t t = clockMs();
    double seconds = last != 0U ? (t - last) / 1000.0 : 0.0;
    last = t;
    level += seconds * (pumpOn ? 1.5 : -0.5);   /* it always leaks a little */
    level = level < 0.0 ? 0.0 : level > 100.0 ? 100.0 : level;
    bool on = level < levelWanted - (pumpOn ? 0.0 : 2.0);
    if (on && !pumpOn) {
        pumpStarts++;
    }
    pumpOn = on;
    temperature = 20.0F + (float)(t / 100U % 50U) / 10.0F;
    /* the sensor is broken for two seconds in every minute */
    temperatureStatus = t % 60000U >= 58000U ? BadSensorFailure : Good;
    for (uint32_t i = 0U; i < 4U; i++) {
        rawInputs[i] = (int16_t)(level * 10.0 + i);
    }
}

/* A command: a client writes true, the device does it and sets the variable back. */
static uint32_t onResetStarts(void) {
    if (resetStarts && pumpOn) {
        return BadInvalidState;                 /* not while it is running */
    }
    if (resetStarts) {
        pumpStarts = 0U;
    }
    resetStarts = false;
    return Good;
}

/* 3. The table: id, parent, name, variable */
const NODE_T deviceNodes[] = {
    OBJECT(100, TOP, "Tank", .description = "An example device"),
    PROPERTY(101, 100, "SerialNumber", "4711"),
    VAR_DOUBLE(102, 100, "Level", &level, .unit = UNIT_LITRE, .low = 0, .high = 100, .description = "What is in the tank"),
    SET_DOUBLE(105, 100, "LevelWanted", &levelWanted, .min = 10, .max = 90, .unit = UNIT_LITRE, .low = 10, .high = 90, .description = "10 to 90"),
    VAR_FLOAT(103, 100, "Temperature", &temperature, .status = &temperatureStatus, .unit = UNIT_DEGREE_CELSIUS, .low = 0, .high = 50),
    VAR_INT16(104, 100, "RawInputs", rawInputs, .count = 4, .description = "The analogue inputs as they are"),
    SET_STRING(106, 100, "Place", place),

    OBJECT(200, 100, "Pump"),
    VAR_BOOLEAN(201, 200, "Running", &pumpOn),
    VAR_UINT32(202, 200, "Starts", &pumpStarts, .description = "Since the last reset"),
    SET_BOOLEAN(203, 200, "ResetStarts", &resetStarts, .changed = onResetStarts, .description = "Write true; not while the pump is running"),
};
const uint32_t deviceNodeCount = sizeof deviceNodes / sizeof deviceNodes[0];
