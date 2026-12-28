/*
 * Gear shifting: the state machine of gear_shifting.xml chooses one of four
 * gears from the vehicle's speed. The speed is a parameter of the machine
 * function, not data of the machine: each call passes a GEAR_SHIFTING_INPUT_T
 * (gear_input.h) with the event and the current speed.
 *
 * Shifting up is a conditional transition (speed > FIRST2SECOND, ...): the
 * machine takes it in the first call after the speed has passed the limit.
 * Shifting down is checked every GEAR_CH_DELAY: after(GEAR_CH_DELAY ms) leads
 * to a choice that shifts down if the speed is below the limit
 * (SECOND2FIRST, ...), and otherwise goes back into the same gear, which starts
 * the timer again.
 *
 * main() calls the machine cyclically, every CYCLE_MS, and passes the speed
 * of a profile with each call: accelerate, cruise, brake, stop. Time is
 * simulated - a counter, not a clock - so the example runs the same on every
 * operating system and compiler, and in no time at all. On a device the loop
 * waits for its tick at the marked place instead.
 *
 * Each line shows the time, the speed and the gear; a line is printed every
 * second and whenever the gear changes.
 */
#include "gear_shifting_ext.h"
#include "gear_input.h"
#include "gear_shifting.h"
#include "gear_shifting_dbg.h"
#include "timer_service.h"

#include <stdint.h>
#include <stdio.h>

#define CYCLE_MS 100U          /* the loop's period */
#define RUN_MS 40000U          /* how long the profile runs */

static GEAR_SHIFTING_INSTANCEDATA_T gearbox = GEAR_SHIFTING_INSTANCEDATA_INIT;
static TS_TIMER_T timerTable[GEAR_SHIFTING_TM_COUNT];
static TS_SERVICE_T timers;

/* The speed in km/h at time t in ms: up to 60 in 12 s, 6 s at 60, down to 25
   in 3.5 s, 5 s at 25, then down to 0 in 5 s. */
static uint32_t speedAt(uint32_t t)
{
    if (t < 12000U) {
        return t / 200U;                        /* +5 km/h per second */
    }
    if (t < 18000U) {
        return 60U;
    }
    if (t < 21500U) {
        return 60U - (t - 18000U) / 100U;       /* -10 km/h per second */
    }
    if (t < 26500U) {
        return 25U;
    }
    if (t < 31500U) {
        return 25U - (t - 26500U) / 200U;       /* -5 km/h per second */
    }
    return 0U;
}

static const char *gearName(GEAR_SHIFTING_STATES_T gear)
{
    return gear_shiftingGetNameByState((unsigned short)gear);
}

int main(void)
{
    TS_TIMEOUT_T expired[GEAR_SHIFTING_TM_COUNT];
    GEAR_SHIFTING_STATES_T gear;
    GEAR_SHIFTING_STATES_T lastGear = __GEAR_SHIFTING_LAST_STATE__;   /* none yet */
    GEAR_SHIFTING_INPUT_T input = { GEAR_SHIFTING_NO_MSG, 0U };
    uint32_t now = 0U;                          /* ms since start, counted by the loop */
    uint16_t n;
    uint16_t i;

    tsInit(&timers, timerTable, GEAR_SHIFTING_TM_COUNT, now);
    gearbox.timerService = &timers;

    printf("  time   speed  gear\n");
    for (now = 0U; now <= RUN_MS; now += CYCLE_MS) {
        /* a device waits for its tick here */

        /* 1. The input of this cycle. */
        input.msg = GEAR_SHIFTING_NO_MSG;
        input.speed = speedAt(now);

        /* 2. Timeouts: poll the service and hand each one to the machine,
              then let the machine take them in steps without event. */
        n = tsPoll(&timers, now, expired, GEAR_SHIFTING_TM_COUNT);
        for (i = 0U; i < n; i++) {
            if (expired[i].machine == &gearbox) {
                gear_shiftingSetTimeout(&gearbox, expired[i].timerId);
            }
        }
        for (i = 0U; (i < (uint16_t)GEAR_SHIFTING_TM_COUNT) && (gear_shiftingTimeoutPending(&gearbox) != 0U); i++) {
            (void)gear_shifting(&gearbox, &input);
        }

        /* 3. The cyclic call: no event, the conditions are checked. */
        (void)gear_shifting(&gearbox, &input);

        /* 4. Output: every second, and whenever the gear changed. */
        gear = gear_shiftingGetInnermostActiveState(&gearbox);
        if ((now % 1000U == 0U) || (gear != lastGear)) {
            printf("%5u.%u s  %3u km/h  %-6s%s\n", (unsigned)(now / 1000U), (unsigned)((now % 1000U) / 100U),
                   (unsigned)input.speed, gearName(gear),
                   (gear != lastGear && lastGear != __GEAR_SHIFTING_LAST_STATE__) ? "  <- shifted" : "");
            lastGear = gear;
        }
    }
    return 0;
}
