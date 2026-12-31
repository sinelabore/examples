/*
 * Values that clients write.
 */
#ifndef WRITING_H
#define WRITING_H

#include "nodes.h"

/* A DataValue in a request. */
typedef struct {
    uint32_t type;              /* the built-in type; 0: null */
    bool array;
    bool matrix;                /* an array of more than one dimension */
    uint32_t count;             /* elements of the array */
    uint32_t at;                /* where the first element is in the request */
    uint32_t status;
    uint64_t time;              /* of the source; 0: none */
    bool extra;                 /* it has parts this server cannot keep, or no value at all */
} NEW_VALUE_T;

void getNewValue(BUFFER_T *b, NEW_VALUE_T *v);
void skipWriteValues(BUFFER_T *b, uint32_t n);          /* the elements of a Write; sets bad if they are not readable */

bool isWritable(const NODE_T *node, uint32_t attribute);
bool isRightType(const NODE_T *node, const NEW_VALUE_T *v);
/* Only for a value of the right type: are the length and every number allowed? */
bool isInRange(BUFFER_T *b, const NODE_T *node, const NEW_VALUE_T *v);
/* Changes the variable and tells the device; the old value comes back if the device refuses. */
uint32_t storeValue(BUFFER_T *b, const NODE_T *node, const NEW_VALUE_T *v);

#endif
