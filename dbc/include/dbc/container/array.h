#ifndef DBC_ARRAY_H
#define DBC_ARRAY_H

#include "dbc/container/iterator.h"
#include "dbc/core/allocator.h"

typedef struct DBCArray {
    DBCIterInterface iterable;

    DBCAllocator* allocator;
    void* array;
    size_t typeSize;
    size_t size;
    size_t cap;
} DBCArray;

#define dbc_arrayInit(type, alloc) (DBCArray){ \
    .iterable = { \
        .begin = (DBCBeginFunc)__dbc_arrayBegin, \
        .end = (DBCEndFunc)__dbc_arrayEnd, \
    }, \
    .allocator = (alloc) ? (alloc) : dbc_globalAllocator(), \
    .array = NULL, \
    .typeSize = sizeof(type), \
    .size = 0, \
    .cap = 0 \
}

void dbc_arrayDeinit(DBCArray* array);
ErrorCode dbc_arrayPush(DBCArray* array, void* object);
ErrorCode dbc_arrayPop(DBCArray* array);
ErrorCode dbc_arrayInsert(DBCArray* array, size_t index, void* object);
ErrorCode dbc_arrayErase(DBCArray* array, size_t index);
void* dbc_arrayAt(DBCArray* array, size_t index);
void dbc_arrayClear(DBCArray* array);
ErrorCode dbc_arrayReserve(DBCArray* array, size_t count);

DBCIter __dbc_arrayBegin(void* array);
DBCIter __dbc_arrayEnd(void* array);

#define dbc_arrayBegin(array) (array)->iterable.begin(array)
#define dbc_arrayEnd(array) (array)->iterable.end(array)

#endif //DBC_ARRAY_H
