/*
 * The bytes of a Modbus TCP telegram (ADU: application data unit).
 *
 *   0..1  transaction id    chosen by the client, returned unchanged
 *   2..3  protocol id       0 for Modbus
 *   4..5  length            the number of bytes that follow
 *   6     unit id           returned unchanged
 *   7     function code     here the PDU begins, at most 253 bytes
 *   8..   data
 *
 * Bytes 0 to 6 are the MBAP header. Every 16-bit value has its high byte first.
 */
#ifndef ADU_H
#define ADU_H

#include <stdint.h>

#define ADU_MAX 260U

typedef struct {
    uint8_t bytes[ADU_MAX];
    uint16_t count;             /* used by the put functions: where the next byte goes */
} ADU_T;

/* The 16-bit value that starts at byte `at`. */
uint16_t getU16(const ADU_T *adu, uint16_t at);

/* Append a value. A value that does not fit is dropped; no reply of the server is that long. */
void putU8(ADU_T *adu, uint8_t value);
void putU16(ADU_T *adu, uint16_t value);

/* Writes the MBAP header of `reply`, whose PDU is complete, as an answer to `request`. */
void putHeader(ADU_T *reply, const ADU_T *request);

#endif
