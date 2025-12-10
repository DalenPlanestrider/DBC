#ifndef DBC_STABLESPARSEARRAY_H
#define DBC_STABLESPARSEARRAY_H

#include "dbc/container/iterator.h"
#include "dbc/core/allocator.h"

typedef struct DBCStableSparseArray {
    DBCIterInterface iterable;

    DBCAllocator* allocator;

    void* objects;
    ssize_t* indices;
    ssize_t* reverseIndices;

    ssize_t objCount;
    ssize_t objCap;
    ssize_t indexCount;
    ssize_t indexCap;
    ssize_t reverseCount;
    ssize_t reverseCap;

    size_t typeSize;

    // Configurable parameters
    ssize_t bias;   // All indices produced will be +bias ([0, 1, 2] -> [1, 2, 3] if bias = 1)
} DBCStableSparseArray;


DBCIter __dbc_stableSparseArrayBegin(void* array);
DBCIter __dbc_stableSparseArrayEnd(void* array);

#define dbc_stableSparseArrayInit(type, alloc) (DBCStableSparseArray){ \
    .iterable = (DBCIterInterface) { \
        .begin = __dbc_stableSparseArrayBegin, \
        .end = __dbc_stableSparseArrayEnd \
    }, \
    .allocator = (alloc) ? (alloc) : dbc_globalAllocator(), \
    .typeSize = sizeof(type) \
}

void dbc_stableSparseArrayDeinit(DBCStableSparseArray* array);
ssize_t dbc_stableSparseArrayInsert(DBCStableSparseArray* array, void* object);
void* dbc_stableSparseArrayAt(DBCStableSparseArray* array, ssize_t index);
void dbc_stableSparseArrayRemove(DBCStableSparseArray* array, ssize_t index);

#endif //DBC_STABLESPARSEARRAY_H
