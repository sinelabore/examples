#include "nodes.h"

#include <string.h>

#include "device.h"
#include "ids.h"

#define OBJECTS_FOLDER 85U

/* The nodes for units and ranges, made from the table by prepareNodes(). Their ids follow from that of
 * the variable, so they stay the same when the table changes. */
#define ADDED_MAX 64U
#define UNIT_IDS 1000000000U
#define RANGE_IDS 2000000000U
static NODE_T added[ADDED_MAX];
static uint32_t addedCount;

static uint32_t nodeCount(void) {
    return standardNodeCount + deviceNodeCount + addedCount;
}

static const NODE_T *nodeAt(uint32_t i) {
    if (i < standardNodeCount) {
        return &standardNodes[i];
    }
    i -= standardNodeCount;
    return i < deviceNodeCount ? &deviceNodes[i] : &added[i - deviceNodeCount];
}

const NODE_T *findNode(NODE_ID_T id) {
    for (uint32_t i = 0U; id.number && i < nodeCount(); i++) {
        const NODE_T *n = nodeAt(i);
        if (n->id == id.id && n->space == id.space) {
            return n;
        }
    }
    return NULL;
}

bool isArray(const NODE_T *node) {
    return node->array || node->count > 0U;
}

bool hasRange(const NODE_T *node) {
    return node->low < node->high;
}

/* Part 8, 5.3.2: which type a variable has follows from the properties it has. */
uint32_t definitionOf(const NODE_T *node) {
    if (node->unit != NULL) {
        return hasRange(node) ? ANALOG_UNIT_RANGE_TYPE : ANALOG_UNIT_TYPE;
    }
    return hasRange(node) ? ANALOG_ITEM_TYPE : node->definition;
}

uint16_t nameSpaceOf(const NODE_T *node) {
    return node->standardName ? 0U : node->space;
}

/* The NodeId of the parent; the null NodeId for Root. */
static NODE_ID_T parentOf(const NODE_T *n) {
    NODE_ID_T p = { n->space, n->parent, true };
    if (n->space != 0U && n->parent == TOP) {
        p.space = 0U;
        p.id = OBJECTS_FOLDER;
    }
    return p;
}

static bool isParent(const NODE_T *parent, const NODE_T *child) {
    NODE_ID_T p = parentOf(child);
    return p.id == parent->id && p.space == parent->space;
}

static uint32_t referenceTo(const NODE_T *parent, const NODE_T *child) {
    if (child->reference != 0U) {
        return child->reference;
    }
    return parent->definition == FOLDER_TYPE ? ORGANIZES : HAS_COMPONENT;
}

/* Types are nodes of namespace 0. */
static bool isDefinition(const NODE_T *type, const NODE_T *n) {
    return type->space == 0U && type->id == definitionOf(n) && type->id != 0U;
}

static bool isWanted(const BROWSE_T *q, const REFERENCE_T *r) {
    if (q->direction != 2U && r->forward != (q->direction == 0U)) {
        return false;
    }
    if (q->classMask != 0U && (q->classMask & (uint32_t)r->target->class_) == 0U) {
        return false;
    }
    if (q->referenceType == 0U || q->referenceType == r->type) {
        return true;
    }
    /* is it a subtype? Go up from the type of the reference. */
    const NODE_T *type = q->subtypes ? findNode((NODE_ID_T){ 0U, r->type, true }) : NULL;
    while (type != NULL && type->id != q->referenceType) {
        type = type->class_ == CLASS_REFERENCE_TYPE ? findNode(parentOf(type)) : NULL;
    }
    return type != NULL;
}

/* Every node of the table may be linked with the node browsed in four ways; a position counts
 * these ways through the table. */
bool nextReference(BROWSE_T *q, REFERENCE_T *r) {
    while (q->position / 4U < nodeCount()) {
        const NODE_T *other = nodeAt(q->position / 4U);
        bool linked;
        r->position = q->position;
        r->target = other;
        switch (q->position % 4U) {
        case 0U:
            linked = isParent(q->node, other);
            r->type = linked ? referenceTo(q->node, other) : 0U;
            r->forward = true;
            break;
        case 1U:
            linked = isDefinition(other, q->node);
            r->type = HAS_TYPE_DEFINITION;
            r->forward = true;
            break;
        case 2U:
            linked = isParent(other, q->node);
            r->type = linked ? referenceTo(other, q->node) : 0U;
            r->forward = false;
            break;
        default:
            linked = isDefinition(q->node, other);
            r->type = HAS_TYPE_DEFINITION;
            r->forward = false;
            break;
        }
        q->position++;
        if (linked && isWanted(q, r)) {
            return true;
        }
    }
    return false;
}

bool getReferenceType(BUFFER_T *b, BROWSE_T *query) {
    NODE_ID_T id = getNodeId(b);
    const NODE_T *type = findNode(id);
    query->referenceType = 0U;
    if (id.number && id.id == 0U && id.space == 0U) {
        return true;            /* all of them */
    }
    if (type == NULL || type->class_ != CLASS_REFERENCE_TYPE) {
        return false;
    }
    query->referenceType = type->id;
    return true;
}

void getStep(BUFFER_T *b, STEP_T *step) {
    static const STEP_T none = { .query = { .number = 0U } };
    *step = none;
    step->typeKnown = getReferenceType(b, &step->query);
    step->query.direction = getU8(b) != 0U ? 1U : 0U;
    step->query.subtypes = getU8(b) != 0U;
    step->space = getU16(b);
    step->name = getString(b, &step->length);
}

static bool hasName(const NODE_T *n, const STEP_T *step) {
    return nameSpaceOf(n) == step->space && strlen(n->name) == step->length && memcmp(n->name, step->name, step->length) == 0;
}

static bool contains(const MATCHES_T *m, const NODE_T *n) {
    for (uint32_t i = 0U; i < m->count; i++) {
        if (m->nodes[i] == n) {
            return true;
        }
    }
    return false;
}

bool followStep(STEP_T *step, MATCHES_T *matches) {
    MATCHES_T next = { .count = 0U };
    for (uint32_t i = 0U; step->typeKnown && i < matches->count; i++) {
        REFERENCE_T r;
        step->query.node = matches->nodes[i];
        step->query.position = 0U;
        while (nextReference(&step->query, &r)) {
            if (hasName(r.target, step) && !contains(&next, r.target)) {
                if (next.count == MATCH_MAX) {
                    return false;
                }
                next.nodes[next.count] = r.target;
                next.count++;
            }
        }
    }
    *matches = next;
    return true;
}

static bool hasValue(const NODE_T *n) {
    /* All pointers to data have the same form here; a structure has a function instead. */
    return n->type == TYPE_STRUCTURE ? n->value.write != NULL || n->array : n->value.u8 != NULL || (n->array && n->count == 0U);
}

static bool isNumber(const NODE_T *n) {
    return n->type >= TYPE_SBYTE && n->type <= TYPE_DOUBLE;
}

static bool isUnit(const UNIT_T *u) {
    return u->symbol != NULL && u->name != NULL && (u->code == NULL || (u->code[0] != '\0' && strlen(u->code) <= 3U));
}

/* What is wrong with the unit and the range of a node? */
static const char *checkUnit(const NODE_T *n) {
    if (!(n->low <= n->high)) {
        return "has a .low above its .high";
    }
    if (n->unit == NULL && !hasRange(n)) {
        return NULL;
    }
    if (!isNumber(n)) {
        return "has a unit or a range, but is not a number";
    }
    return n->unit == NULL || isUnit(n->unit) ? NULL : "has a unit without a symbol or a name, or with a code that is not 1 to 3 characters long";
}

/* The property of a variable; the names and types are those of part 8. false: there is no room for it. */
static bool addProperty(const NODE_T *of, uint32_t ids, const char *name, uint32_t dataType) {
    if (addedCount == ADDED_MAX) {
        return false;
    }
    added[addedCount] = (NODE_T){ .space = of->space, .id = ids + of->id, .parent = of->id, .reference = HAS_PROPERTY,
        .class_ = CLASS_VARIABLE, .name = name, .standardName = true, .definition = PROPERTY_TYPE,
        .type = TYPE_STRUCTURE, .dataType = dataType, .value.of = of };
    addedCount++;
    return true;
}

const char *prepareNodes(const NODE_T **wrong) {
    addedCount = 0U;
    for (uint32_t i = 0U; i < nodeCount(); i++) {
        const NODE_T *n = nodeAt(i);
        *wrong = n;
        if (n->name == NULL || n->name[0] == '\0' || strlen(n->name) > NAME_MAX_LENGTH) {
            return "has no name, or one of more than 64 bytes";
        }
        if (n->id == 0U) {
            return "has the id 0";
        }
        if (findNode((NODE_ID_T){ n->space, n->id, true }) != n) {
            return "has the id of another node";
        }
        if (n->class_ == CLASS_VARIABLE && !hasValue(n)) {
            return "has no variable for its value";
        }
        if (n->space != 0U && n->type == TYPE_STRING && isArray(n)) {
            return "is an array of strings, which device.c cannot have";
        }
        if (n->capacity > BUFFER_SIZE) {
            return "has more characters than a message can hold";
        }
        if (n->space != 0U && n->id >= UNIT_IDS) {
            return "has an id of 1000000000 or more, which are for units and ranges";
        }
        const char *mistake = checkUnit(n);
        if (mistake != NULL) {
            return mistake;
        }
        if (n->min > n->max) {
            return "has a .min above its .max";
        }
        /* up to Objects or Root; a way longer than the table goes round in a circle */
        const NODE_T *up = n;
        for (uint32_t steps = 0U; up->space != 0U; steps++) {
            up = findNode(parentOf(up));
            if (up == NULL) {
                return "has a parent that does not exist";
            }
            if (steps > nodeCount()) {
                return "is its own parent, directly or through others";
            }
            if (up->class_ != CLASS_OBJECT) {
                return "has a parent that is not an object or a folder";
            }
        }
    }
    for (uint32_t i = 0U; i < deviceNodeCount; i++) {
        const NODE_T *n = &deviceNodes[i];
        *wrong = n;
        if ((n->unit != NULL && !addProperty(n, UNIT_IDS, "EngineeringUnits", EU_INFORMATION))
                || (hasRange(n) && !addProperty(n, RANGE_IDS, "EURange", RANGE))) {
            return "has one unit or range too many: ADDED_MAX in nodes.c";
        }
    }
    *wrong = NULL;
    return NULL;
}
