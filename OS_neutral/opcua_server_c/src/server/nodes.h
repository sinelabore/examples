/*
 * The address space: a table of nodes. The standard nodes are in generated/standard_nodes.c, the
 * nodes of the device in src/device/device.c. A node names its parent; the references, forward and
 * inverse, are derived from that and from the type definition.
 */
#ifndef NODES_H
#define NODES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "coding.h"
#include "units.h"

#define DEVICE_SPACE 2U         /* the namespace of the device's nodes */
#define NAME_MAX_LENGTH 64U     /* so that a reference always fits in the smallest reply */

typedef enum { CLASS_OBJECT = 1, CLASS_VARIABLE = 2, CLASS_OBJECT_TYPE = 8, CLASS_VARIABLE_TYPE = 16,
    CLASS_REFERENCE_TYPE = 32, CLASS_DATA_TYPE = 64 } NODE_CLASS_T;

/* The built-in types (part 6, table 1); the number is also the id of the DataType node. */
typedef enum { TYPE_NONE = 0, TYPE_BOOLEAN = 1, TYPE_SBYTE, TYPE_BYTE, TYPE_INT16, TYPE_UINT16, TYPE_INT32,
    TYPE_UINT32, TYPE_INT64, TYPE_UINT64, TYPE_FLOAT, TYPE_DOUBLE, TYPE_STRING, TYPE_DATETIME,
    TYPE_QUALIFIED_NAME = 20, TYPE_LOCALIZED_TEXT = 21, TYPE_STRUCTURE = 22 } VALUE_TYPE_T;

/* Where the value is: the member for its type, so the compiler checks the pointer. */
typedef union {
    const bool *boolean;
    const int8_t *i8;
    const uint8_t *u8;
    const int16_t *i16;
    const uint16_t *u16;
    const int32_t *i32;
    const uint32_t *u32;
    const int64_t *i64;
    const uint64_t *u64;        /* also a DateTime */
    const float *f32;
    const double *f64;
    const char *text;           /* the characters, up to a 0 */
    const char *const *texts;   /* an array of strings */
    void (*write)(BUFFER_T *b); /* a structure: writes an ExtensionObject */
    const struct NODE *of;      /* EngineeringUnits and EURange: the node they belong to */
} VALUE_T;

/* The same variables, for a value that clients may write. */
typedef union {
    void *any;                  /* NULL: they may not */
    bool *boolean;
    int8_t *i8;
    uint8_t *u8;
    int16_t *i16;
    uint16_t *u16;
    int32_t *i32;
    uint32_t *u32;
    int64_t *i64;
    uint64_t *u64;
    float *f32;
    double *f64;
    char (*text)[];             /* an array of characters, not a pointer: its size is needed */
} TARGET_T;

typedef struct NODE {
    uint16_t space;             /* with id: the NodeId */
    uint32_t id;
    uint32_t parent;            /* in the same namespace; TOP: the folder Objects */
    uint32_t reference;         /* from the parent; 0: Organizes from a folder, else HasComponent */
    NODE_CLASS_T class_;
    const char *name;
    const char *description;    /* may be NULL */
    uint32_t definition;        /* the type definition of an object or a variable */
    VALUE_TYPE_T type;          /* what follows is for variables */
    uint32_t dataType;          /* 0: the built-in type itself */
    VALUE_T value;
    bool array;
    uint32_t count;             /* elements of an array; more than 0 makes it one */
    const uint32_t *status;     /* a status code; NULL: always Good */
    const UNIT_T *unit;         /* NULL: none */
    double low, high;           /* the usual values; without low < high there is no such range */
    TARGET_T target;            /* what follows is for values that clients may write */
    uint64_t *time;             /* when it was written */
    uint32_t capacity;          /* the size of a text, with its 0 at the end */
    double min, max;            /* the numbers allowed; without min < max all are */
    uint32_t (*changed)(void);
    bool abstract_;             /* what follows is for types */
    bool symmetric;
    const char *inverse;
    bool standardName;          /* the name is one of namespace 0, whatever space says */
} NODE_T;

/* ---------------------------------------------- the lines of the table in device.c
 *
 *     VAR_DOUBLE(id, parent, "Name", &variable)
 *
 * id is a number of your choice; parent is the id of an object or a folder of the table, or TOP.
 * Further members may follow, each as .member = value:
 *     .description = "text"
 *     .count = 4               an array of 4: the variable is then its first element
 *     .status = &variable      a uint32_t with a code from ids.h, e.g. BadSensorFailure
 *     .unit = UNIT_BAR         of a number; units.h has the usual ones
 *     .low = 0, .high = 10     the values to expect in normal operation: a client scales its bars and curves
 *                              with them. Others remain possible.
 */
#define TOP 0U
#define NODE_(i, p, n, ...) { .space = DEVICE_SPACE, .id = (i), .parent = (p), .name = (n), __VA_ARGS__ }
#define VAR_(i, p, n, t, ...) NODE_(i, p, n, .class_ = CLASS_VARIABLE, .definition = 63U, .type = (t), __VA_ARGS__)
#define FOLDER(i, p, n, ...) NODE_(i, p, n, .class_ = CLASS_OBJECT, .definition = 61U, __VA_ARGS__)
#define OBJECT(i, p, n, ...) NODE_(i, p, n, .class_ = CLASS_OBJECT, .definition = 58U, __VA_ARGS__)
#define VAR_BOOLEAN(i, p, n, v, ...) VAR_(i, p, n, TYPE_BOOLEAN, .value.boolean = (v), __VA_ARGS__)
#define VAR_SBYTE(i, p, n, v, ...) VAR_(i, p, n, TYPE_SBYTE, .value.i8 = (v), __VA_ARGS__)
#define VAR_BYTE(i, p, n, v, ...) VAR_(i, p, n, TYPE_BYTE, .value.u8 = (v), __VA_ARGS__)
#define VAR_INT16(i, p, n, v, ...) VAR_(i, p, n, TYPE_INT16, .value.i16 = (v), __VA_ARGS__)
#define VAR_UINT16(i, p, n, v, ...) VAR_(i, p, n, TYPE_UINT16, .value.u16 = (v), __VA_ARGS__)
#define VAR_INT32(i, p, n, v, ...) VAR_(i, p, n, TYPE_INT32, .value.i32 = (v), __VA_ARGS__)
#define VAR_UINT32(i, p, n, v, ...) VAR_(i, p, n, TYPE_UINT32, .value.u32 = (v), __VA_ARGS__)
#define VAR_INT64(i, p, n, v, ...) VAR_(i, p, n, TYPE_INT64, .value.i64 = (v), __VA_ARGS__)
#define VAR_UINT64(i, p, n, v, ...) VAR_(i, p, n, TYPE_UINT64, .value.u64 = (v), __VA_ARGS__)
#define VAR_FLOAT(i, p, n, v, ...) VAR_(i, p, n, TYPE_FLOAT, .value.f32 = (v), __VA_ARGS__)
#define VAR_DOUBLE(i, p, n, v, ...) VAR_(i, p, n, TYPE_DOUBLE, .value.f64 = (v), __VA_ARGS__)
#define VAR_STRING(i, p, n, v, ...) VAR_(i, p, n, TYPE_STRING, .value.text = (v), __VA_ARGS__)
#define VAR_DATETIME(i, p, n, v, ...) VAR_(i, p, n, TYPE_DATETIME, .value.u64 = (v), __VA_ARGS__)
/* A text that does not change and describes its parent, such as a serial number. */
#define PROPERTY(i, p, n, v, ...) NODE_(i, p, n, .class_ = CLASS_VARIABLE, .definition = 68U, .reference = 46U, \
        .type = TYPE_STRING, .value.text = (v), __VA_ARGS__)

/* A value that clients may write: a set point or a command. In a line these may follow as well:
 *     .min = 0, .max = 100     the numbers allowed; others are refused with BadOutOfRange
 *     .changed = function      uint32_t function(void) is called with the new value in the variable.
 *                              It returns Good, or a code from ids.h that refuses the value: then
 *                              the variable gets its old value back and the client the code.
 */
#define SET_ .time = (uint64_t[1]){ 0U }
#define SET_BOOLEAN(i, p, n, v, ...) VAR_BOOLEAN(i, p, n, v, .target.boolean = (v), SET_, __VA_ARGS__)
#define SET_SBYTE(i, p, n, v, ...) VAR_SBYTE(i, p, n, v, .target.i8 = (v), SET_, __VA_ARGS__)
#define SET_BYTE(i, p, n, v, ...) VAR_BYTE(i, p, n, v, .target.u8 = (v), SET_, __VA_ARGS__)
#define SET_INT16(i, p, n, v, ...) VAR_INT16(i, p, n, v, .target.i16 = (v), SET_, __VA_ARGS__)
#define SET_UINT16(i, p, n, v, ...) VAR_UINT16(i, p, n, v, .target.u16 = (v), SET_, __VA_ARGS__)
#define SET_INT32(i, p, n, v, ...) VAR_INT32(i, p, n, v, .target.i32 = (v), SET_, __VA_ARGS__)
#define SET_UINT32(i, p, n, v, ...) VAR_UINT32(i, p, n, v, .target.u32 = (v), SET_, __VA_ARGS__)
#define SET_INT64(i, p, n, v, ...) VAR_INT64(i, p, n, v, .target.i64 = (v), SET_, __VA_ARGS__)
#define SET_UINT64(i, p, n, v, ...) VAR_UINT64(i, p, n, v, .target.u64 = (v), SET_, __VA_ARGS__)
#define SET_FLOAT(i, p, n, v, ...) VAR_FLOAT(i, p, n, v, .target.f32 = (v), SET_, __VA_ARGS__)
#define SET_DOUBLE(i, p, n, v, ...) VAR_DOUBLE(i, p, n, v, .target.f64 = (v), SET_, __VA_ARGS__)
#define SET_STRING(i, p, n, v, ...) VAR_STRING(i, p, n, v, .target.text = &(v), .capacity = sizeof (v), SET_, __VA_ARGS__)
#define SET_DATETIME(i, p, n, v, ...) VAR_DATETIME(i, p, n, v, .target.u64 = (v), SET_, __VA_ARGS__)

/* ---------------------------------------------- what the server does with the table */

extern const NODE_T standardNodes[];
extern const uint32_t standardNodeCount;

const NODE_T *findNode(NODE_ID_T id);   /* NULL: there is none */
/* To be called first. Is the table usable? Returns what is wrong, and the node with the mistake; NULL:
 * nothing. Then every unit and every range .low to .high has become a node of its own, below its variable. */
const char *prepareNodes(const NODE_T **wrong);
bool isArray(const NODE_T *node);
bool hasRange(const NODE_T *node);
uint32_t definitionOf(const NODE_T *node);      /* its type definition, 0: none */
uint16_t nameSpaceOf(const NODE_T *node);       /* the namespace of its name */

/* A Browse of one node, and how far it has come. */
typedef struct {
    uint32_t number;            /* of the continuation point; 0: none */
    const NODE_T *node;
    uint32_t direction;         /* 0 forward, 1 inverse, 2 both */
    uint32_t referenceType;     /* 0: all */
    bool subtypes;
    uint32_t classMask;
    uint32_t resultMask;
    uint32_t max;               /* references in one reply; 0: as many as fit */
    uint32_t position;
} BROWSE_T;

typedef struct {
    const NODE_T *target;
    uint32_t type;
    bool forward;
    uint32_t position;          /* where to begin to get this reference again */
} REFERENCE_T;

bool nextReference(BROWSE_T *query, REFERENCE_T *found);    /* false: no more */

/* One step of a path: the nodes reached by these references that have this name. */
typedef struct {
    BROWSE_T query;
    bool typeKnown;
    uint16_t space;             /* the BrowseName; its characters are in the request */
    const uint8_t *name;
    uint32_t length;
} STEP_T;

#define MATCH_MAX 16U           /* nodes a path may lead to; a server should allow 10 */
typedef struct {
    const NODE_T *nodes[MATCH_MAX];
    uint32_t count;
} MATCHES_T;

void getStep(BUFFER_T *b, STEP_T *step);
bool followStep(STEP_T *step, MATCHES_T *matches);  /* from all of them to the next ones; false: too many */

/* Reads the type of reference to follow; false: it is not a ReferenceType. */
bool getReferenceType(BUFFER_T *b, BROWSE_T *query);

#endif
