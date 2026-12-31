#include "writing.h"

#include <string.h>

#include "ids.h"
#include "server.h"

#define DEPTH_MAX 100U          /* values within values; the least a decoder must take */
#define ATTRIBUTE_VALUE 13U
enum { TYPE_BYTE_STRING = 15 }; /* a built-in type no node here has */

/* ------------------------------------------------------------ over any value there is */

static void skipVariant(BUFFER_T *b, uint32_t depth, NEW_VALUE_T *v);

static void skipDataValue(BUFFER_T *b, uint32_t depth, NEW_VALUE_T *v) {
    uint8_t parts = getU8(b);
    if ((parts & 1U) != 0U) {
        skipVariant(b, depth, v);
    }
    if ((parts & 2U) != 0U) {
        v->status = getU32(b);
    }
    if ((parts & 4U) != 0U) {   /* time of the source, then its picoseconds */
        v->time = getU64(b);
    }
    if ((parts & 0x10U) != 0U) {
        skipBytes(b, 2U);
    }
    if ((parts & 8U) != 0U) {   /* time of the server, then its picoseconds */
        skipBytes(b, 8U);
    }
    if ((parts & 0x20U) != 0U) {
        skipBytes(b, 2U);
    }
    v->extra = (parts & 1U) == 0U || (parts & 0x38U) != 0U;
}

static void skipDiagnostics(BUFFER_T *b, uint32_t depth) {
    uint8_t parts = getU8(b);
    for (uint8_t bit = 1U; bit <= 8U; bit <<= 1) {      /* four numbers of texts */
        if ((parts & bit) != 0U) {
            skipBytes(b, 4U);
        }
    }
    if ((parts & 0x10U) != 0U) {
        skipString(b);
    }
    if ((parts & 0x20U) != 0U) {
        skipBytes(b, 4U);
    }
    if ((parts & 0x40U) != 0U) {
        if (depth >= DEPTH_MAX) {
            b->bad = true;
        } else {
            skipDiagnostics(b, depth + 1U);
        }
    }
}

/* One element. The numbers of the types are those of part 6, table 1. */
static void skipElement(BUFFER_T *b, uint32_t type, uint32_t depth) {
    NEW_VALUE_T inner = { 0 };
    switch (type) {
    case 1U: case 2U: case 3U: skipBytes(b, 1U); break;
    case 4U: case 5U: skipBytes(b, 2U); break;
    case 6U: case 7U: case 10U: case 19U: skipBytes(b, 4U); break;
    case 8U: case 9U: case 11U: case 13U: skipBytes(b, 8U); break;
    case 14U: skipBytes(b, 16U); break;
    case 17U: (void)getNodeId(b); break;
    case 18U: skipExpandedNodeId(b); break;
    case 20U: skipQualifiedName(b); break;
    case 21U: skipText(b); break;
    case 22U: (void)getExtensionObject(b); break;
    case 23U: skipDataValue(b, depth, &inner); break;
    case 24U: skipVariant(b, depth, &inner); break;
    case 25U: skipDiagnostics(b, depth); break;
    default: skipString(b); break;      /* String, ByteString, XmlElement; 26 to 31 count as ByteString */
    }
}

static void skipVariant(BUFFER_T *b, uint32_t depth, NEW_VALUE_T *v) {
    uint8_t mask = getU8(b);
    v->type = mask & 0x3FU;
    v->array = (mask & 0x80U) != 0U;
    if (mask == 0U) {
        return;                 /* null */
    }
    /* An element of type 0 has no bytes: a wrong length would keep us here for hours. */
    if (v->type == 0U || v->type > 31U || (mask & 0xC0U) == 0x40U || depth >= DEPTH_MAX) {
        b->bad = true;
        return;
    }
    v->count = v->array ? getCount(b) : 1U;
    v->at = b->at;
    for (uint32_t n = v->count; n > 0U && !b->bad; n--) {
        skipElement(b, v->type, depth + 1U);
    }
    if ((mask & 0x40U) != 0U) {
        uint32_t dimensions = getCount(b);
        v->matrix = dimensions != 1U;
        for (; dimensions > 0U && !b->bad; dimensions--) {
            skipBytes(b, 4U);
        }
    }
}

void getNewValue(BUFFER_T *b, NEW_VALUE_T *v) {
    static const NEW_VALUE_T none = { 0 };
    *v = none;
    skipDataValue(b, 0U, v);
    if (v->type == TYPE_BYTE_STRING && !v->array && !b->bad) {
        /* the same bytes as an array of Byte: a length, then the elements */
        uint32_t end = b->at;
        b->at = v->at;
        v->count = getCount(b);
        v->at = b->at;
        b->at = end;
    }
}

void skipWriteValues(BUFFER_T *b, uint32_t n) {
    for (; n > 0U && !b->bad; n--) {
        NEW_VALUE_T v;
        (void)getNodeId(b);
        skipBytes(b, 4U);       /* the attribute */
        skipString(b);          /* the index range */
        getNewValue(b, &v);
    }
}

/* ------------------------------------------------------------ may it be written? */

bool isWritable(const NODE_T *node, uint32_t attribute) {
    return attribute == ATTRIBUTE_VALUE && node->target.any != NULL;
}

bool isRightType(const NODE_T *node, const NEW_VALUE_T *v) {
    if (node->type == TYPE_BYTE && isArray(node) && v->type == TYPE_BYTE_STRING) {
        return !v->array;
    }
    return v->type == (uint32_t)node->type && v->array == isArray(node) && !v->matrix;
}

/* UTF-8 without a 0, which would end the text for us but not for the client. */
static bool isText(const uint8_t *p, uint32_t n) {
    uint32_t i = 0U;
    while (i < n) {
        uint8_t c = p[i];
        uint32_t more = c < 0x80U ? 0U : c >= 0xC2U && c < 0xE0U ? 1U : c >= 0xE0U && c < 0xF0U ? 2U : c >= 0xF0U && c < 0xF5U ? 3U : 4U;
        if (c == 0U || more == 4U || more >= n - i) {
            return false;
        }
        for (uint32_t k = 1U; k <= more; k++) {
            if ((p[i + k] & 0xC0U) != 0x80U) {
                return false;
            }
        }
        if (more >= 2U) {       /* too long a form, half a UTF-16 pair, or beyond the last character */
            uint8_t next = p[i + 1U];
            if ((c == 0xE0U && next < 0xA0U) || (c == 0xEDU && next > 0x9FU) || (c == 0xF0U && next < 0x90U) || (c == 0xF4U && next > 0x8FU)) {
                return false;
            }
        }
        i += more + 1U;
    }
    return true;
}

static float getFloat(BUFFER_T *b) {
    uint32_t bits = getU32(b);
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static double getNumber(BUFFER_T *b, VALUE_TYPE_T type) {
    switch (type) {
    case TYPE_BOOLEAN: return getU8(b) != 0U ? 1.0 : 0.0;
    case TYPE_SBYTE: return (int8_t)getU8(b);
    case TYPE_BYTE: return getU8(b);
    case TYPE_INT16: return (int16_t)getU16(b);
    case TYPE_UINT16: return getU16(b);
    case TYPE_INT32: return (int32_t)getU32(b);
    case TYPE_UINT32: return getU32(b);
    case TYPE_INT64: return (double)(int64_t)getU64(b);
    case TYPE_FLOAT: return (double)getFloat(b);
    case TYPE_DOUBLE: return getDouble(b);
    default: return (double)getU64(b);
    }
}

bool isInRange(BUFFER_T *b, const NODE_T *node, const NEW_VALUE_T *v) {
    uint32_t end = b->at;
    bool allowed = true;
    b->at = v->at;
    if (node->type == TYPE_STRING) {
        uint32_t n = getCount(b);
        allowed = n < node->capacity && isText(b->bytes + b->at, n);
    } else if (isArray(node) && v->count != node->count) {
        allowed = false;
    } else if (node->min < node->max) {
        for (uint32_t i = 0U; i < v->count; i++) {
            double x = getNumber(b, node->type);
            if (!(x >= node->min && x <= node->max)) {  /* so also what is not a number */
                allowed = false;
            }
        }
    }
    b->at = end;
    return allowed;
}

/* ------------------------------------------------------------ writing it */

static void getElement(BUFFER_T *b, const NODE_T *node, uint32_t i) {
    const TARGET_T *t = &node->target;
    switch (node->type) {
    case TYPE_BOOLEAN: t->boolean[i] = getU8(b) != 0U; break;
    case TYPE_SBYTE: t->i8[i] = (int8_t)getU8(b); break;
    case TYPE_BYTE: t->u8[i] = getU8(b); break;
    case TYPE_INT16: t->i16[i] = (int16_t)getU16(b); break;
    case TYPE_UINT16: t->u16[i] = getU16(b); break;
    case TYPE_INT32: t->i32[i] = (int32_t)getU32(b); break;
    case TYPE_UINT32: t->u32[i] = getU32(b); break;
    case TYPE_INT64: t->i64[i] = (int64_t)getU64(b); break;
    case TYPE_UINT64: case TYPE_DATETIME: t->u64[i] = getU64(b); break;
    case TYPE_FLOAT: t->f32[i] = getFloat(b); break;
    case TYPE_DOUBLE: t->f64[i] = getDouble(b); break;
    default: break;             /* the macros have no others */
    }
}

static uint32_t sizeOf(const NODE_T *node) {
    static const uint8_t sizes[] = { [TYPE_BOOLEAN] = sizeof(bool), [TYPE_SBYTE] = 1U, [TYPE_BYTE] = 1U, [TYPE_INT16] = 2U,
        [TYPE_UINT16] = 2U, [TYPE_INT32] = 4U, [TYPE_UINT32] = 4U, [TYPE_INT64] = 8U, [TYPE_UINT64] = 8U,
        [TYPE_FLOAT] = 4U, [TYPE_DOUBLE] = 8U, [TYPE_STRING] = 0U, [TYPE_DATETIME] = 8U };
    return node->type == TYPE_STRING ? node->capacity : sizes[node->type] * (isArray(node) ? node->count : 1U);
}

uint32_t storeValue(BUFFER_T *b, const NODE_T *node, const NEW_VALUE_T *v) {
    /* Large enough: what is written came in one message, and prepareNodes() limits a text. */
    static uint8_t old[BUFFER_SIZE];
    uint32_t end = b->at;
    uint32_t status = Good;
    memcpy(old, node->target.any, sizeOf(node));
    b->at = v->at;
    if (node->type == TYPE_STRING) {
        uint32_t n = getCount(b);
        char *text = *node->target.text;
        memcpy(text, b->bytes + b->at, n);
        text[n] = '\0';
    } else {
        for (uint32_t i = 0U; i < v->count; i++) {
            getElement(b, node, i);
        }
    }
    b->at = end;
    if (node->changed != NULL) {
        status = node->changed();
    }
    if (status >= 0x80000000U) {
        memcpy(node->target.any, old, sizeOf(node));
    } else {
        *node->time = v->time != 0U ? v->time : server.currentTime;
    }
    return status;
}
