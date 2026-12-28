/*
 * The data of the server: replace registers.c with your own.
 *
 *                       16 bits             one bit
 *   a client writes     holding registers   coils
 *   a client only reads input registers     discrete inputs
 *
 * Each of the four kinds has its own addresses from 0. The activities check every address against
 * the size of its kind, REGISTER_COUNT and so on, defines of the model, before they ask.
 */
#ifndef REGISTERS_H
#define REGISTERS_H

#include <stdbool.h>
#include <stdint.h>

void registersInit(void);
uint16_t readRegister(uint16_t address);
void storeRegister(uint16_t address, uint16_t value);

/* The input registers; the values wrap at 65536. */
#define INPUT_UPTIME 0U         /* seconds since the server was started */
#define INPUT_REPLIES 1U        /* replies sent so far */

uint16_t readInputRegister(uint16_t address);
/* Called by the server itself; no Modbus function writes an input register. */
void updateInputRegister(uint16_t address, uint16_t value);

bool readCoil(uint16_t address);
void storeCoil(uint16_t address, bool on);

/* The discrete inputs. */
#define INPUT_BLINK 0U          /* changes every second */
#define INPUT_FEEDBACK 1U       /* follows coil 0, like the contact of a relay */

bool readDiscreteInput(uint16_t address);
/* Called by the server itself; no Modbus function writes a discrete input. */
void updateDiscreteInput(uint16_t address, bool on);

#endif
