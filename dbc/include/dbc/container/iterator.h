#ifndef DBC_ITERATOR_H
#define DBC_ITERATOR_H

#include "dbc/core/core.h"

typedef struct DBCOptConItem {
    bool valid;
    ErrorCode code;
    void* value;
} DBCOptConItem;

struct DBCIter;
typedef struct DBCIter DBCIter;

struct DBCIter {
    void* container;

    // These aren't really guaranteed used for anything, use them for whatever
    union {
        struct {
            uint32_t type;
            uint32_t family;
        } detail;
        struct {
            size_t value;
        } index;
    } defaultData;

    ErrorCode (*next)(DBCIter* self);
    ErrorCode (*prev)(DBCIter* self);
    bool (*equals)(DBCIter* self, DBCIter* other);
    void* (*deref)(DBCIter* self);
};

typedef DBCIter (*DBCBeginFunc)(void* self);
typedef DBCIter (*DBCEndFunc)(void* self);

typedef struct DBCIterInterface {
    DBCBeginFunc begin;
    DBCEndFunc end;
} DBCIterInterface;


ErrorCode dbc_iterNext(DBCIter* iter);
ErrorCode dbc_iterPrev(DBCIter* iter);
bool dbc_iterEqual(DBCIter* a, DBCIter* b);
void* dbc_iterDeref(DBCIter* iter);

#define foreach(type, item, container) \
    DBCIter concat(__beg, item) = (container)->iterable.begin ? (container)->iterable.begin(container) : (DBCIter){0}; \
    DBCIter concat(__end, item) = (container)->iterable.end ? (container)->iterable.end(container) : (DBCIter){0}; \
    for( \
        type item; \
        !dbc_iterEqual(&concat(__beg, item), &concat(__end, item)) && ((item = (type)dbc_iterDeref(&concat(__beg, item)))); \
        dbc_iterNext(&concat(__beg, item)) \
    )


#endif //DBC_ITERATOR_H
