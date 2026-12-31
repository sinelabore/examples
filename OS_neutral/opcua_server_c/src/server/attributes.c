#include "attributes.h"

#include <string.h>

#include "device.h"
#include "ids.h"
#include "server.h"

/* The attributes by number (part 6, A.1). */
enum { NODE_ID = 1, NODE_CLASS, BROWSE_NAME, DISPLAY_NAME, DESCRIPTION, IS_ABSTRACT = 8, SYMMETRIC, INVERSE_NAME,
    EVENT_NOTIFIER = 12, VALUE, DATA_TYPE, VALUE_RANK, ARRAY_DIMENSIONS, ACCESS_LEVEL, USER_ACCESS_LEVEL, HISTORIZING = 20 };
enum { TYPE_NODE_ID = 17 };     /* a built-in type no value here has */

bool hasAttribute(const NODE_T *n, uint32_t attribute) {
    bool isType = n->class_ != CLASS_OBJECT && n->class_ != CLASS_VARIABLE;
    switch (attribute) {
    case NODE_ID: case NODE_CLASS: case BROWSE_NAME: case DISPLAY_NAME:
        return true;
    case DESCRIPTION:
        return n->description != NULL;
    case IS_ABSTRACT:
        return isType;
    case SYMMETRIC:
        return n->class_ == CLASS_REFERENCE_TYPE;
    case INVERSE_NAME:
        return n->inverse != NULL;
    case EVENT_NOTIFIER:
        return n->class_ == CLASS_OBJECT;
    case VALUE: case ACCESS_LEVEL: case USER_ACCESS_LEVEL: case HISTORIZING:
        return n->class_ == CLASS_VARIABLE;
    case DATA_TYPE: case VALUE_RANK:
        return n->class_ == CLASS_VARIABLE || n->class_ == CLASS_VARIABLE_TYPE;
    case ARRAY_DIMENSIONS:
        return n->class_ == CLASS_VARIABLE && isArray(n);
    default:
        return false;
    }
}

/* UNECE_to_OPCUA.csv has these numbers: the characters of the code, one byte each (part 8, 5.6.4.4). */
static uint32_t numberOf(const char *code) {
    uint32_t number = 0U;
    for (const char *c = code; *c != '\0'; c++) {
        number = number << 8 | (uint8_t)*c;
    }
    return number;
}

static void putUnit(BUFFER_T *b, const UNIT_T *u) {
    uint32_t start = beginStructure(b, EU_INFORMATION_ENCODING);
    putString(b, u->code != NULL ? "http://www.opcfoundation.org/UA/units/un/cefact" : DEVICE_NAMESPACE);
    putU32(b, u->code != NULL ? numberOf(u->code) : UINT32_MAX);        /* -1: no number */
    putText(b, u->symbol);
    putText(b, u->name);
    endStructure(b, start);
}

static void putRange(BUFFER_T *b, double low, double high) {
    uint32_t start = beginStructure(b, RANGE_ENCODING);
    putDouble(b, low);
    putDouble(b, high);
    endStructure(b, start);
}

static void putStructure(BUFFER_T *b, const NODE_T *n) {
    switch (n->dataType) {
    case EU_INFORMATION: putUnit(b, n->value.of->unit); break;
    case RANGE: putRange(b, n->value.of->low, n->value.of->high); break;
    default: n->value.write(b); break;
    }
}

static void putFloating(BUFFER_T *b, const NODE_T *n, uint32_t i) {
    if (n->type == TYPE_FLOAT) {
        uint32_t bits;
        memcpy(&bits, &n->value.f32[i], sizeof bits);
        putU32(b, bits);
    } else {
        putDouble(b, n->value.f64[i]);
    }
}

static void putElement(BUFFER_T *b, const NODE_T *n, uint32_t i) {
    const VALUE_T *v = &n->value;
    switch (n->type) {
    case TYPE_BOOLEAN: putU8(b, v->boolean[i] ? 1U : 0U); break;
    case TYPE_SBYTE: putU8(b, (uint8_t)v->i8[i]); break;
    case TYPE_BYTE: putU8(b, v->u8[i]); break;
    case TYPE_INT16: putU16(b, (uint16_t)v->i16[i]); break;
    case TYPE_UINT16: putU16(b, v->u16[i]); break;
    case TYPE_INT32: putU32(b, (uint32_t)v->i32[i]); break;
    case TYPE_UINT32: putU32(b, v->u32[i]); break;
    case TYPE_INT64: putU64(b, (uint64_t)v->i64[i]); break;
    case TYPE_UINT64: case TYPE_DATETIME: putU64(b, v->u64[i]); break;
    case TYPE_FLOAT: case TYPE_DOUBLE: putFloating(b, n, i); break;
    case TYPE_STRING: putString(b, isArray(n) ? v->texts[i] : v->text); break;
    case TYPE_LOCALIZED_TEXT: putText(b, v->text); break;
    case TYPE_STRUCTURE: putStructure(b, n); break;
    default: break;             /* only as an empty array */
    }
}

/* A Variant: the type, for an array its length, and the values. */
static void putValue(BUFFER_T *b, const NODE_T *n) {
    if (!isArray(n)) {
        putU8(b, (uint8_t)n->type);
        putElement(b, n, 0U);
        return;
    }
    putU8(b, (uint8_t)n->type | 0x80U);
    putU32(b, n->count);
    for (uint32_t i = 0U; i < n->count; i++) {
        putElement(b, n, i);
    }
}

static void putBoolean(BUFFER_T *b, bool value) {
    putU8(b, TYPE_BOOLEAN);
    putU8(b, value ? 1U : 0U);
}

static void putByte(BUFFER_T *b, uint8_t value) {
    putU8(b, TYPE_BYTE);
    putU8(b, value);
}

static void putInt32(BUFFER_T *b, uint32_t value) {
    putU8(b, TYPE_INT32);
    putU32(b, value);
}

static void putLocalizedText(BUFFER_T *b, const char *text) {
    putU8(b, TYPE_LOCALIZED_TEXT);
    putText(b, text);
}

/* The access level: 1 read, 2 write. */
static uint8_t accessTo(const NODE_T *n, bool writer) {
    return writer && n->target.any != NULL ? 3U : 1U;
}

static void putAttribute(BUFFER_T *b, const NODE_T *n, uint32_t attribute, bool writer) {
    switch (attribute) {
    case NODE_ID: putU8(b, TYPE_NODE_ID); putNodeId(b, n->space, n->id); break;
    case NODE_CLASS: putInt32(b, (uint32_t)n->class_); break;
    case BROWSE_NAME: putU8(b, TYPE_QUALIFIED_NAME); putU16(b, nameSpaceOf(n)); putString(b, n->name); break;
    case DISPLAY_NAME: putLocalizedText(b, n->name); break;
    case DESCRIPTION: putLocalizedText(b, n->description); break;
    case IS_ABSTRACT: putBoolean(b, n->abstract_); break;
    case SYMMETRIC: putBoolean(b, n->symmetric); break;
    case INVERSE_NAME: putLocalizedText(b, n->inverse); break;
    case EVENT_NOTIFIER: putByte(b, 0U); break;                 /* no events */
    case VALUE: putValue(b, n); break;
    case DATA_TYPE:
        putU8(b, TYPE_NODE_ID);
        putNodeId(b, 0U, n->dataType != 0U ? n->dataType : n->type != TYPE_NONE ? (uint32_t)n->type : BASE_DATA_TYPE);
        break;
    case VALUE_RANK:            /* 1: an array; -1: a single value; -2: a type that leaves it open */
        putInt32(b, isArray(n) ? 1U : n->class_ == CLASS_VARIABLE ? UINT32_MAX : UINT32_MAX - 1U);
        break;
    case ARRAY_DIMENSIONS:
        putU8(b, TYPE_UINT32 | 0x80U);
        putU32(b, 1U);
        putU32(b, n->count);
        break;
    case ACCESS_LEVEL: putByte(b, accessTo(n, true)); break;
    case USER_ACCESS_LEVEL: putByte(b, accessTo(n, writer)); break;
    case HISTORIZING: putBoolean(b, false); break;
    default: break;
    }
}

/* The source gives a time only for values: when it was written, else when it was last updated. */
static uint8_t stampBits(uint32_t stamps, bool value) {
    bool source = value && (stamps == 0U || stamps == 2U);
    bool ours = stamps == 1U || stamps == 2U;
    return (uint8_t)((source ? 4U : 0U) | (ours ? 8U : 0U));
}

uint64_t valueTime(const NODE_T *n) {
    return n->time != NULL && *n->time != 0U ? *n->time : server.currentTime;
}

static void putStamps(BUFFER_T *b, uint8_t bits, uint64_t source) {
    if ((bits & 4U) != 0U) {
        putU64(b, source);
    }
    if ((bits & 8U) != 0U) {
        putU64(b, server.currentTime);
    }
}

void putDataValue(BUFFER_T *b, const NODE_T *n, uint32_t attribute, uint32_t stamps, bool writer) {
    uint32_t status = attribute == VALUE && n->status != NULL ? *n->status : Good;
    bool there = status < 0x80000000U;          /* with a bad status there is no value */
    uint8_t bits = stampBits(stamps, attribute == VALUE);
    putU8(b, (uint8_t)((there ? 1U : 0U) | (status != Good ? 2U : 0U) | bits));
    if (there) {
        putAttribute(b, n, attribute, writer);
    }
    if (status != Good) {
        putU32(b, status);
    }
    putStamps(b, bits, valueTime(n));
}

void putBadValue(BUFFER_T *b, uint32_t status, uint32_t stamps) {
    uint8_t bits = stampBits(stamps, false);
    putU8(b, 2U | bits);
    putU32(b, status);
    putStamps(b, bits, 0U);
}

/* ------------------------------------------------------------ Browse */

uint32_t beginResult(BUFFER_T *b) {
    uint32_t start = b->count;
    putU32(b, Good);
    putNullString(b);           /* the continuation point, as yet none */
    putU32(b, 0U);              /* the number of references */
    return start;
}

bool putReference(BUFFER_T *b, uint32_t mask, const REFERENCE_T *r, uint32_t limit) {
    const NODE_T *n = r->target;
    uint32_t start = b->count;
    putNodeId(b, 0U, (mask & 1U) != 0U ? r->type : 0U);
    putU8(b, (mask & 2U) != 0U && r->forward ? 1U : 0U);
    putNodeId(b, n->space, n->id);
    if ((mask & 8U) != 0U) {
        putU16(b, nameSpaceOf(n));
        putString(b, n->name);
    } else {
        putU16(b, 0U);
        putNullString(b);
    }
    if ((mask & 16U) != 0U) {
        putText(b, n->name);
    } else {
        putU8(b, 0U);
    }
    putU32(b, (mask & 4U) != 0U ? (uint32_t)n->class_ : 0U);
    putNodeId(b, 0U, (mask & 32U) != 0U ? definitionOf(n) : 0U);
    if (b->bad || b->count > limit) {
        b->count = start;
        b->bad = false;
        return false;
    }
    return true;
}

void endResult(BUFFER_T *b, uint32_t start, uint32_t found, uint32_t point) {
    setU32(b, start + 8U, found);
    if (point != 0U) {          /* four bytes instead of a null string */
        setU32(b, start + 4U, 4U);
        insertU32(b, start + 8U, point);
    }
}

void putBadResult(BUFFER_T *b, uint32_t status) {
    putU32(b, status);
    putNullString(b);
    putU32(b, 0U);
}

/* ------------------------------------------------------------ TranslateBrowsePathsToNodeIds */

void putMatches(BUFFER_T *b, const MATCHES_T *m) {
    putU32(b, Good);
    putU32(b, m->count);
    for (uint32_t i = 0U; i < m->count; i++) {
        putNodeId(b, m->nodes[i]->space, m->nodes[i]->id);
        putU32(b, UINT32_MAX);  /* nothing is left of the path */
    }
}

void putNoMatch(BUFFER_T *b, uint32_t status) {
    putU32(b, status);
    putU32(b, 0U);
}
