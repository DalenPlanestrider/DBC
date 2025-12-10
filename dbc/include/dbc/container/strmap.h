#ifndef DBC_STRMAP_H
#define DBC_STRMAP_H

#include "dbc/container/iterator.h"
#include "dbc/core/allocator.h"
#include "dbc/core/string.h"

typedef struct DBCStrMap {
    DBCIterInterface iterable;

    DBCAllocator* generalAlloc;
    DBCAllocator* nodeAlloc;
    str** keys;
    void** values;
    size_t size;
    size_t cap;
    size_t typeSize;

    // Configurable parameters
    size_t (*hash)(const char* key);    // If you want a custom hash function
} DBCStrMap;

#define dbc_strmapInit(type) (DBCStrMap){ \
    .iterable = { \
        .begin = (DBCBeginFunc)dbc_strmapBeginValues,   \
        .end = (DBCEndFunc)dbc_strmapEndValues, \
    }, \
    .generalAlloc = NULL, \
    .nodeAlloc = NULL, \
    .keys = NULL, \
    .values = NULL, \
    .size = 0, \
    .cap = 0, \
    .typeSize = sizeof(type), \
    .hash = __dbc_strmapDefaultHash \
}

void dbc_strmapDeinit(DBCStrMap* map);
void* dbc_strmapAt(DBCStrMap* map, const char* key);
ErrorCode dbc_strmapInsert(DBCStrMap* map, const char* key, const void* object);
ErrorCode dbc_strmapErase(DBCStrMap* map, const char* key);
bool dbc_strmapContains(DBCStrMap* map, const char* key);
DBCIter dbc_strmapBeginKeys(DBCStrMap* map);
DBCIter dbc_strmapBeginValues(DBCStrMap* map);
DBCIter dbc_strmapEndKeys(DBCStrMap* map);
DBCIter dbc_strmapEndValues(DBCStrMap* map);

size_t __dbc_strmapDefaultHash(const char* key);

#endif //DBC_STRMAP_H
