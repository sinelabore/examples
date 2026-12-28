#include "adu.h"

uint16_t getU16(const ADU_T *adu, uint16_t at) {
    return (uint16_t)(((uint16_t)adu->bytes[at] << 8) | adu->bytes[at + 1U]);
}

void putU8(ADU_T *adu, uint8_t value) {
    if (adu->count < ADU_MAX) {
        adu->bytes[adu->count] = value;
        adu->count++;
    }
}

void putU16(ADU_T *adu, uint16_t value) {
    putU8(adu, (uint8_t)(value >> 8));
    putU8(adu, (uint8_t)(value & 0xFFU));
}

void putHeader(ADU_T *reply, const ADU_T *request) {
    uint16_t end = reply->count;
    reply->count = 0U;
    putU16(reply, getU16(request, 0U));         /* transaction id */
    putU16(reply, 0U);                          /* protocol id */
    putU16(reply, (uint16_t)(end - 6U));        /* length: what follows it */
    putU8(reply, request->bytes[6]);            /* unit id */
    reply->count = end;
}
