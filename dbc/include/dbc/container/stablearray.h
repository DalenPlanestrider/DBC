#ifndef DBC_STABLE_ARRAY_H
#define DBC_STABLE_ARRAY_H

#include "dbc/container/iterator.h"
#include "dbc/core/allocator.h"

/** The stable array is an indirect array that supports stable lookups
 * and writes. Unlike the stable sparse array, it doesn't generate indices, and
 * it is your responsibility to track them and ensure that objects you want uniquely
 * mapped have unique handles.
 *
 * It has a similar usage to a hashmap in that way, just with different performance
 * characteristics. It's likely faster for frequent lookups, at the cost of more
 * memory consumption, especially for sparsely distributed indices.
 */
typedef struct DBCStableArray {
    DBCIterInterface iterable;
    DBCAllocator* allocator;

    size_t typeSize;
    void* objects;
    ssize_t* indices;
    ssize_t* reverseIndices;

    ssize_t objCount;
    ssize_t objCap;
    ssize_t indexCount;
    ssize_t indexCap;
    ssize_t reverseCount;
    ssize_t reverseCap;
} DBCStableArray;

DBCIter __dbc_stableArrayBegin(void* array);
DBCIter __dbc_stableArrayEnd(void* array);

#define dbc_stableArrayInit(type, alloc) (DBCStableArray) { \
    .iterable = { \
        .begin = __dbc_stableArrayBegin, \
        .end = __dbc_stableArrayEnd, \
    }, \
    .allocator = (alloc) ? (alloc) : dbc_globalAllocator(), \
    .typeSize = sizeof(type) \
}

void dbc_stableArrayDeinit(DBCStableArray* array);
ErrorCode dbc_stableArrayInsert(DBCStableArray* array, ssize_t index, void* object);
void* dbc_stableArrayAt(DBCStableArray* array, ssize_t index);
void dbc_stableArrayClear(DBCStableArray* array);
void dbc_stableArrayRemove(DBCStableArray* array, ssize_t index);
ssize_t dbc_stableArrayIndex(DBCStableArray* array, const void* object);
bool dbc_stableArrayContains(DBCStableArray* array, ssize_t index);

#endif //DBC_STABLE_ARRAY_H
