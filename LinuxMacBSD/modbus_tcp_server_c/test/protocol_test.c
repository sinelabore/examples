/*
 * The generated state machine and its activities without a network: the test hands over the
 * bytes, in pieces of every size, and takes the replies. The clock is the test's own.
 */
#include <stdio.h>
#include <string.h>

#include "modbus_ext.h"
#include "modbus.h"
#include "connection.h"
#include "registers.h"

static MODBUS_INSTANCEDATA_T machines[2];
static MODBUS_INSTANCEDATA_T *machine = &machines[0];      /* the one whose client sends */
static TS_TIMER_T timerTable[2U * MODBUS_TM_COUNT];
static TS_SERVICE_T timers;
static ADU_T replies[4];
static unsigned replyCount;
static uint8_t replyTo;         /* the machine that sent the last reply */
static unsigned closed;
static uint8_t closedBy;
static unsigned checks;
static unsigned failures;
static unsigned eventsSeen[MODBUS_TRACE_EVENT_LEN];             /* how often, from the trace */
static unsigned activitiesSeen[MODBUS_TRACE_ACTIVITY_LEN];

void sendReply(uint8_t id, const ADU_T *reply) {
    if (replyCount < 4U) {
        replies[replyCount] = *reply;
    }
    replyCount++;
    replyTo = id;
}

void closeConnection(uint8_t id) {
    closed++;
    closedBy = id;
}

static void check(int ok, const char *what) {
    checks++;
    if (!ok) {
        failures++;
        printf("FAILED: %s\n", what);
    }
}

void modbusTraceEvent(uint16_t inst_id, uint16_t evt) {
    (void)inst_id;
    if (evt < MODBUS_TRACE_EVENT_LEN) {
        eventsSeen[evt]++;
    } else {
        check(0, "the trace number of a transition");
    }
}

void modbusTraceActivity(uint16_t inst_id, uint16_t id) {
    (void)inst_id;
    if (id < MODBUS_TRACE_ACTIVITY_LEN) {
        activitiesSeen[id]++;
    } else {
        check(0, "the trace number of an activity");
    }
}

/* The trace says what the tests have run: every transition and every branch of the activities. */
static void everythingWasTaken(void) {
    for (size_t i = 0U; i < MODBUS_TRACE_EVENT_LEN; i++) {
        check(eventsSeen[i] > 0U, modbusTraceEvents[i]);
    }
    for (size_t i = 0U; i < MODBUS_TRACE_ACTIVITY_LEN; i++) {
        check(activitiesSeen[i] > 0U, modbusTraceActivities[i]);
    }
}

static void start(void) {
    static const MODBUS_INSTANCEDATA_T fresh = MODBUS_INSTANCEDATA_INIT;
    registersInit();
    tsInit(&timers, timerTable, 2U * MODBUS_TM_COUNT, 0U);
    for (uint8_t i = 0U; i < 2U; i++) {
        machines[i] = fresh;
        modbusInitMachine(&machines[i], i);
        machines[i].timerService = &timers;
    }
    machine = &machines[0];
    replyCount = 0U;
    closed = 0U;
    modbus(machine, evConnected);
}

static void timeIs(TS_TICKS_T ms) {
    TS_TIMEOUT_T expired[2U * MODBUS_TM_COUNT];
    uint16_t n = tsPoll(&timers, ms, expired, 2U * MODBUS_TM_COUNT);
    for (size_t m = 0U; m < 2U; m++) {
        for (uint16_t i = 0U; i < n; i++) {
            if (expired[i].machine == &machines[m]) {
                modbusSetTimeout(&machines[m], expired[i].timerId);
            }
        }
        modbus(&machines[m], MODBUS_NO_MSG);
    }
}

/* The bytes arrive `piece` at a time; as main.c does, no more is taken than the machine wants. */
static void arrive(const uint8_t *bytes, size_t count, size_t piece) {
    size_t at = 0U;
    while (at < count && modbusIsInConnected(machine)) {
        size_t there = count - at < piece ? count - at : piece;
        while (there > 0U && modbusIsInConnected(machine)) {
            size_t n = (size_t)(machine->wanted - machine->received);
            n = n < there ? n : there;
            check(n > 0U && machine->received + n <= ADU_MAX, "the machine wants bytes, and no more than fit");
            memcpy(machine->request.bytes + machine->received, bytes + at, n);
            machine->received = (uint16_t)(machine->received + n);
            modbus(machine, evData);
            at += n;
            there -= n;
        }
    }
}

/* One request, in pieces of every size, gives this reply. */
static void expect(const char *what, const uint8_t *request, size_t length, const uint8_t *reply, size_t replyLength) {
    for (size_t piece = 1U; piece <= length; piece++) {
        start();
        arrive(request, length, piece);
        check(replyCount == 1U && replies[0].count == replyLength
                && memcmp(replies[0].bytes, reply, replyLength) == 0, what);
        check(modbusIsInIdle(machine) && closed == 0U, "waits for the next request");
    }
}

#define EXPECT(what, request, reply) expect(what, request, sizeof request, reply, sizeof reply)

/* a request of 12 bytes: function, address, and quantity or value */
#define REQUEST(fc, a, b) { 0x12, 0x34, 0, 0, 0, 6, 9, fc, (a) >> 8, (a) & 0xFF, (b) >> 8, (b) & 0xFF }
#define EXCEPTION(fc, code) { 0x12, 0x34, 0, 0, 0, 3, 9, (fc) | 0x80, code }

static void requests(void) {
    static const uint8_t read2[] = REQUEST(3, 5, 2);
    static const uint8_t read2Reply[] = { 0x12, 0x34, 0, 0, 0, 7, 9, 3, 4, 1005 >> 8, 1005 & 0xFF, 1006 >> 8, 1006 & 0xFF };
    EXPECT("read two registers", read2, read2Reply);

    static const uint8_t noneWanted[] = REQUEST(3, 0, 0), tooMany[] = REQUEST(3, 0, 126);
    static const uint8_t illegalValue3[] = EXCEPTION(3, 3), illegalAddress3[] = EXCEPTION(3, 2);
    EXPECT("read no register", noneWanted, illegalValue3);
    EXPECT("read 126 registers", tooMany, illegalValue3);
    static const uint8_t last[] = REQUEST(3, 99, 1), behind[] = REQUEST(3, 99, 2), far[] = REQUEST(3, 0xFFFF, 1);
    static const uint8_t lastReply[] = { 0x12, 0x34, 0, 0, 0, 5, 9, 3, 2, 1099 >> 8, 1099 & 0xFF };
    EXPECT("read the last register", last, lastReply);
    EXPECT("read past the last register", behind, illegalAddress3);
    EXPECT("read at the last address there is", far, illegalAddress3);

    /* input registers: their own addresses, and nobody writes them */
    static const uint8_t input[] = REQUEST(4, 0, 2), inputBehind[] = REQUEST(4, 1, 2), noInput[] = REQUEST(4, 0, 0);
    static const uint8_t inputReply[] = { 0x12, 0x34, 0, 0, 0, 7, 9, 4, 4, 0, 0, 0, 0 };
    static const uint8_t illegalValue4[] = EXCEPTION(4, 3), illegalAddress4[] = EXCEPTION(4, 2);
    EXPECT("read the input registers", input, inputReply);
    EXPECT("read past the last input register", inputBehind, illegalAddress4);
    EXPECT("read no input register", noInput, illegalValue4);
    start();
    updateInputRegister(1U, 0xBEEFU);
    arrive(input, sizeof input, sizeof input);
    check(replies[0].bytes[11] == 0xBEU && replies[0].bytes[12] == 0xEFU, "an input register has its own value");
    check(readRegister(1U) == 1001U, "the holding register of that address is another one");

    static const uint8_t write[] = REQUEST(6, 7, 0xABCD), writeBehind[] = REQUEST(6, 100, 1);
    static const uint8_t wrongLength6[] = { 0x12, 0x34, 0, 0, 0, 5, 9, 6, 0, 5, 0 };
    static const uint8_t illegalValue6[] = EXCEPTION(6, 3), illegalAddress6[] = EXCEPTION(6, 2);
    EXPECT("write a register with half a value", wrongLength6, illegalValue6);
    EXPECT("write a register", write, write);
    check(readRegister(7U) == 0xABCDU, "the register is written");
    EXPECT("write past the last register", writeBehind, illegalAddress6);

    static const uint8_t writeTwo[] = { 0x12, 0x34, 0, 0, 0, 11, 9, 16, 0, 98, 0, 2, 4, 0x11, 0x22, 0x33, 0x44 };
    static const uint8_t writeTwoReply[] = { 0x12, 0x34, 0, 0, 0, 6, 9, 16, 0, 98, 0, 2 };
    EXPECT("write two registers", writeTwo, writeTwoReply);
    check(readRegister(98U) == 0x1122U && readRegister(99U) == 0x3344U, "both registers are written");
    static const uint8_t wrongCount[] = { 0x12, 0x34, 0, 0, 0, 11, 9, 16, 0, 98, 0, 2, 3, 0x11, 0x22, 0x33, 0x44 };
    static const uint8_t illegalValue16[] = EXCEPTION(16, 3), illegalAddress16[] = EXCEPTION(16, 2);
    EXPECT("a wrong byte count", wrongCount, illegalValue16);
    check(readRegister(98U) == 1098U, "nothing is written");
    static const uint8_t writeBehindTwo[] = { 0x12, 0x34, 0, 0, 0, 11, 9, 16, 0, 99, 0, 2, 4, 0x11, 0x22, 0x33, 0x44 };
    EXPECT("write two registers past the last one", writeBehindTwo, illegalAddress16);
    check(readRegister(99U) == 1099U, "nothing is written");

    /* coils: every third one is on. Coil 5 is bit 0 of the first byte, whatever its address is */
    static const uint8_t coils12[] = REQUEST(1, 5, 12), coils8[] = REQUEST(1, 3, 8), coil99[] = REQUEST(1, 99, 1);
    static const uint8_t coils12Reply[] = { 0x12, 0x34, 0, 0, 0, 5, 9, 1, 2, 0x92, 0x04 };
    static const uint8_t coils8Reply[] = { 0x12, 0x34, 0, 0, 0, 4, 9, 1, 1, 0x49 };
    static const uint8_t coil99Reply[] = { 0x12, 0x34, 0, 0, 0, 4, 9, 1, 1, 0x01 };
    EXPECT("read 12 coils across a byte", coils12, coils12Reply);
    EXPECT("read 8 coils, one full byte", coils8, coils8Reply);
    EXPECT("read the last coil", coil99, coil99Reply);
    static const uint8_t noCoil[] = REQUEST(1, 0, 0), coils2001[] = REQUEST(1, 0, 2001), coils2000[] = REQUEST(1, 0, 2000);
    static const uint8_t coilsBehind[] = REQUEST(1, 99, 2);
    static const uint8_t illegalValue1[] = EXCEPTION(1, 3), illegalAddress1[] = EXCEPTION(1, 2);
    EXPECT("read no coil", noCoil, illegalValue1);
    EXPECT("read 2001 coils", coils2001, illegalValue1);
    EXPECT("2000 coils are allowed, but there are only 100", coils2000, illegalAddress1);
    EXPECT("read past the last coil", coilsBehind, illegalAddress1);

    /* any part of the coils, compared one by one */
    for (uint16_t from = 0U; from < COIL_COUNT; from++) {
        for (uint16_t n = 1U; from + n <= COIL_COUNT; n++) {
            const uint8_t part[] = REQUEST(1, from, n);
            start();
            arrive(part, sizeof part, sizeof part);
            const uint8_t *data = replies[0].bytes + 9;
            unsigned bytes = (n + 7U) / 8U;
            int same = replyCount == 1U && replies[0].count == 9U + bytes && replies[0].bytes[8] == bytes;
            for (unsigned bit = 0U; bit < 8U * bytes; bit++) {
                int on = (data[bit / 8U] >> (bit % 8U)) & 1;
                same = same && on == (bit < n && (from + bit) % 3U == 0U);
            }
            check(same, "a part of the coils, the unused bits 0");
        }
    }

    static const uint8_t discrete[] = REQUEST(2, 0, 2), discreteBehind[] = REQUEST(2, 1, 2), noDiscrete[] = REQUEST(2, 0, 0);
    static const uint8_t discreteReply[] = { 0x12, 0x34, 0, 0, 0, 4, 9, 2, 1, 0 };
    static const uint8_t illegalValue2[] = EXCEPTION(2, 3), illegalAddress2[] = EXCEPTION(2, 2);
    EXPECT("read the discrete inputs", discrete, discreteReply);
    EXPECT("read past the last discrete input", discreteBehind, illegalAddress2);
    EXPECT("read no discrete input", noDiscrete, illegalValue2);
    start();
    updateDiscreteInput(1U, true);
    arrive(discrete, sizeof discrete, sizeof discrete);
    check(replies[0].bytes[9] == 0x02U && !readCoil(1U), "a discrete input has its own value");

    static const uint8_t coilOn[] = REQUEST(5, 7, 0xFF00), coilOff[] = REQUEST(5, 6, 0), coilOne[] = REQUEST(5, 6, 1);
    static const uint8_t coilBehind[] = REQUEST(5, 100, 0xFF00);
    static const uint8_t illegalValue5[] = EXCEPTION(5, 3), illegalAddress5[] = EXCEPTION(5, 2);
    EXPECT("switch a coil on", coilOn, coilOn);
    check(readCoil(7U) && readCoil(6U) && !readCoil(8U), "this coil is on, its neighbours are as before");
    EXPECT("switch a coil off", coilOff, coilOff);
    check(!readCoil(6U), "the coil is off");
    EXPECT("only 0xFF00 and 0 are values of a coil", coilOne, illegalValue5);
    check(readCoil(6U), "nothing is written");
    EXPECT("write past the last coil", coilBehind, illegalAddress5);

    /* 10 coils from 19: 1 0 1 1 0 0 1 1, 1 0; the unused bits of the last byte are ignored */
    static const uint8_t writeTen[] = { 0x12, 0x34, 0, 0, 0, 9, 9, 15, 0, 19, 0, 10, 2, 0xCD, 0xFD };
    static const uint8_t writeTenReply[] = { 0x12, 0x34, 0, 0, 0, 6, 9, 15, 0, 19, 0, 10 };
    static const bool ten[] = { true, false, true, true, false, false, true, true, true, false };
    EXPECT("write ten coils", writeTen, writeTenReply);
    for (uint16_t i = 0U; i < 10U; i++) {
        check(readCoil(19U + i) == ten[i], "each of the ten coils is written");
    }
    check(readCoil(18U) && !readCoil(29U), "the coils beside them are as before");
    static const uint8_t wrongBytes[] = { 0x12, 0x34, 0, 0, 0, 9, 9, 15, 0, 19, 0, 10, 1, 0xCD, 0xFD };
    static const uint8_t wrongLength[] = { 0x12, 0x34, 0, 0, 0, 8, 9, 15, 0, 19, 0, 10, 2, 0xCD };
    static const uint8_t tenBehind[] = { 0x12, 0x34, 0, 0, 0, 9, 9, 15, 0, 91, 0, 10, 2, 0xCD, 0x01 };
    static const uint8_t illegalValue15[] = EXCEPTION(15, 3), illegalAddress15[] = EXCEPTION(15, 2);
    EXPECT("a wrong byte count for coils", wrongBytes, illegalValue15);
    EXPECT("coils without all their bytes", wrongLength, illegalValue15);
    check(!readCoil(19U), "nothing is written");
    EXPECT("write ten coils past the last one", tenBehind, illegalAddress15);
    check(!readCoil(91U), "nothing is written");

    static const uint8_t unknown[] = { 0x12, 0x34, 0, 0, 0, 2, 9, 0x2B }, unknownReply[] = EXCEPTION(0x2B, 1);
    EXPECT("an unknown function", unknown, unknownReply);
    static const uint8_t shortRead[] = { 0x12, 0x34, 0, 0, 0, 2, 9, 3 };
    EXPECT("a read request without data", shortRead, illegalValue3);
}

static void severalAtOnce(void) {
    static const uint8_t three[] = { 0, 1, 0, 0, 0, 6, 1, 6, 0, 0, 0, 42, 0, 2, 0, 0, 0, 6, 1, 3, 0, 0, 0, 1,
            0, 3, 0, 0, 0, 2, 1, 99 };
    for (size_t piece = 1U; piece <= sizeof three; piece++) {
        start();
        arrive(three, sizeof three, piece);
        check(replyCount == 3U && replies[0].bytes[1] == 1U && replies[1].bytes[1] == 2U && replies[1].bytes[10] == 42U
                && replies[2].bytes[1] == 3U && replies[2].bytes[7] == (99U | 0x80U), "three requests in one stream");
    }
}

static void badHeaders(void) {
    static const uint8_t headers[][7] = { { 0, 1, 0, 1, 0, 6, 1 }, { 0, 1, 0, 0, 0, 1, 1 }, { 0, 1, 0, 0, 0, 255, 1 },
            { 0, 1, 0, 0, 0xFF, 0xFF, 1 }, { 'G', 'E', 'T', ' ', '/', ' ', 'H' } };
    for (size_t i = 0U; i < sizeof headers / sizeof headers[0]; i++) {
        for (size_t piece = 1U; piece <= 7U; piece++) {
            start();
            arrive(headers[i], 7U, piece);
            check(modbusIsInDisconnected(machine) && closed == 1U && replyCount == 0U, "a bad header closes the connection");
        }
    }
}

static void timeouts(void) {
    static const uint8_t request[] = REQUEST(3, 5, 2);
    for (size_t sent = 1U; sent < sizeof request; sent++) {
        start();
        timeIs(60000U);
        check(modbusIsInIdle(machine), "between two requests a client may take its time");
        arrive(request, sent, 1U);
        timeIs(61999U);
        check(modbusIsInReceiving(machine), "two seconds are not over");
        timeIs(62000U);
        check(modbusIsInDisconnected(machine) && closed == 1U, "an incomplete request closes the connection");
    }
    start();
    arrive(request, sizeof request, 1U);
    timeIs(60000U);
    check(modbusIsInIdle(machine) && closed == 0U, "a complete request stops the timer");
}

static void clientLeaves(void) {
    static const uint8_t request[] = REQUEST(3, 5, 2);
    for (size_t sent = 0U; sent <= sizeof request; sent++) {
        start();
        arrive(request, sent, 1U);
        modbus(machine, evClosed);
        check(modbusIsInDisconnected(machine) && closed == 1U, "the client leaves");
        timeIs(10000U);
        check(closed == 1U, "no timer is left");
        modbus(machine, evConnected);
        replyCount = 0U;
        arrive(request, sizeof request, sizeof request);
        check(replyCount == 1U, "the next client is served");
    }
}

/* Client 0 stops at every place of a request, client 1 is served all the same. */
static void twoClients(void) {
    static const uint8_t slow[] = REQUEST(3, 5, 2), write[] = REQUEST(6, 5, 42);
    for (size_t sent = 1U; sent < sizeof slow; sent++) {
        for (int goesOn = 0; goesOn < 2; goesOn++) {
            start();
            modbus(&machines[1], evConnected);
            arrive(slow, sent, 1U);
            timeIs(1000U);
            machine = &machines[1];
            arrive(write, 5U, 1U);
            check(replyCount == 0U, "two requests, both incomplete");
            arrive(write + 5, sizeof write - 5U, 1U);
            check(replyCount == 1U && replyTo == 1U && memcmp(replies[0].bytes, write, sizeof write) == 0,
                    "client 1 gets its reply");
            arrive(write, 5U, 1U);
            machine = &machines[0];
            if (goesOn != 0) {
                arrive(slow + sent, sizeof slow - sent, 1U);
                check(replyCount == 2U && replyTo == 0U && replies[1].bytes[10] == 42U,
                        "client 0 gets its reply, with the value client 1 has written");
            }
            timeIs(2000U);
            check(goesOn != 0 ? closed == 0U && modbusIsInIdle(&machines[0])
                    : closed == 1U && closedBy == 0U && modbusIsInDisconnected(&machines[0]),
                    "the time of client 0 is over, unless its request is complete");
            check(modbusIsInReceiving(&machines[1]), "client 1 began later and has time left");
            timeIs(3000U);
            check(closedBy == 1U && modbusIsInDisconnected(&machines[1]), "now the time of client 1 is over");
        }
    }
}

int main(void) {
    requests();
    severalAtOnce();
    badHeaders();
    timeouts();
    clientLeaves();
    twoClients();
    everythingWasTaken();
    printf("%u checks, %u failed\n", checks, failures);
    return failures == 0U ? 0 : 1;
}
