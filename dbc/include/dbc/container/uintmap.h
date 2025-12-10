#ifndef DBC_UINTMAP_H
#define DBC_UINTMAP_H

#include "dbc/container/iterator.h"
#include "dbc/core/allocator.h"

typedef struct DBCUintMap {
    DBCIterInterface iterable;
    DBCAllocator* allocator;

    size_t typeSize;
    void* array;
    size_t size;
    size_t cap;

    // Configurable parameters
    double maxLoad;     // The max load before triggering a resize
} DBCUintMap;

typedef enum DBCUintMapNodeStatus {
    DBC_UINTMAP_UNUSED,
    DBC_UINTMAP_OCCUPIED,
    DBC_UINTMAP_DELETED
} DBCUintMapNodeStatus;

typedef struct DBCUintMapNode {
    DBCUintMapNodeStatus status;
    uint64_t key;
    uint8_t data[];
} DBCUintMapNode;

#define dbc_uintMapInit(alloc, type) (DBCUintMap){ \
    .iterable = {\
        .begin = __dbc_uintMapBegin, \
        .end = __dbc_uintMapEnd \
    }, \
    .allocator = (alloc) ? (alloc) : dbc_globalAllocator(), \
    .typeSize = sizeof(type), \
    .maxLoad = 0.75 \
}

/** Probe until a match is found, or until the first unused slot
* @param array The array to search
* @param typeSize The size of the type stored in the nodes
* @param key The key to search for
* @param capacity How many slots are in the array
* @return A node pointer, or NULL if nothing matches and no slots are available
*/
DBCUintMapNode* dbc_uintMapProbeUnused(void* array, size_t typeSize, uint64_t key, size_t capacity);

/** Probe until the first empty slot, deleted or unused
* @param array The array to search
* @param typeSize The size of the type stored in the ndoes
* @param capacity How many slots are in the array
*/
DBCUintMapNode* dbc_uintMapProbeAvailable(void* array, size_t typeSize, uint64_t key, size_t capacity);

void dbc_uintMapDeinit(DBCUintMap* map);
void* dbc_uintMapAt(DBCUintMap* map, uint64_t key);
void dbc_uintMapErase(DBCUintMap* map, uint64_t key);
ErrorCode dbc_uintMapInsert(DBCUintMap* map, uint64_t key, void* object);
void dbc_uintMapClear(DBCUintMap* map);

DBCIter __dbc_uintMapBegin(void* map);
DBCIter __dbc_uintMapEnd(void* map);

#define dbc_uintMapBegin(map) (map)->iterable.begin(map)
#define dbc_uintMapEnd(map) (map)->iterable.end(map)

#endif //DBC_UINTMAP_H
