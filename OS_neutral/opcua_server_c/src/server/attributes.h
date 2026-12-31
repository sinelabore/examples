/*
 * Nodes as the services Read and Browse show them.
 */
#ifndef ATTRIBUTES_H
#define ATTRIBUTES_H

#include "nodes.h"

bool hasAttribute(const NODE_T *node, uint32_t attribute);

/* One result of Read, a DataValue. stamps: 0 source, 1 server, 2 both, 3 none;
 * writer: the user may write, which UserAccessLevel tells. */
void putDataValue(BUFFER_T *b, const NODE_T *node, uint32_t attribute, uint32_t stamps, bool writer);
uint64_t valueTime(const NODE_T *node);         /* the source time stamp */
void putBadValue(BUFFER_T *b, uint32_t status, uint32_t stamps);

/* One result of Browse: beginResult(), putReference() for each one, endResult(). */
#define RESULT_SIZE 16U         /* without references, with a continuation point */
uint32_t beginResult(BUFFER_T *b);
bool putReference(BUFFER_T *b, uint32_t resultMask, const REFERENCE_T *r, uint32_t limit);  /* false: no room, nothing written */
void endResult(BUFFER_T *b, uint32_t start, uint32_t found, uint32_t point);
void putBadResult(BUFFER_T *b, uint32_t status);

/* The result of a path: the nodes it leads to, or why it leads to none. */
void putMatches(BUFFER_T *b, const MATCHES_T *m);
void putNoMatch(BUFFER_T *b, uint32_t status);

#endif
