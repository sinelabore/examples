#include "registers.h"
#include "modbus_ext.h"
#include "modbus.h"             /* REGISTER_COUNT and the other sizes, defines of the model */

static uint16_t registers[REGISTER_COUNT];
static uint16_t inputRegisters[INPUT_REGISTER_COUNT];

/* Eight to a byte, address 0 in bit 0 of the first byte. */
#define BYTES_FOR(bits) (((bits) + 7U) / 8U)
static uint8_t coils[BYTES_FOR(COIL_COUNT)];
static uint8_t discreteInputs[BYTES_FOR(DISCRETE_INPUT_COUNT)];

static bool getBit(const uint8_t *bytes, uint16_t at) {
    return ((bytes[at / 8U] >> (at % 8U)) & 1U) != 0U;
}

static void setBit(uint8_t *bytes, uint16_t at, bool on) {
    uint8_t mask = (uint8_t)(1U << (at % 8U));
    if (on) {
        bytes[at / 8U] = (uint8_t)(bytes[at / 8U] | mask);
    } else {
        bytes[at / 8U] = (uint8_t)(bytes[at / 8U] & ~mask);
    }
}

/* Values one can recognise: holding register 5 holds 1005, and every third coil is on. */
void registersInit(void) {
    for (uint16_t i = 0U; i < REGISTER_COUNT; i++) {
        registers[i] = (uint16_t)(1000U + i);
    }
    for (uint16_t i = 0U; i < INPUT_REGISTER_COUNT; i++) {
        inputRegisters[i] = 0U;
    }
    for (uint16_t i = 0U; i < COIL_COUNT; i++) {
        setBit(coils, i, i % 3U == 0U);
    }
    for (uint16_t i = 0U; i < DISCRETE_INPUT_COUNT; i++) {
        setBit(discreteInputs, i, false);
    }
}

uint16_t readRegister(uint16_t address) {
    return registers[address];
}

void storeRegister(uint16_t address, uint16_t value) {
    registers[address] = value;
}

uint16_t readInputRegister(uint16_t address) {
    return inputRegisters[address];
}

void updateInputRegister(uint16_t address, uint16_t value) {
    inputRegisters[address] = value;
}

bool readCoil(uint16_t address) {
    return getBit(coils, address);
}

void storeCoil(uint16_t address, bool on) {
    setBit(coils, address, on);
}

bool readDiscreteInput(uint16_t address) {
    return getBit(discreteInputs, address);
}

void updateDiscreteInput(uint16_t address, bool on) {
    setBit(discreteInputs, address, on);
}
